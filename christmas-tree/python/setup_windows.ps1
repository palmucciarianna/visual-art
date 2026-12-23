$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$env:UV_PROJECT_ENVIRONMENT = Join-Path $env:LOCALAPPDATA "uv-envs\christmas-tree"

if (-not (Get-Command uv -ErrorAction SilentlyContinue)) {
    powershell -ExecutionPolicy ByPass -c "irm https://astral.sh/uv/install.ps1 | iex"
}

New-Item -ItemType Directory -Force -Path $env:UV_PROJECT_ENVIRONMENT | Out-Null
Set-Location $ScriptDir
uv sync --extra dev

Write-Host ""
Write-Host "Setup complete! Run:"
Write-Host "  `$env:UV_PROJECT_ENVIRONMENT='$($env:UV_PROJECT_ENVIRONMENT)'; uv run python main.py"
