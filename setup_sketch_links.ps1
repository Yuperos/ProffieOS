# Links repo source folders into ProffieOS/ so Arduino can compile the sketch
# without copying the tree. Run once after clone/checkout (Windows junctions).
$ErrorActionPreference = 'Stop'
$sketchDir = $PSScriptRoot
$repoRoot = Split-Path $sketchDir -Parent
$skip = @('ProffieOS', '.git', '.github', 'agent-tools')

Get-ChildItem $repoRoot -Directory | Where-Object { $skip -notcontains $_.Name } | ForEach-Object {
  $linkPath = Join-Path $sketchDir $_.Name
  if (Test-Path $linkPath) {
    Write-Host "OK  $($_.Name)"
    return
  }
  cmd /c "mklink /J `"$linkPath`" `"$($_.FullName)`"" | Out-Null
  Write-Host "LINK $($_.Name)"
}

Write-Host "Done. Open ProffieOS.ino in Arduino IDE and compile."