# Makes the download: the launcher and a "data" folder with everything that setup needs, so users install nothing else.
# Nothing from the game or the mods may get in here.
#   build.cmd build los SoleannaPlay     (and the tools: modmerge u8extract xexpatch xexshaderextract XenonRecomp XenosRecomp)
#   launcher\package.ps1 -Build out\build\los -Compiler <LLVM 19.1.7 folder> -Out <new folder>
param([Parameter(Mandatory)][string]$Build, [Parameter(Mandatory)][string]$Compiler, [Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path); $data = "$Out\data"
if ((Test-Path -LiteralPath $data) ) { Remove-Item -LiteralPath $data -Recurse -Force }
function Add([string]$folder, [string[]]$files) { New-Item -ItemType Directory -Force "$data\$folder" | Out-Null; foreach ($file in $files) { Copy-Item -LiteralPath $file "$data\$folder" -Force } }
function AddTree([string]$folder, [string]$from, [string[]]$types) {
    $from = (Resolve-Path -LiteralPath $from).Path
    foreach ($file in Get-ChildItem -LiteralPath $from -Recurse -File) { if ($types -contains $file.Extension) { $to = "$data\$folder" + $file.FullName.Substring($from.Length); New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null; Copy-Item -LiteralPath $file.FullName $to } }
}

# The program without any game code, and what it needs
$program = "$Build\MarathonRecomp"
Add 'program' "$program\SoleannaPlay.exe", "$program\dxcompiler.dll", "$program\dxil.dll"; Add 'program\D3D12' "$program\D3D12\D3D12Core.dll"

# The tools that convert the user's own files
$tools = "$Build\tools"
Add 'tools' "$tools\modmerge\modmerge.exe", "$tools\u8extract\u8extract.exe", "$tools\xexpatch\xexpatch.exe", "$tools\xexshaderextract\xexshaderextract.exe", "$tools\XenonRecomp\XenonRecomp\XenonRecomp.exe",
    "$tools\XenosRecomp\XenosRecomp\XenosRecomp.exe", "$program\dxcompiler.dll", "$program\dxil.dll", "$root\tools\convert_movie.ps1"
$ours = "$root\SoleannaLib\config"; $theirs = "$root\MarathonRecompLib\config"
Add 'config' "$ours\Core.toml.in", "$ours\core_static.mlua", "$ours\core_switch_table.toml", "$ours\los_functions.toml", "$ours\los_switch_table.toml", "$theirs\Marathon.toml.in", "$theirs\switch_table.toml"

# The compiler and the few headers that converted code uses
Add 'compiler\bin' "$Compiler\bin\clang.exe", "$Compiler\bin\lld-link.exe"
$headers = "$Compiler\lib\clang\19\include"
Add 'compiler\lib\clang\19\include' @(Get-ChildItem -LiteralPath $headers -File -Filter *.h | ForEach-Object FullName)
$split = "$root\SoleannaLib\split"; $bridge = "$Build\SoleannaLib\bridge"
Add 'code' "$split\game_library.h", "$split\game_side.cpp", "$bridge\game_bridge.cpp", "$bridge\bridge_version.txt", "$root\SoleannaLib\core\core_names.h", "$root\MarathonRecompLib\shader\shader_cache.h",
    "$root\tools\XenonRecomp\XenonUtils\ppc_context.h", "$root\tools\XenosRecomp\XenosRecomp\shader_common.h"
Copy-Item -LiteralPath "$split\include" "$data\code\include" -Recurse
$simde = "$root\tools\XenonRecomp\thirdparty\simde"; AddTree 'code\simde\x86' "$simde\x86" '.h'; Add 'code\simde' @(Get-ChildItem -LiteralPath $simde -File -Filter *.h | ForEach-Object FullName)

# The music of Marathon Recompiled's setup, made smaller
New-Item -ItemType Directory -Force "$data\music" | Out-Null; $ErrorActionPreference = 'Continue'
powershell -NoProfile -ExecutionPolicy Bypass -File "$root\launcher\to_mp3.ps1" -In "$root\MarathonRecompResources\music\raw\installer.wav" -Out "$data\music\result_and_chill.mp3"
if ($LASTEXITCODE) { throw 'The music could not be converted.' }; $ErrorActionPreference = 'Stop'

# Licences of everything that is inside
$licences = [ordered]@{
    'LLVM (Clang, LLD)' = "$root\launcher\licences\LLVM.txt"; 'XenonRecomp' = "$root\tools\XenonRecomp\LICENSE.md"; 'XenosRecomp' = "$root\tools\XenosRecomp\LICENSE.md"; 'SIMDe' = "$simde\COPYING"
    'DirectX Shader Compiler' = "$root\launcher\licences\DXC.txt"; 'fmt' = "$root\tools\XenonRecomp\thirdparty\fmt\LICENSE"; 'toml++' = "$root\tools\XenonRecomp\thirdparty\tomlplusplus\LICENSE"; 'xxHash' = "$root\tools\XenonRecomp\thirdparty\xxHash\LICENSE"
    'smol-v' = "$root\tools\XenosRecomp\thirdparty\smol-v\license.txt"; 'zstd' = "$root\tools\XenosRecomp\thirdparty\zstd\LICENSE"; 'concurrentqueue' = "$root\thirdparty\concurrentqueue\LICENSE.md"; 'ddspp' = "$root\thirdparty\ddspp\LICENSE"
    'Dear ImGui' = "$root\thirdparty\imgui\LICENSE.txt"; 'ImPlot' = "$root\thirdparty\implot\LICENSE"; 'JSON for Modern C++' = "$root\thirdparty\json\LICENSE.MIT"; 'magic_enum' = "$root\thirdparty\magic_enum\LICENSE"
    'msdf-atlas-gen' = "$root\thirdparty\msdf-atlas-gen\LICENSE.txt"; 'msdfgen' = "$root\thirdparty\msdf-atlas-gen\msdfgen\LICENSE.txt"; 'Native File Dialog Extended' = "$root\thirdparty\nativefiledialog-extended\LICENSE"; 'plume' = "$root\thirdparty\plume\LICENSE"
    'D3D12 Memory Allocator' = "$root\thirdparty\plume\contrib\D3D12MemoryAllocator\LICENSE.txt"; 'volk' = "$root\thirdparty\plume\contrib\volk\LICENSE.md"; 'Vulkan-Headers' = "$root\thirdparty\plume\contrib\Vulkan-Headers\LICENSE.md"
    'Vulkan Memory Allocator' = "$root\thirdparty\plume\contrib\VulkanMemoryAllocator\LICENSE.txt"; 'SDL' = "$root\thirdparty\SDL\LICENSE.txt"; 'FFmpeg' = "$root\thirdparty\ffmpeg-core\copyright"; 'SDL_mixer' = "$root\thirdparty\SDL_mixer\LICENSE.txt"; 'stb' = "$root\thirdparty\stb\LICENSE"; 'unordered_dense' = "$root\thirdparty\unordered_dense\LICENSE"
}
# What vcpkg built into the program
foreach ($port in Get-ChildItem -LiteralPath "$Build\vcpkg_installed\x64-windows-static\share" -Directory) { if ((Test-Path "$($port.FullName)\copyright") -and $port.Name -notmatch '^vcpkg') { $licences["$($port.Name) (vcpkg)"] = "$($port.FullName)\copyright" } }
$text = New-Object Text.StringBuilder
[void]$text.AppendLine("Legend of Soleanna Recompiled is free software under the GNU GPL, version 3 (see COPYING).`r`nSource code: https://github.com/jacqu3xf/legend-of-soleanna`r`n`r`nIt is based on Marathon Recompiled by the sonicnext-dev team, and contains or uses these projects:")
foreach ($name in $licences.Keys) { if (-not (Test-Path -LiteralPath $licences[$name])) { throw "The licence of $name is missing: $($licences[$name])" }; [void]$text.AppendLine("`r`n`r`n" + ('=' * 100) + "`r`n$name`r`n" + ('=' * 100) + "`r`n" + ([IO.File]::ReadAllText($licences[$name]) -replace "\r?\n", "`r`n").Trim()) }
[IO.File]::WriteAllText("$data\LICENCES.txt", $text.ToString()); Copy-Item -LiteralPath "$root\COPYING" "$Out\COPYING.txt" -Force

& "$root\launcher\build.ps1" -Out "$Out\Legend of Soleanna.exe"
"{0:n0} MB in {1} files" -f ((Get-ChildItem -LiteralPath $Out -Recurse -File | Measure-Object Length -Sum).Sum / 1MB), (Get-ChildItem -LiteralPath $Out -Recurse -File).Count
