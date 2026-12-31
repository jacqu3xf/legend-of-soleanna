// Game functions that Core.xex replaces. The loader logs any that are missing here.
CORE_HOOK(82160B98)
CORE_HOOK(82287C10)
CORE_HOOK(8238BCB8)
CORE_HOOK(824623D8)
CORE_HOOK(825DB498)

// Not connected on purpose: 825B1870 is the main loop. Core.xex only replaces it to add its
// developer menu, and Marathon's window, timing and pause handling live in the original.
