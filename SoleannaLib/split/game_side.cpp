// Compiled on the user's PC together with the recompiled game code.
#include <ppc/ppc_recomp_shared.h>
#include <shader/shader_cache.h>
#include "game_library.h"

extern PPCFuncMapping CorePPCFuncMappings[];
extern "C" void* g_soleannaFromProgram[];
extern "C" void* const g_soleannaFromGame[];
extern "C" int _fltused = 1;

extern "C" __declspec(dllexport) const SoleannaGameLibrary SoleannaGame =
{
    SOLEANNA_BRIDGE_VERSION, g_soleannaFromProgram, g_soleannaFromGame, PPCFuncMappings, CorePPCFuncMappings, g_shaderCacheEntries, &g_shaderCacheEntryCount,
    g_compressedDxilCache, &g_dxilCacheCompressedSize, &g_dxilCacheDecompressedSize, g_compressedSpirvCache, &g_spirvCacheCompressedSize, &g_spirvCacheDecompressedSize
};
