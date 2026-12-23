$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)

function Get-StatusBadge($kind) {
    switch ($kind) {
        "bouquet_py"  { if (Test-Path (Join-Path $env:LOCALAPPDATA "uv-envs\digital-bouquet")) { "[ready]" } else { "[setup]" } }
        "bouquet_cpp" { if (Test-Path (Join-Path $env:LOCALAPPDATA "cpp-builds\digital-bouquet\Release\digital_bouquet.exe")) { "[built]" } else { "[build]" } }
        "tree_py"     { if (Test-Path (Join-Path $env:LOCALAPPDATA "uv-envs\christmas-tree")) { "[ready]" } else { "[setup]" } }
        "tree_cpp"    { if (Test-Path (Join-Path $env:LOCALAPPDATA "cpp-builds\christmas-tree\Release\christmas_tree.exe")) { "[built]" } else { "[build]" } }
    }
}

while ($true) {
    Set-Location $RepoRoot
    Clear-Host
    Write-Host ""
    Write-Host "  ╭──────────────────────────────────────────────────────────────╮" -ForegroundColor Magenta
    Write-Host "  │  VISUAL ART STUDIO  -  Procedural 3D & OpenGL 4.1            │" -ForegroundColor White
    Write-Host "  │  Root: $RepoRoot" -ForegroundColor Cyan
    Write-Host "  ╰──────────────────────────────────────────────────────────────╯" -ForegroundColor Magenta
    Write-Host ""
    Write-Host "  ╭──────────────────────────────────────────────────────────────╮" -ForegroundColor Cyan
    Write-Host ("  │  1) Digital Bouquet  | Python (Procedural)      {0,8}   │" -f (Get-StatusBadge "bouquet_py"))
    Write-Host ("  │  2) Digital Bouquet  | C++17 / OpenGL 4.1       {0,8}   │" -f (Get-StatusBadge "bouquet_cpp"))
    Write-Host ("  │  3) Christmas Tree   | Python (ModernGL)        {0,8}   │" -f (Get-StatusBadge "tree_py"))
    Write-Host ("  │  4) Christmas Tree   | C++17 / OpenGL 4.1       {0,8}   │" -f (Get-StatusBadge "tree_cpp"))
    Write-Host "  │  0) Return to parent folder & exit                           │"
    Write-Host "  ╰──────────────────────────────────────────────────────────────╯" -ForegroundColor Cyan
    Write-Host ""
    $choice = Read-Host "  Select an option [0-4]"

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
            Write-Host "Back in parent folder: $RepoRoot" -ForegroundColor Green
            return
        }
        default { Write-Host "Invalid choice." -ForegroundColor Yellow }
    }
    Set-Location $RepoRoot
    Read-Host "Press Enter to return to menu..."
}
