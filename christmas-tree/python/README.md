# Procedural Christmas Tree — Python (ModernGL + GLFW)

Real-time GPU-accelerated procedural 3D Christmas Tree built with **Python 3**, **NumPy**, **ModernGL**, **GLFW**, and **GLSL 4.10** shaders.

## Features

- **Procedural Tree & Instanced Foliage**: Tapered trunk, layered primary/secondary branches, and thousands of instanced 3D needle prisms.
- **Festive Decorations**: Multi-colored spherical ornaments, parametric spiral garland (`garland_point`), warm emissive fairy lights, and a 3D 5-pointed golden star.
- **Nighttime Atmosphere**: Dark teal sky (`#061a20`), snowy ground plane, distant stars, and falling snow particles.
- **Progressive Growth Animation**: Bottom-to-top staggered appearance of trunk, foliage, garland, ornaments, fairy lights, and star.
- **Streaming MP4 Export**: Optional `--export-mp4` flag pipes frames directly to `ffmpeg` without buffering frames in RAM.

## Setup (`uv` external environment)

### macOS / Linux
```bash
chmod +x setup_mac.sh && ./setup_mac.sh   # or ./setup_linux.sh
```

### Windows (PowerShell)
```powershell
.\setup_windows.ps1
```

## Running

Interactive real-time window:
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/christmas-tree" uv run python main.py
```

Headless MP4 export:
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/christmas-tree" uv run python main.py --export-mp4 --quality high
```

Run tests:
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/christmas-tree" uv run pytest -v
```

## Controls
- **Left Mouse Drag**: Orbit camera
- **Scroll Wheel**: Zoom
- **Space**: Pause / Resume
- **R**: Restart animation
- **Arrow Keys**: Adjust animation speed
- **ESC**: Exit
