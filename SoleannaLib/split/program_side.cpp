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

    // The launcher uses the program without a game to unpack DLC.
    if (!pLibrary && wcsstr(GetCommandLineW(), L" --add-dlc "))
    {
        static PPCFuncMapping s_none[1]{};
        static const SoleannaGameLibrary s_empty{ .pMappings = s_none, .pCoreMappings = s_none };
        return &s_empty;
    }

    // Runs before main and before there is a log.
    if (!pLibrary || pLibrary->Version != g_soleannaVersion)
    {
        MessageBoxW(nullptr, pLibrary ? L"The game was installed with a different version. Open Setup in the launcher and install it again." : L"The game isn't installed yet. Start the launcher first.", L"Legend of Soleanna", MB_ICONERROR);
        ExitProcess(1);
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
