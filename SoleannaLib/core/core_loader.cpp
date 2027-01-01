// Loads Core.xex when the game asks for it, and connects its hooks.
//
// Core.xex installs hooks by overwriting game code with a jump. Recompiled code never
// reads those bytes, so after start-up the changes are compared with the original image
// and turned into entries in the function table.
#include <stdafx.h>
#include <file.h>
#include <image.h>
#include <kernel/function.h>
#include <kernel/memory.h>
#include <kernel/xdm.h>
#include <os/logger.h>
#include <user/paths.h>

#include "core_hooks.h"
#include "crash_report.h"

#include <game_library.h>

static PPCFuncMapping* const CorePPCFuncMappings = GetGameLibrary().pCoreMappings;

namespace
{
    constexpr uint32_t CORE_HANDLE = 0x88000000;
    constexpr uint32_t PROCESS_ATTACH = 1;

    struct Jump
    {
        uint32_t target{};
        bool link{};
    };

    // lis rX, hi / ori rX, rX, lo / mtctr rX / bctr
    std::optional<Jump> ReadJump(const uint8_t* base, uint32_t address)
    {
        const uint32_t lis = PPC_LOAD_U32(address);
        const uint32_t ori = PPC_LOAD_U32(address + 4);
        const uint32_t mtctr = PPC_LOAD_U32(address + 8);
        const uint32_t bctr = PPC_LOAD_U32(address + 12);
        const uint32_t reg = (lis >> 21) & 31;

        if ((lis & 0xFC1F0000) != 0x3C000000 ||
            (ori & 0xFFFF0000) != (0x60000000 | (reg << 21) | (reg << 16)) ||
            mtctr != (0x7C0903A6 | (reg << 21)) ||
            (bctr & ~1u) != 0x4E800420)
        {
            return std::nullopt;
        }

        return Jump{ (lis << 16) | (ori & 0xFFFF), (bctr & 1) != 0 };
    }

    void KeepOriginal(uint8_t* base, const std::vector<uint8_t>& gameBefore, uint32_t address, uint32_t size)
    {
        memcpy(base + address, gameBefore.data() + (address - PPC_IMAGE_BASE), size);
    }

    void ConnectHooks(uint8_t* base, const std::vector<uint8_t>& gameBefore, const Image& core)
    {
        const uint32_t imageBase = uint32_t(PPC_IMAGE_BASE);
        const uint32_t codeBegin = uint32_t(PPC_CODE_BASE);
        const uint32_t codeEnd = codeBegin + uint32_t(PPC_CODE_SIZE);
        std::unordered_map<uint32_t, uint32_t> hooks;
        uint32_t dataWrites = 0;

        for (uint32_t address = imageBase; address < imageBase + gameBefore.size(); address += 4)
        {
            uint32_t before;
            memcpy(&before, gameBefore.data() + (address - imageBase), 4);
            before = ByteSwap(before);

            if (before == PPC_LOAD_U32(address))
                continue;

            if (address < codeBegin || address >= codeEnd)
            {
                dataWrites++;
                continue;
            }

            if (const auto jump = ReadJump(base, address))
            {
                hooks[address] = jump->target;
                address += 12;
                continue;
            }

            LOGF_WARNING("Core.xex changed code at 0x{:08X}: {:08X} -> {:08X}", address, before, PPC_LOAD_U32(address));
        }

        for (const auto& [address, target] : hooks)
        {
            const bool known = SetCoreHook(address, target);
            LOGF_WARNING("Core.xex hook 0x{:08X} -> 0x{:08X}{}", address, target, known ? "" : " (NOT CONNECTED: add it to core_hooks.inc)");
        }

        // Each hook has a copy of the code it replaced, ending in a jump back.
        for (size_t i = 0; CorePPCFuncMappings[i].guest != 0; i++)
        {
            const uint32_t slot = CorePPCFuncMappings[i].guest;

            // They are written over a run of empty functions, so only look at code that changed.
            if (memcmp(base + slot, core.data.get() + (slot - core.base), 4) != 0)
            {
                for (uint32_t offset = 16; offset <= 0x100; offset += 4)
                {
                    const auto jump = ReadJump(base, slot + offset);
                    if (!jump)
                        continue;

                    const auto original = GetCoreHookOriginal(jump->target - 16);
                    if (original && hooks.contains(jump->target - 16))
                    {
                        g_memory.InsertFunction(slot, original);
                        LOGF_WARNING("Core.xex original 0x{:08X} at 0x{:08X}", jump->target - 16, slot);
                    }
                    break;
                }
            }
        }

        LOGF_WARNING("Core.xex changed {} data words and installed {} hooks", dataWrites, hooks.size());
    }
}

// XexLoadImage(name, flags, minimumVersion, handle)
PPC_FUNC(__imp__XexLoadImage)
{
    InstallCrashReport();

    const std::string name = (const char*)base + ctx.r3.u32;
    const uint32_t handleOut = ctx.r6.u32;
    LOGF_WARNING("Loading \"{}\"", name);

    const auto file = LoadFile(GetGamePath() / "patched" / "Core.xex");
    if (!name.ends_with("Core.xex") || file.empty())
    {
        LOGF_ERROR("Could not load \"{}\"", name);
        ctx.r3.u64 = 0xC0000034;
        return;
    }

    const auto image = Image::ParseImage(file.data(), file.size());
    memcpy(base + image.base, image.data.get(), image.size);

    // The game's lookup formula maps Core.xex's code range to unused guest memory.
    for (size_t i = 0; CorePPCFuncMappings[i].guest != 0; i++)
        g_memory.InsertFunction(CorePPCFuncMappings[i].guest, CorePPCFuncMappings[i].host);

    const auto game = base + PPC_IMAGE_BASE;
    const std::vector<uint8_t> gameBefore(game, game + PPC_IMAGE_SIZE);

    if (handleOut)
        PPC_STORE_U32(handleOut, CORE_HANDLE);

    const auto saved = ctx;
    ctx.r3.u64 = CORE_HANDLE;
    ctx.r4.u64 = PROCESS_ATTACH;
    ctx.r5.u64 = 0;
    g_memory.FindFunction(uint32_t(image.entry_point))(ctx, base);
    const uint32_t result = ctx.r3.u32;
    ctx = saved;

    LOGF_WARNING("Core.xex started, result {}", result);

    // Keep the game's main loop and drawing step. Core.xex's versions only add its developer
    // menu, and they bypass Marathon's window handling and frame timing.
    KeepOriginal(base, gameBefore, 0x825B1870, 16);
    KeepOriginal(base, gameBefore, 0x8204D970, 4);
    KeepOriginal(base, gameBefore, 0x825B1C90, 16);

    ConnectHooks(base, gameBefore, image);

    ctx.r3.u64 = STATUS_SUCCESS;
}
