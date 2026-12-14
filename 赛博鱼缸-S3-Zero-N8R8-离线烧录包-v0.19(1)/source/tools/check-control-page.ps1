$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
$source=[IO.File]::ReadAllText((Join-Path $projectRoot 'firmware/CyberAquariumC3/WebPage.h'))
$html=$source.Split(@('R"HTML('),[StringSplitOptions]::None)[1].Split(@(')HTML";'),[StringSplitOptions]::None)[0]
$sha=[Security.Cryptography.SHA256]::Create()
try{$hash=([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($html)))).Replace('-','').ToLower()}finally{$sha.Dispose()}
$header=[IO.File]::ReadAllText((Join-Path $projectRoot 'firmware/CyberAquariumC3/ControlPageGzip.h'))
if($header -notmatch ('Source SHA256: '+$hash)){throw 'Control page gzip is stale. Run tools/build-control-page.py before compiling.'}
Write-Output 'Control page source hash matches generated gzip.'
