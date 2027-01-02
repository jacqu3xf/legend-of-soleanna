# Builds the part of the installer that works in the background, with the C# compiler that comes with Windows.
param([Parameter(Mandatory)][string]$Out)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /optimize /platform:x64 "/out:$Out" /r:System.Core.dll "$here\Engine.cs" "$here\Setup.cs" "$here\Install.cs"
if ($LASTEXITCODE) { throw 'The installer could not be built.' }
