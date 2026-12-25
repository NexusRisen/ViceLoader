# Build ViceMenu.elf and ViceLoader.elf (PS5 FW 14.42) using Docker on Windows.
$ErrorActionPreference = "Stop"

$ImageName = "vice-loader-builder"
$RepoRoot = $PSScriptRoot

Write-Host "==> Building Docker toolchain image ($ImageName)..." -ForegroundColor Cyan
docker build -t $ImageName $RepoRoot

Write-Host "==> Compiling ViceMenu.elf and ViceLoader.elf..." -ForegroundColor Cyan
docker run --rm -v "${RepoRoot}:/workspace" $ImageName

Write-Host "==> Done! Output binaries:" -ForegroundColor Green
Get-Item "$RepoRoot\ViceMenu\ViceMenu.elf", "$RepoRoot\ViceLoader\ViceLoader.elf" | Select-Object FullName, Length, LastWriteTime
