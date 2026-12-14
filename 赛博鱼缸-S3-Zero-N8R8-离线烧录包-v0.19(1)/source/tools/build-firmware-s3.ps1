param([string]$ArduinoCli,[string]$ReleaseName,[switch]$N16R8)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'check-control-page.ps1')
if(-not $ArduinoCli){$command=Get-Command arduino-cli -ErrorAction SilentlyContinue;if($command){$ArduinoCli=$command.Source}}
if(-not $ArduinoCli){$process=Get-Process arduino-cli -ErrorAction SilentlyContinue | Select-Object -First 1;if($process){$ArduinoCli=$process.Path}}
if(-not $ArduinoCli -or -not(Test-Path -LiteralPath $ArduinoCli)){throw 'Open Arduino IDE or pass -ArduinoCli pointing to arduino-cli.exe.'}
$variant = if ($N16R8) {'n16r8'} else {'n8r8'}
if(-not $ReleaseName){$ReleaseName=if($N16R8){'s3-n16r8-v0.19-prism30'}else{'s3-v0.19-prism30'}}
$buildDirectory=Join-Path $env:TEMP $(if ($N16R8) {'cyber-aquarium-s3-n16r8-build'} else {'cyber-aquarium-s3-build'})
if($buildDirectory -match '[^\x00-\x7F]'){throw 'TEMP must be ASCII for the ESP32 Windows toolchain.'}
$sketchDirectory=Join-Path $projectRoot $(if ($N16R8) {'firmware\CyberAquariumS3N16R8'} else {'firmware\CyberAquariumS3'})
$releaseDirectory=Join-Path $projectRoot ('firmware\releases\'+$ReleaseName)
$logDirectory=Join-Path $projectRoot '.build'
New-Item -ItemType Directory -Force $logDirectory | Out-Null
$flash = if ($N16R8) {'16M'} else {'8M'}
$partition = 'custom'
$fqbn="esp32:esp32:esp32s3:CPUFreq=240,FlashSize=$flash,FlashMode=qio,PartitionScheme=$partition,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc"
$appSizeHex=(Import-Csv -LiteralPath (Join-Path $sketchDirectory 'partitions.csv') -Header 'Name','Type','Subtype','Offset','Size','Flags' |
    Where-Object {$_.Name.Trim() -eq 'app0'}).Size.Trim()
$appSize=[Convert]::ToInt32($appSizeHex.Substring(2),16)
$extra=@('--build-property',"upload.maximum_size=$appSize")
$logFile = if ($N16R8) {'compile-s3-n16r8.log'} else {'compile-s3.log'}
& $ArduinoCli compile --fqbn $fqbn --jobs 4 --warnings default --build-path $buildDirectory --output-dir $releaseDirectory @extra $sketchDirectory 2>&1 | Tee-Object -FilePath (Join-Path $logDirectory $logFile)
if($LASTEXITCODE -ne 0){throw "S3 firmware compilation failed: $LASTEXITCODE"}
Copy-Item -LiteralPath (Join-Path $buildDirectory 'boot_app0.bin') -Destination $releaseDirectory
Write-Output "Compiled S3 $variant firmware: $releaseDirectory"
Write-Output 'No upload performed.'
