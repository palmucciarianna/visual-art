$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)

while ($true) {
    Set-Location $RepoRoot
    Clear-Host
    Write-Host "=============================================="
    Write-Host "  Visual Art — Project Launcher (Windows)"
    Write-Host "  Root: $RepoRoot"
    Write-Host "=============================================="
    Write-Host "  1) Digital Bouquet  — Python (preview render)"
    Write-Host "  2) Digital Bouquet  — C++ / OpenGL 4.1"
    Write-Host "  3) Christmas Tree   — Python (ModernGL)"
    Write-Host "  4) Christmas Tree   — C++ / OpenGL 4.1"
    Write-Host "  0) Return to parent folder & exit"
    Write-Host "=============================================="
    $choice = Read-Host "Select an option [0-4]"

    switch ($choice) {
        "1" {
            $env:UV_PROJECT_ENVIRONMENT = Join-Path $env:LOCALAPPDATA "uv-envs\digital-bouquet"
            if (-not (Test-Path $env:UV_PROJECT_ENVIRONMENT)) { & "$RepoRoot\digital-bouquet\python\setup_windows.ps1" }
            Set-Location "$RepoRoot\digital-bouquet\python"
            uv run python main.py --quality preview
        }
        "2" {
            $buildDir = Join-Path $env:LOCALAPPDATA "cpp-builds\digital-bouquet\Release"
            if (-not (Test-Path "$buildDir\digital_bouquet.exe")) { & "$RepoRoot\digital-bouquet\cpp-opengl\setup_windows.ps1" }
            Set-Location $buildDir
            .\digital_bouquet.exe
        }
        "3" {
            $env:UV_PROJECT_ENVIRONMENT = Join-Path $env:LOCALAPPDATA "uv-envs\christmas-tree"
            if (-not (Test-Path $env:UV_PROJECT_ENVIRONMENT)) { & "$RepoRoot\christmas-tree\python\setup_windows.ps1" }
            Set-Location "$RepoRoot\christmas-tree\python"
            uv run python main.py
        }
        "4" {
            $buildDir = Join-Path $env:LOCALAPPDATA "cpp-builds\christmas-tree\Release"
            if (-not (Test-Path "$buildDir\christmas_tree.exe")) { & "$RepoRoot\christmas-tree\cpp-opengl\setup_windows.ps1" }
            Set-Location $buildDir
            .\christmas_tree.exe
        }
        "0" {
            Set-Location $RepoRoot
            Write-Host "Back in parent folder: $RepoRoot"
            return
        }
        default { Write-Host "Invalid choice." }
    }
    Set-Location $RepoRoot
    Read-Host "Press Enter to return to menu..."
}
