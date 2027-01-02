#include <windows.h>
#include <cstdint>
#include <cwchar>
#include <cstring>
#include <ppc/ppc_recomp_shared.h>
#include "game_library.h"

extern "C" void* g_soleannaFromGame[];
extern "C" void* const g_soleannaFromProgram[];
extern "C" const uint32_t g_soleannaFromGameCount;
extern "C" const uint32_t g_soleannaFromProgramCount;
extern "C" const uint64_t g_soleannaVersion;

static const SoleannaGameLibrary* LoadGameLibrary()
{
    wchar_t path[MAX_PATH * 4]{};
    GetModuleFileNameW(nullptr, path, _countof(path) - 32);
    wcscpy(wcsrchr(path, L'\\') + 1, L"SonicGame.dll");

    const auto module = LoadLibraryW(path);
    const auto pLibrary = module ? reinterpret_cast<const SoleannaGameLibrary*>(GetProcAddress(module, "SoleannaGame")) : nullptr;

    // Without the game, the program is the installer.
    if (!pLibrary || pLibrary->Version != g_soleannaVersion)
    {
        // It gets replaced by the installer, so it must not stay open.
        if (module)
            FreeLibrary(module);

        static PPCFuncMapping s_none[1]{};
        static const SoleannaGameLibrary s_empty{ .pMappings = s_none, .pCoreMappings = s_none };
        return &s_empty;
    }

    memcpy(pLibrary->pFromProgram, g_soleannaFromProgram, g_soleannaFromProgramCount * sizeof(void*));
    memcpy(g_soleannaFromGame, pLibrary->pFromGame, g_soleannaFromGameCount * sizeof(void*));

    return pLibrary;
}

const SoleannaGameLibrary& GetGameLibrary()
{
    static const auto s_pLibrary = LoadGameLibrary();
    return *s_pLibrary;
}

bool IsGameLibraryReady()
{
    return GetGameLibrary().Version == g_soleannaVersion;
}
