# Converts a movie the game can't decode (WMV2) to WMV3, using Windows' own converter.
param([Parameter(Mandatory)][string]$In, [Parameter(Mandatory)][string]$Out, [uint32]$VideoBitrate = 12000000)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Runtime.WindowsRuntime
[void][Windows.Storage.StorageFile,Windows.Storage,ContentType=WindowsRuntime]
[void][Windows.Media.Transcoding.MediaTranscoder,Windows.Media.Transcoding,ContentType=WindowsRuntime]
[void][Windows.Media.MediaProperties.MediaEncodingProfile,Windows.Media.MediaProperties,ContentType=WindowsRuntime]
$ext = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 }
$op = ($ext | Where-Object { $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' })[0]
$act = ($ext | Where-Object { $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncActionWithProgress`1' })[0]
function Wait-Op($o, $type) { $t = $op.MakeGenericMethod($type).Invoke($null, @($o)); $t.Wait(); $t.Result }
$src = Wait-Op ([Windows.Storage.StorageFile]::GetFileFromPathAsync((Resolve-Path $In).Path)) ([Windows.Storage.StorageFile])
$dir = Wait-Op ([Windows.Storage.StorageFolder]::GetFolderFromPathAsync((Resolve-Path (Split-Path $Out)).Path)) ([Windows.Storage.StorageFolder])
$dst = Wait-Op ($dir.CreateFileAsync((Split-Path $Out -Leaf), [Windows.Storage.CreationCollisionOption]::ReplaceExisting)) ([Windows.Storage.StorageFile])
$have = Wait-Op ([Windows.Media.MediaProperties.MediaEncodingProfile]::CreateFromFileAsync($src)) ([Windows.Media.MediaProperties.MediaEncodingProfile])
$want = [Windows.Media.MediaProperties.MediaEncodingProfile]::CreateWmv([Windows.Media.MediaProperties.VideoEncodingQuality]::HD720p)
$want.Video.Bitrate = $VideoBitrate
if ($have.Video.FrameRate.Numerator) { $want.Video.FrameRate.Numerator = $have.Video.FrameRate.Numerator; $want.Video.FrameRate.Denominator = $have.Video.FrameRate.Denominator }
"source: {0} {1}x{2} @ {3}/{4}, audio {5} {6}Hz {7}ch" -f $have.Video.Subtype,$have.Video.Width,$have.Video.Height,$have.Video.FrameRate.Numerator,$have.Video.FrameRate.Denominator,$have.Audio.Subtype,$have.Audio.SampleRate,$have.Audio.ChannelCount
$prep = Wait-Op ((New-Object Windows.Media.Transcoding.MediaTranscoder).PrepareFileTranscodeAsync($src, $dst, $want)) ([Windows.Media.Transcoding.PrepareTranscodeResult])
if (-not $prep.CanTranscode) { throw "cannot convert: $($prep.FailureReason)" }
$act.MakeGenericMethod([double]).Invoke($null, @($prep.TranscodeAsync())).Wait()
$new = Wait-Op ([Windows.Media.MediaProperties.MediaEncodingProfile]::CreateFromFileAsync($dst)) ([Windows.Media.MediaProperties.MediaEncodingProfile])
"result: {0} {1}x{2} @ {3}/{4}, audio {5}" -f $new.Video.Subtype,$new.Video.Width,$new.Video.Height,$new.Video.FrameRate.Numerator,$new.Video.FrameRate.Denominator,$new.Audio.Subtype
