# Builds Legend of Soleanna Recompiled from your own copy of the game and your own mod downloads.
#
#   .\setup.ps1 -Game "D:\Sonic06\game" -Mods "D:\Sonic06\mods"
#
# -Game  the game folder: the one with default.xex, xenon and win32 in it. It is only read.
# -Mods  a folder with the extracted mods in it. Their folder names don't matter.
# -Out   where to put the finished game (default: a "Play" folder next to this script).
param([Parameter(Mandatory)][string]$Game, [Parameter(Mandatory)][string]$Mods, [string]$Out, [int]$Jobs = [Math]::Max(1, [Environment]::ProcessorCount - 2))
$ErrorActionPreference = 'Stop'
# Not a default value above: Windows PowerShell does not always know the script's folder there yet.
$root = Split-Path -Parent $MyInvocation.MyCommand.Path; if (-not $Out) { $Out = "$root\Play" }; $build = "$root\out\build\soleanna"
function Step($text) { Write-Host "`n== $text" -ForegroundColor Cyan }
# Say what went wrong in one line, without PowerShell's details.
trap { [Console]::Error.WriteLine(($_.Exception.Message -replace '\s+', ' ')); exit 1 }
function Run($what, [scriptblock]$command) { Step $what; $old = $ErrorActionPreference; $ErrorActionPreference = 'Continue'; & $command | Out-Host; $code = $LASTEXITCODE; $ErrorActionPreference = $old; if ($code) { throw "$what failed (code $code). See the messages above." } }

Step 'Checking your files'
$Game = (Resolve-Path -LiteralPath $Game).Path; $Mods = (Resolve-Path -LiteralPath $Mods).Path
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
foreach ($file in 'default.xex', 'xenon\archives\shader.arc', 'xenon\archives\shader_lt.arc') {
    if (-not (Test-Path -LiteralPath "$Game\$file")) { throw "Not a complete game folder, '$file' is missing: $Game" }
}
$found = @{}
foreach ($ini in Get-ChildItem -LiteralPath $Mods -Recurse -Filter mod.ini) {
    if ((Get-Content -LiteralPath $ini.FullName -Raw) -match '(?m)^Title="([^"]*)"') { $found[$Matches[1]] = $ini.DirectoryName }
}
$order = 'Khronos', 'Physics', 'Physics Companion', 'Legacy of Solaris - Physics Compatible'
foreach ($name in $order) { if (-not $found[$name]) { throw "Mod not found in ${Mods}: $name" }; "  $name" }
$core = Get-ChildItem -LiteralPath $Mods -Recurse -Filter Core.xex | Select-Object -First 1
if (-not $core) { throw "Core.xex not found in ${Mods}: download and extract Khronos Resources" }
"  Khronos Resources"

Step 'Looking for the build tools'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath }
if (-not $vs) { throw 'Install Visual Studio 2022 with "Desktop development with C++", "C++ Clang Compiler for Windows" and "C++ CMake tools for Windows".' }
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object { if ($_ -match '^([^=]+)=(.*)$') { Set-Item -LiteralPath "Env:$($Matches[1])" $Matches[2] } }
$env:PATH = "$vs\VC\Tools\Llvm\x64\bin;$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;$env:PATH"
$env:VCPKG_ROOT = "$root\thirdparty\vcpkg"; $env:VCPKG_DISABLE_METRICS = '1'
Set-Location -LiteralPath $root
# The launcher's copy may have been stopped in the middle. Remove libraries that were only partly downloaded and put the others back in order.
$repair = @(if ($env:SOLEANNA_LAUNCHER) { '--force' })
if ($repair -and (Test-Path "$root\.git\modules")) {
    foreach ($objects in Get-ChildItem "$root\.git\modules" -Recurse -Directory -Filter objects | Sort-Object { $_.FullName.Length }) {
        $module = $objects.Parent.FullName
        if (-not (Test-Path -LiteralPath $module)) { continue }
        cmd /c "git --git-dir=`"$module`" rev-parse --verify --quiet HEAD^^{commit} >nul 2>nul"
        if ($LASTEXITCODE -eq 0) { continue }
        $library = "$root\" + $module.Substring("$root\.git\modules\".Length).Replace('\modules\', '\')
        Write-Host "Downloading again: $library"
        Remove-Item -LiteralPath $module -Recurse -Force
        if (Test-Path -LiteralPath $library) { Get-ChildItem -LiteralPath $library -Force | Remove-Item -Recurse -Force }
    }
}
Run 'Downloading the libraries' { git submodule update --init --recursive @repair }

$private = "$root\MarathonRecompLib\private"; New-Item -ItemType Directory -Force $private, "$Out\patched\files" | Out-Null
Copy-Item -LiteralPath "$Game\default.xex", "$Game\xenon\archives\shader.arc", "$Game\xenon\archives\shader_lt.arc" $private -Force
$Out = (Resolve-Path -LiteralPath $Out).Path; $files = "$Out\patched\files"; $los = $found[$order[3]]
$scripts = "$($found['Khronos'])\patch.mlua", "$root\SoleannaLib\config\core_static.mlua", "$($found['Physics Companion'])\patch.mlua", "$los\Patch.mlua"
$option = { param($name, $value) "-D$name=$($value -replace '\\', '/')" }
Run 'Preparing the build' { cmake --preset x64-Clang-RelWithDebInfo -B $build (& $option SOLEANNA_PATCH_SCRIPTS ($scripts -join ';')) (& $option SOLEANNA_SHADER_ARC "$files\xenon\archives\shader.arc") (& $option SOLEANNA_CORE_XEX $core.FullName) }

Run 'Building the merge tool' { cmake --build $build --target modmerge u8extract --parallel $Jobs }
Run 'Merging the mods' { & "$build\tools\modmerge\modmerge.exe" $Game $files @($order | ForEach-Object { $found[$_] }) }
# Legacy of Solaris made Silver ignore a player who stands still. Use his original behaviour.
$silver = "$build\silver"; New-Item -ItemType Directory -Force $silver | Out-Null
Run 'Reading Silver''s original behaviour' { & "$build\tools\u8extract\u8extract.exe" "$Game\xenon\archives\player.arc" $silver }
Run 'Restoring Silver''s original behaviour' { & "$build\tools\modmerge\modmerge.exe" --add-file "$files\xenon\archives\player.arc" 'xenon/player/boss_silver.lub' (Get-ChildItem -LiteralPath $silver -Recurse -Filter boss_silver.lub | Select-Object -First 1).FullName }
foreach ($folder in 'common', 'media') { if (Test-Path -LiteralPath "$($core.DirectoryName)\$folder") { Copy-Item -LiteralPath "$($core.DirectoryName)\$folder" $files -Recurse -Force } }
$movie = 'xenon\sound\title_loop_GBn.wmv'
Run 'Converting the title movie' { powershell -NoProfile -ExecutionPolicy Bypass -File "$root\tools\convert_movie.ps1" -In "$los\$movie" -Out "$files\$movie" }

Run 'Building the game (this takes a while the first time)' { cmake --build $build --target MarathonRecomp --parallel $Jobs }

Step 'Putting it together'
Copy-Item "$build\MarathonRecomp\MarathonRecomp.exe", "$build\MarathonRecomp\MarathonRecomp.pdb", "$build\MarathonRecomp\dxcompiler.dll", "$build\MarathonRecomp\dxil.dll" $Out -Force
Copy-Item "$build\MarathonRecomp\D3D12" $Out -Recurse -Force
Copy-Item "$build\MarathonRecompLib\patched\default.xex", "$build\SoleannaLib\patched\Core.xex" "$Out\patched" -Force
if (-not (Test-Path "$Out\portable.txt")) { New-Item -ItemType File "$Out\portable.txt" | Out-Null }
# The launcher starts this script itself when it sets things up, and is already there then.
if (-not $env:SOLEANNA_LAUNCHER) { & "$root\launcher\build.ps1" -Out "$Out\Legend of Soleanna.exe" }
foreach ($link in @{ Path = "$Out\game"; Target = $Game }, @{ Path = "$Out\dlc"; Target = "$(Split-Path $Game)\dlc" }) {
    if (-not (Test-Path -LiteralPath $link.Path) -and (Test-Path -LiteralPath $link.Target)) { New-Item -ItemType Junction -Path $link.Path -Target $link.Target | Out-Null }
}
Write-Host "`nDone. Start $Out\Legend of Soleanna.exe" -ForegroundColor Green
