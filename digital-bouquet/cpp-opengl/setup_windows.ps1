$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $env:LOCALAPPDATA "cpp-builds\digital-bouquet"
$DepsDir = Join-Path $env:LOCALAPPDATA "cpp-deps"

foreach ($tool in @("cmake", "git")) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Write-Error "$tool is required on PATH."
        exit 1
    }
}

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
New-Item -ItemType Directory -Force -Path $DepsDir | Out-Null

cmake -S $ScriptDir -B $BuildDir `
  -DFETCHCONTENT_BASE_DIR="$DepsDir"

cmake --build $BuildDir --config Release

Write-Host ""
Write-Host "Build complete! Run from external build directory:"
Write-Host "  Set-Location '$BuildDir\Release'; .\digital_bouquet.exe"
