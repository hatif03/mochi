# Point vendor skill directories at the canonical .agents/skills tree.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$canonical = Join-Path $root ".agents\skills"
$mirrors = @(
  ".claude\skills",
  ".cursor\skills",
  ".codex\skills",
  ".devin\skills",
  ".github\skills"
)

foreach ($rel in $mirrors) {
  $path = Join-Path $root $rel
  $parent = Split-Path -Parent $path
  New-Item -ItemType Directory -Force -Path $parent | Out-Null
  if (Test-Path $path) {
    $item = Get-Item $path -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
      cmd /c "rmdir `"$path`""
    } else {
      Remove-Item -Recurse -Force $path
    }
  }
  cmd /c "mklink /J `"$path`" `"$canonical`""
  if ($LASTEXITCODE -ne 0) {
    throw "failed to junction $path"
  }
}
