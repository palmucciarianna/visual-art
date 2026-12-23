$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$env:UV_PROJECT_ENVIRONMENT = Join-Path $env:LOCALAPPDATA "uv-envs\digital-bouquet"

if (-not (Get-Command uv -ErrorAction SilentlyContinue)) {
    Write-Host "uv not found. Installing via official PowerShell script..."
    powershell -ExecutionPolicy ByPass -c "irm https://astral.sh/uv/install.ps1 | iex"
}

if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) {
    Write-Host "Note: ffmpeg not found. Install ffmpeg (e.g. winget install Gyan.FFmpeg) for MP4 export; GIF fallback works without it."
}

New-Item -ItemType Directory -Force -Path $env:UV_PROJECT_ENVIRONMENT | Out-Null
Set-Location $ScriptDir
uv sync --extra dev

Write-Host ""
Write-Host "Setup complete! Run:"
Write-Host "  `$env:UV_PROJECT_ENVIRONMENT='$($env:UV_PROJECT_ENVIRONMENT)'; uv run python main.py --quality preview"
