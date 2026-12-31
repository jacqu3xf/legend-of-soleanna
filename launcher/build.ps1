# Builds the launcher with the C# compiler that comes with Windows.
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path; $net = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$icon = "$here\..\MarathonRecompResources\images\game_icon.ico"
& "$net\csc.exe" /nologo /target:winexe /optimize+ /codepage:65001 "/out:$Out" "/win32icon:$icon" "/resource:$here\Window.xaml,Window.xaml" `
    "/lib:$net\WPF" /r:PresentationFramework.dll /r:PresentationCore.dll /r:WindowsBase.dll /r:System.Xaml.dll /r:UIAutomationTypes.dll /r:System.Core.dll "$here\Launcher.cs"
if ($LASTEXITCODE) { throw "The launcher could not be built (code $LASTEXITCODE)." }
