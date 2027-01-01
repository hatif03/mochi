# Pack a downloadable Windows folder. Run from the repo root after a release build.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root "dist\mochi-windows-x64"
if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force -Path $out, (Join-Path $out "models"), (Join-Path $out "assets\avatar") | Out-Null
Copy-Item (Join-Path $root "app\mochi.exe") (Join-Path $out "mochi.exe")
Copy-Item (Join-Path $root "engine\mochi-engine.exe") (Join-Path $out "mochi-engine.exe")
Copy-Item (Join-Path $root "LICENSE") $out
Copy-Item (Join-Path $root "NOTICE") $out
Copy-Item (Join-Path $root "assets\avatar\mochi.json") (Join-Path $out "assets\avatar\mochi.json")
Copy-Item (Join-Path $root "assets\avatar\mochi.svg") (Join-Path $out "assets\avatar\mochi.svg")
Copy-Item (Join-Path $root "docs\INSTALL.md") (Join-Path $out "INSTALL.md")
@"
@echo off
cd /d "%~dp0"
start "" mochi.exe
"@ | Set-Content -Encoding ASCII (Join-Path $out "Start Mochi.bat")
@"
@echo off
cd /d "%~dp0"
start "" mochi.exe setup
"@ | Set-Content -Encoding ASCII (Join-Path $out "Start Setup.bat")
$zip = Join-Path $root "dist\mochi-windows-x64.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $out -DestinationPath $zip
Get-FileHash -Algorithm SHA256 $zip | Format-List
Write-Host "packed $zip"
