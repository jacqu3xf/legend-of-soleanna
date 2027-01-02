// The recompiled game code is either a part of the program, or a library of its own (SonicGame.dll).
// With the library, the program has nothing of the game in it, and only the library has to be made on
// the user's PC.
//
// Both sides call each other through two tables of functions, made by make_bridge.ps1 from
// from_program.txt and from_game.txt.
#pragma once

struct ShaderCacheEntry;

struct SoleannaGameLibrary
{
    uint64_t Version; // Of the two lists. Both sides have to be made with the same ones.
    void** pFromProgram;
    void* const* pFromGame;
    PPCFuncMapping* pMappings;
    PPCFuncMapping* pCoreMappings;
    ShaderCacheEntry* pShaders;
    const size_t* pShaderCount;
    const uint8_t* pDxil;
    const size_t* pDxilCompressedSize;
    const size_t* pDxilSize;
    const uint8_t* pSpirv;
    const size_t* pSpirvCompressedSize;
    const size_t* pSpirvSize;
};

// Loads the library the first time.
const SoleannaGameLibrary& GetGameLibrary();

// False if the library doesn't exist yet or is from another version. Then there is only the installer.
bool IsGameLibraryReady();
