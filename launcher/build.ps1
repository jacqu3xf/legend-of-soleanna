# Builds the launcher with the C# compiler that comes with Windows.
param([Parameter(Mandatory)][string]$Out, [switch]$Test)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path; $net = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"; $shared = "$here\..\MarathonRecompResources"
$work = Join-Path ([IO.Path]::GetTempPath()) "soleanna_launcher_$PID"; New-Item -ItemType Directory -Force $work | Out-Null
try {
    # Marathon Recompiled's interface pictures, in a format that the launcher can use
    Add-Type -AssemblyName PresentationCore, WindowsBase
    foreach ($name in 'arrow', 'main_menu1', 'controller') {
        $in = [IO.File]::OpenRead((Resolve-Path "$shared\images\common\$name.dds").Path); $png = [IO.File]::Create("$work\$name.png")
        try { $encoder = New-Object Windows.Media.Imaging.PngBitmapEncoder; $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create([Windows.Media.Imaging.BitmapDecoder]::Create($in, 'PreservePixelFormat', 'OnLoad').Frames[0])); $encoder.Save($png) } finally { $in.Close(); $png.Close() }
    }
    $files = @("$here\Window.xaml", "$shared\images\game_icon.png") + @(Get-ChildItem "$here\art\*", "$work\*", "$shared\images\installer\raw\*" -Include *.png, *.ttf | ForEach-Object FullName)
    $files += 'cannot_deside', 'cursor', 'deside', 'main_deside', 'move', 'window_close', 'window_open' | ForEach-Object { "$shared\sounds\raw\$_.wav" }
    $resources = $files | ForEach-Object { "/resource:$_,$(Split-Path $_ -Leaf)" }
    & "$net\csc.exe" /nologo /target:winexe $(if ($Test) { "/define:TEST" } else { "/define:RELEASE" }) /optimize+ /codepage:65001 "/out:$Out" "/win32icon:$shared\images\game_icon.ico" $resources "/lib:$net\WPF" /r:PresentationFramework.dll /r:PresentationCore.dll /r:WindowsBase.dll `
        /r:System.Xaml.dll /r:UIAutomationTypes.dll /r:System.Core.dll @('Launcher', 'Look', 'Input', 'Setup', 'Install', 'Disc' | ForEach-Object { "$here\$_.cs" })
    if ($LASTEXITCODE) { throw "The launcher could not be built (code $LASTEXITCODE)." }
}
finally { Remove-Item -LiteralPath $work -Recurse -Force }
