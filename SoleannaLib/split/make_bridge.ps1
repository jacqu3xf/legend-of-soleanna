# Makes the code that connects the program with the game library (see game_library.h).
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$program = @(Get-Content "$here\from_program.txt" | Where-Object { $_ }); $game = @(Get-Content "$here\from_game.txt" | Where-Object { $_ })
$sha = [Security.Cryptography.SHA256]::Create(); $sum = $sha.ComputeHash([Text.Encoding]::ASCII.GetBytes(($program + '|' + $game) -join "`n")); $version = '0x' + (($sum[0..7] | ForEach-Object { $_.ToString('x2') }) -join '')
# A function that jumps through the table, for every one on the other side.
function Jumps($names, $table) { $i = 0; foreach ($name in $names) { "    .globl `"$name`"`n    .p2align 4`n`"$name`":`n    jmpq *$table+$(8 * $i)(%rip)"; $i++ } }
function Pointers($names, $table) { "    .globl $table`n    .p2align 4`n${table}:"; foreach ($name in $names) { "    .quad `"$name`"" } }
function Bridge($jumps, $jumpTable, $pointers, $pointerTable) {
    "asm(R`"bridge("; '    .att_syntax'; '    .text'; Jumps $jumps $jumpTable; '    .section .rdata,"dr"'; Pointers $pointers $pointerTable
    "    .bss`n    .globl $jumpTable`n    .p2align 4`n${jumpTable}:`n    .zero $(8 * $jumps.Count)`n    .text`n)bridge`");"
}
New-Item -ItemType Directory -Force $Out | Out-Null
$note = '// Made by make_bridge.ps1.'; $ascii = [Text.Encoding]::ASCII
[IO.File]::WriteAllText("$Out\program_bridge.cpp", ((@($note, '#include <cstdint>') + (Bridge $game 'g_soleannaFromGame' $program 'g_soleannaFromProgram') + "extern `"C`" const uint32_t g_soleannaFromGameCount = $($game.Count), g_soleannaFromProgramCount = $($program.Count);", "extern `"C`" const uint64_t g_soleannaVersion = $version;", '') -join "`n"), $ascii)
[IO.File]::WriteAllText("$Out\game_bridge.cpp", ((@($note) + (Bridge $program 'g_soleannaFromProgram' $game 'g_soleannaFromGame') + '') -join "`n"), $ascii)
[IO.File]::WriteAllText("$Out\bridge_version.txt", $version, $ascii)
