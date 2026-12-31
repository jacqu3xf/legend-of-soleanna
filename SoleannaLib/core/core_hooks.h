#pragma once
#include <cstdint>
#include <kernel/memory.h>

// Redirects a game function to Core.xex. Returns false if the function isn't listed in core_hooks.inc.
bool SetCoreHook(uint32_t address, uint32_t target);

// The game's version of a hooked function, or null.
PPCFunc* GetCoreHookOriginal(uint32_t address);
