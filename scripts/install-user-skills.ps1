# Copy the three skills into user-level directories used by coding agents.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$src = Join-Path $root ".agents\skills"
$names = @("generate-avatar", "blood", "tinyasr")
$destRoots = @(
  (Join-Path $env:USERPROFILE ".agents\skills"),
  (Join-Path $env:USERPROFILE ".claude\skills"),
  (Join-Path $env:USERPROFILE ".cursor\skills"),
  (Join-Path $env:USERPROFILE ".codex\skills"),
  (Join-Path $env:USERPROFILE ".devin\skills")
)

foreach ($destRoot in $destRoots) {
  New-Item -ItemType Directory -Force -Path $destRoot | Out-Null
  foreach ($name in $names) {
    $from = Join-Path $src $name
    $to = Join-Path $destRoot $name
    if (Test-Path $to) {
      Remove-Item -Recurse -Force $to
    }
    Copy-Item -Recurse -Force $from $to
    Write-Host "installed $to"
  }
}
