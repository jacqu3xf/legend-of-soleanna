# Builds the launcher with the C# compiler that comes with Windows.
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path; $net = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$icon = "$here\..\MarathonRecompResources\images\game_icon.ico"
$resources = @("/resource:$here\Window.xaml,Window.xaml") + @(Get-ChildItem "$here\art" -Include *.jpg, *.png, *.ttf -Recurse | ForEach-Object { "/resource:$($_.FullName),$($_.Name)" })
& "$net\csc.exe" /nologo /target:winexe /optimize+ /codepage:65001 "/out:$Out" "/win32icon:$icon" $resources "/lib:$net\WPF" /r:PresentationFramework.dll /r:PresentationCore.dll /r:WindowsBase.dll `
    /r:System.Xaml.dll /r:UIAutomationTypes.dll /r:System.Core.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll "$here\Launcher.cs" "$here\Setup.cs" "$here\Disc.cs"
if ($LASTEXITCODE) { throw "The launcher could not be built (code $LASTEXITCODE)." }
