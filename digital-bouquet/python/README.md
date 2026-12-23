# Digital Bouquet — Python Procedural 3D Edition

A modular procedural 3D Computer Graphics project in Python that builds a bouquet of roses, lilies, leaves, stems, pleated florist wrapping paper, and a decorative bow out of thousands of voxel particles, then animates its dissolution into a swirling particle cloud and smooth reconstruction.

## Features

- **Purely Procedural Geometry**: Mathematical parametric surfaces for multi-layered roses, 6-petal lilies with stamens, tapered leaves with midribs, curved stems, pleated cone wrap, and a 3D ribbon bow.
- **Directional Lighting & Shading**: Surface normals computed from parametric grids with Lambertian directional + soft wrap lighting.
- **Organic Particle System**: Per-particle staggered timing, cubic easing, tangential swirl, and 3D trigonometric turbulence.
- **Streaming Video Export**: Pipes raw RGB frames directly to `ffmpeg` without buffering all frames in RAM; falls back gracefully to Pillow GIF if `ffmpeg` is missing.
- **External `uv` Environment**: Zero vendored libraries in Git; dependencies live in `uv`'s global cache and an external virtual environment.

## Architecture

```text
digital-bouquet/python/
├── main.py              # CLI entry point
├── pyproject.toml       # Project metadata & dependencies (uv)
├── setup_mac.sh         # macOS bootstrap script
├── setup_linux.sh       # Linux bootstrap script
├── setup_windows.ps1    # Windows PowerShell bootstrap script
├── src/
│   ├── config.py        # Centralized palette, bouquet, particle, animation, render presets
│   ├── geometry.py      # Smoothstep/easing, grid normals, lighting, turbulence, GeometryBuffer
│   ├── flowers.py       # Parametric lily & rose generators
│   ├── leaves.py        # Parametric leaf & stem generators
│   ├── bouquet.py       # Florist wrap, bow, and phyllotaxis flower arrangement
│   ├── particles.py     # ParticleSystem dispersion & reconstruction
│   ├── animation.py     # 4-phase timeline & camera orbit
│   └── renderer.py      # Streaming Matplotlib Agg -> FFmpeg/Pillow exporter
└── tests/
    └── test_bouquet.py  # Automated geometry, particle, timeline, and path tests
```

## Requirements

- Python 3.10+
- [`uv`](https://docs.astral.sh/uv/) (installed automatically by the setup scripts if missing)
- `ffmpeg` (optional, required for `.mp4` export; `.gif` works without it)

## Installation & Setup

All setup scripts place the virtual environment **outside the repository** (`~/.cache/uv-envs/digital-bouquet` on macOS/Linux, `%LOCALAPPDATA%\uv-envs\digital-bouquet` on Windows).

### macOS
```bash
chmod +x setup_mac.sh && ./setup_mac.sh
```

### Linux
```bash
chmod +x setup_linux.sh && ./setup_linux.sh
```

### Windows (PowerShell)
```powershell
.\setup_windows.ps1
```

## Running & Generating Video

Fast preview (9,000 particles, 15 fps, 640×640):
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/digital-bouquet" uv run python main.py --quality preview
```

High-quality MP4 render (28,000 particles, 24 fps, 990×990):
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/digital-bouquet" uv run python main.py --quality high
```

Custom parameters:
```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/digital-bouquet" uv run python main.py \
  --roses 5 --lilies 5 --particles 35000 --fps 30 --duration 12 --format mp4
```

## Running Tests

```bash
UV_PROJECT_ENVIRONMENT="$HOME/.cache/uv-envs/digital-bouquet" uv run pytest -v
```

## Troubleshooting

- **`ffmpeg` not found**: Install it (`brew install ffmpeg`, `sudo apt install ffmpeg`, or `winget install Gyan.FFmpeg`) or pass `--format gif`.
- **Slow rendering**: Use `--quality preview` or reduce `--particles` (e.g., `--particles 8000`).
