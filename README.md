# Visual Art — Procedural 3D & Real-Time Graphics

A collection of **7 procedural visual-art experiments**, each implemented twice:
1. **Python** — mathematical geometry generation & real-time **ModernGL + GLFW** (or streaming video/GIF export for Digital Bouquet), managed with **`uv`** (zero vendored dependencies).
2. **C++17 / OpenGL 4.1 Core Profile** — GPU-accelerated rendering, custom GLSL 4.10 shaders, interactive camera, and CMake with shared external dependency caches (`~/.cache/cpp-deps`).

## Projects

| Project | Python | C++ / OpenGL 4.1 | Description |
| :--- | :--- | :--- | :--- |
| **Digital Bouquet** | [`digital-bouquet/python`](digital-bouquet/python/README.md) | [`digital-bouquet/cpp-opengl`](digital-bouquet/cpp-opengl/README.md) | Procedural 3D bouquet of roses, lilies, leaves, stems, wrapping paper, and bow dissolving into a voxel cloud. |
| **Christmas Tree** | [`christmas-tree/python`](christmas-tree/python/README.md) | [`christmas-tree/cpp-opengl`](christmas-tree/cpp-opengl/README.md) | Procedural 3D Christmas tree with instanced pine needles, ornaments, spiral garland, fairy lights, golden star, and snow. |
| **Ice Flower** | [`ice-flower/python`](ice-flower/python/README.md) | [`ice-flower/cpp-opengl`](ice-flower/cpp-opengl/README.md) | Crystalline 3D flower on a frozen lake with polygonal ice cracks, snow stars, and fresnel shading. |
| **Fireworks** | [`fireworks/python`](fireworks/python/README.md) | [`fireworks/cpp-opengl`](fireworks/cpp-opengl/README.md) | Night-sky firework bursts with gravity, drag, additive particle glow, and city skyline silhouette. |
| **Rose** | [`rose/python`](rose/python/README.md) | [`rose/cpp-opengl`](rose/cpp-opengl/README.md) | 3D crimson rose with layered parametric petals, bud, stem, leaves, and velvet fresnel shading. |
| **Her Garden** | [`her-garden/python`](her-garden/python/README.md) | [`her-garden/cpp-opengl`](her-garden/cpp-opengl/README.md) | Stylized swaying flower field with rolling hills, smooth day/night sky cycle, and glowing fireflies. |
| **Ring / Butterfly** | [`ring-butterfly/python`](ring-butterfly/python/README.md) | [`ring-butterfly/cpp-opengl`](ring-butterfly/cpp-opengl/README.md) | 1,600+ glowing particles morphing between a luminous ring and Temple Fay's butterfly curve. |

## Quick Start — Double-Click Launcher

On **macOS**, double-click [`launchers/studio.command`](launchers/studio.command) to open the **Visual Art Studio** desktop app and launch any of the 14 implementations with one click.

Interactive controls for real-time OpenGL / ModernGL windows:
- **Left Mouse Drag**: Orbit camera (3D scenes)
- **Scroll Wheel** or **`+` / `-` / `W` / `S`**: Zoom in/out (3D scenes)
- **Space**: Pause / Resume
- **R**: Restart animation
- **Arrow Keys**: Adjust speed
- **ESC**: Exit
