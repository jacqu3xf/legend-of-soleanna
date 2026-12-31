#include <stdafx.h>
#include <os/logger.h>
#include "core_hooks.h"

// The game calls most functions directly, so each hooked function needs an override
// that is compiled in. It runs the original code until Core.xex installs its hook.
#define CORE_HOOK(address) \
    static PPCFunc* s_hook_##address; \
    extern "C" PPC_FUNC(__imp__sub_##address); \
    PPC_FUNC(sub_##address) \
    { \
        (s_hook_##address ? s_hook_##address : __imp__sub_##address)(ctx, base); \
    }
#include "core_hooks.inc"
#undef CORE_HOOK

struct CoreHook
{
    uint32_t address;
    PPCFunc** hook;
    PPCFunc* original;
};

static const CoreHook s_coreHooks[] =
{
#define CORE_HOOK(address) { 0x##address, &s_hook_##address, __imp__sub_##address },
#include "core_hooks.inc"
#undef CORE_HOOK
    {}
};

bool SetCoreHook(uint32_t address, uint32_t target)
{
    for (const auto& hook : s_coreHooks)
    {
        if (hook.address && hook.address == address)
        {
            *hook.hook = g_memory.FindFunction(target);
            return *hook.hook != nullptr;
        }
    }

    return false;
}

PPCFunc* GetCoreHookOriginal(uint32_t address)
{
    for (const auto& hook : s_coreHooks)
    {
        if (hook.address && hook.address == address)
            return hook.original;
    }

    return nullptr;
}

// Library functions that Core.xex shares with the game.
#define CORE_REDIRECT(core, game) \
    PPC_EXTERN_FUNC(sub_##game); \
    PPC_FUNC(sub_##core) { sub_##game(ctx, base); }
#define CORE_ORIGINAL(core, game) \
    PPC_FUNC(sub_##core) { __imp__sub_##game(ctx, base); }
#include "core_redirects.inc"
#undef CORE_REDIRECT
#undef CORE_ORIGINAL

// Used by the developer overlay and mod menu only.
PPC_FUNC(sub_880CCEE8) // BeginVertices
{
    LOG_WARNING("Core.xex drawing isn't supported yet.");
    ctx.r3.u64 = 0;
}

PPC_FUNC(sub_880CD3A0) {} // EndVertices
