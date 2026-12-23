# Visual Art — Procedural 3D & Real-Time Graphics

A collection of procedural 3D visual-art experiments, each implemented twice:
1. **Python** — mathematical geometry generation, particle simulation, and streaming video export (`uv`-managed, zero vendored dependencies).
2. **C++17 / OpenGL 4.1 Core Profile** — GPU-accelerated instanced rendering, custom GLSL 4.10 shaders, interactive camera, and optional FFmpeg frame streaming (CMake + shared external dependency cache).

## Projects

| Project | Python | C++ / OpenGL 4.1 | Description |
| :--- | :--- | :--- | :--- |
| **Digital Bouquet** | [`digital-bouquet/python`](digital-bouquet/python/README.md) | [`digital-bouquet/cpp-opengl`](digital-bouquet/cpp-opengl/README.md) | Procedural 3D bouquet of roses, lilies, leaves, stems, wrapping paper, and bow that dissolves into a voxel particle cloud and reconstructs. |
| **Christmas Tree** | [`christmas-tree/python`](christmas-tree/python/README.md) | [`christmas-tree/cpp-opengl`](christmas-tree/cpp-opengl/README.md) | Procedural 3D Christmas tree with instanced pine needles, ornaments, spiral garland, fairy lights, golden star, snowy ground, and falling snow. |

## Repository Structure

```text
visual-art/
├── README.md
├── .gitignore
├── digital-bouquet/
│   ├── python/       # NumPy + Matplotlib/Pillow streaming renderer (uv)
│   └── cpp-opengl/   # C++17 + OpenGL 4.1 Core instanced voxel renderer
└── christmas-tree/
    ├── python/       # NumPy + ModernGL + GLFW + GLSL 4.10 real-time renderer (uv)
    └── cpp-opengl/   # C++17 + OpenGL 4.1 Core instanced tree & decorations
```

## Quick Start — How to Launch Each Project (macOS / Linux / Windows)

### Double-Click Launchers (`launchers/`)
On **macOS** (Finder double-click) or **Linux/Windows**, you can use the scripts in [`launchers/`](launchers/):
- [`launchers/menu.command`](launchers/menu.command) — Interactive menu to launch any of the 4 projects and return to `visual-art/`
- [`launchers/digital_bouquet_python.command`](launchers/digital_bouquet_python.command)
- [`launchers/digital_bouquet_cpp.command`](launchers/digital_bouquet_cpp.command)
- [`launchers/christmas_tree_python.command`](launchers/christmas_tree_python.command)
- [`launchers/christmas_tree_cpp.command`](launchers/christmas_tree_cpp.command)
- [`launchers/back_to_parent.command`](launchers/back_to_parent.command) — Opens/returns to the parent `visual-art/` folder
- [`launchers/menu.ps1`](launchers/menu.ps1) — Windows PowerShell interactive launcher for all 4 projects

All environments and build artifacts are stored **outside this repository** (`~/.cache/uv-envs/...`, `~/.cache/cpp-deps`, `~/.cache/cpp-builds/...` on macOS/Linux; `%LOCALAPPDATA%` on Windows).

### 1. Digital Bouquet — Python
```bash
cd digital-bouquet/python
./setup_mac.sh          # or ./setup_linux.sh / .\setup_windows.ps1
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/digital-bouquet" uv run python main.py --quality preview
```

### 2. Digital Bouquet — C++ / OpenGL 4.1
```bash
cd digital-bouquet/cpp-opengl
./setup_mac.sh          # or ./setup_linux.sh / .\setup_windows.ps1
cd ~/.cache/cpp-builds/digital-bouquet && ./digital_bouquet
```

### 3. Christmas Tree — Python (ModernGL)
```bash
cd christmas-tree/python
./setup_mac.sh          # or ./setup_linux.sh / .\setup_windows.ps1
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/christmas-tree" uv run python main.py
```

### 4. Christmas Tree — C++ / OpenGL 4.1
```bash
cd christmas-tree/cpp-opengl
./setup_mac.sh          # or ./setup_linux.sh / .\setup_windows.ps1
cd ~/.cache/cpp-builds/christmas-tree && ./christmas_tree
```

## Interactive Controls (OpenGL / ModernGL Apps)
- **Left Mouse Drag**: Orbit camera
- **Scroll Wheel**: Zoom in/out
- **Space**: Pause / Resume animation
- **R**: Restart animation
- **Arrow Keys**: Adjust animation speed
- **P**: Toggle Preview / High quality (C++ apps)
- **ESC**: Exit
