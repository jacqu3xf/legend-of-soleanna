// For the program that has the game code in it.
#include <ppc/ppc_recomp_shared.h>
#include <shader/shader_cache.h>
#include "game_library.h"

#if defined(SOLEANNA_CORE)
extern PPCFuncMapping CorePPCFuncMappings[];
#endif

const SoleannaGameLibrary& GetGameLibrary()
{
    static constexpr SoleannaGameLibrary s_library =
    {
        0, nullptr, nullptr, PPCFuncMappings,
#if defined(SOLEANNA_CORE)
        CorePPCFuncMappings,
#else
        nullptr,
#endif
        g_shaderCacheEntries, &g_shaderCacheEntryCount,
        g_compressedDxilCache, &g_dxilCacheCompressedSize, &g_dxilCacheDecompressedSize,
        g_compressedSpirvCache, &g_spirvCacheCompressedSize, &g_spirvCacheDecompressedSize
    };

    return s_library;
}

bool IsGameLibraryReady()
{
    return true;
}
