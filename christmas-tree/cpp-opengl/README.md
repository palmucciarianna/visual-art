# Procedural Christmas Tree — C++17 / OpenGL 4.1 Core Profile

Real-time GPU-accelerated 3D Christmas Tree built with **C++17**, **OpenGL 4.1 Core Profile**, **GLSL 4.10**, **GLFW**, **GLAD**, **GLM**, and **CMake** (compatible with macOS Apple Silicon, Windows, and Linux).

## Features

- **Instanced GPU Rendering**: Thousands of 3D needle prisms, ornaments, spiral garland beads, fairy lights, sky stars, and falling snow rendered via `glDrawElementsInstanced`.
- **Progressive Growth Animation**: Bottom-to-top staggered reveal controlled in GLSL shaders.
- **Interactive Camera & Playback**: Orbit, zoom, pause, restart, speed control, and preview/high-quality toggle.
- **Streaming MP4 Export**: Optional `--export-mp4` pipes raw RGB frames to `ffmpeg` without buffering frames in RAM.
- **Shared External Caches**: Reuses `~/.cache/cpp-deps` (shared with `digital-bouquet`) and builds in `~/.cache/cpp-builds/christmas-tree`.

## Build & Run

### macOS
```bash
chmod +x setup_mac.sh && ./setup_mac.sh
cd ~/.cache/cpp-builds/christmas-tree && ./christmas_tree
```

### Linux
```bash
chmod +x setup_linux.sh && ./setup_linux.sh
cd ~/.cache/cpp-builds/christmas-tree && ./christmas_tree
```

### Windows (PowerShell)
```powershell
.\setup_windows.ps1
Set-Location "$env:LOCALAPPDATA\cpp-builds\christmas-tree\Release"; .\christmas_tree.exe
```

## Controls
- **Left Mouse Drag**: Orbit camera
- **Scroll Wheel**: Zoom
- **Space**: Pause / Resume
- **R**: Restart animation
- **Arrow Keys**: Adjust animation speed
- **P**: Toggle Preview / High quality
- **ESC**: Exit
