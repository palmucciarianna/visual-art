# Visual Art — Procedural 3D & Real-Time Graphics

A collection of **9 procedural visual-art experiments**, each implemented twice:
1. **Python** — mathematical geometry generation & real-time **ModernGL + GLFW** / **Pygame** (or streaming video/GIF export for Digital Bouquet), managed with **`uv`** (zero vendored dependencies).
2. **C++17** — GPU-accelerated **OpenGL 4.1 Core Profile** (custom GLSL 4.10 shaders) or **Raylib**, built with CMake and shared external dependency caches (`~/.cache/cpp-deps`).

## Projects

| Project | Python | C++ | Description |
| :--- | :--- | :--- | :--- |
| **Digital Bouquet** | [`digital-bouquet/python`](digital-bouquet/python/README.md) | [`digital-bouquet/cpp-opengl`](digital-bouquet/cpp-opengl/README.md) | Procedural 3D bouquet of roses, lilies, leaves, stems, wrapping paper, and bow dissolving into a voxel cloud. |
| **Christmas Tree** | [`christmas-tree/python`](christmas-tree/python/README.md) | [`christmas-tree/cpp-opengl`](christmas-tree/cpp-opengl/README.md) | Procedural 3D Christmas tree with instanced pine needles, ornaments, spiral garland, fairy lights, golden star, and snow. |
| **Ice Flower** | [`ice-flower/python`](ice-flower/python/README.md) | [`ice-flower/cpp-opengl`](ice-flower/cpp-opengl/README.md) | Crystalline 3D flower on a frozen lake with polygonal ice cracks, snow stars, and fresnel shading. |
| **Fireworks** | [`fireworks/python`](fireworks/python/README.md) | [`fireworks/cpp-opengl`](fireworks/cpp-opengl/README.md) | Night-sky firework bursts with gravity, drag, additive particle glow, and city skyline silhouette. |
| **Rose** | [`rose/python`](rose/python/README.md) | [`rose/cpp-opengl`](rose/cpp-opengl/README.md) | 3D crimson rose with layered parametric petals, bud, stem, leaves, and velvet fresnel shading. |
| **Her Garden** | [`her-garden/python`](her-garden/python/README.md) | [`her-garden/cpp-opengl`](her-garden/cpp-opengl/README.md) | Stylized swaying flower field with rolling hills, smooth day/night sky cycle, and glowing fireflies. |
| **Ring / Butterfly** | [`ring-butterfly/python`](ring-butterfly/python/README.md) | [`ring-butterfly/cpp-opengl`](ring-butterfly/cpp-opengl/README.md) | 1,600+ glowing particles morphing between a luminous ring and Temple Fay's butterfly curve. |
| **New Year 2027** | [`new-year-2027/python`](new-year-2027/python/README.md) | [`new-year-2027/cpp-raylib`](new-year-2027/cpp-raylib/README.md) | Generative night landscape with twinkling stars, snow-capped mountains, shoreline pines, lake reflections, fireworks, and `2027`. |
| **Botanical Bouquet** | [`botanical-bouquet/python`](botanical-bouquet/python/README.md) | [`botanical-bouquet/cpp-raylib`](botanical-bouquet/cpp-raylib/README.md) | Progressive botanical growth: curved stems, pointed leaves, flower buds, and multi-layered opening roses. |

## Quick Start — Double-Click Launcher

On **macOS**, double-click [`launchers/studio.command`](launchers/studio.command) to open the **Visual Art Studio** desktop app and launch any of the 18 implementations with one click.

Interactive controls for real-time OpenGL / ModernGL windows:
- **Left Mouse Drag**: Orbit camera / look around (3D scenes)
- **Scroll Wheel** or **`+` / `-` / `W` / `S`**: Zoom in/out (or **WASD + Q/E** flight in *Her Garden 3D*)
- **Space**: Pause / Resume
- **R**: Restart animation
- **Arrow Keys**: Adjust speed (or move in *Her Garden 3D*)
- **ESC**: Exit

## Sharing with a Basic User (No Dev Setup Required for Python)

If you want to share these projects with someone on macOS who doesn't have Python or developer tools installed:
1. **Share the entire `visual-art/` folder** (via `git clone` or as a `.zip` archive) — do **not** send a single `.command` file alone, because all launcher paths are relative to the root `visual-art/` folder.
2. **First-time Gatekeeper note (macOS ZIP/AirDrop/WhatsApp)**: If the folder was received as a ZIP instead of `git clone`, macOS may block double-clicking `.command` files the first time. Simply **Right-click → Open** on `launchers/studio.command` (or run `chmod +x launchers/*.command` if permissions were stripped).
3. **Python (`🐍`) projects work out of the box**: `launchers/studio.command` automatically falls back to `launchers/menu.command` if `swiftc` is missing, and each Python project automatically installs `uv`, Python, and all dependencies into `~/.cache/uv-envs/` on first launch.
4. **C++ (`⚡`) projects** require `cmake` and Apple's `Xcode Command Line Tools` (`clang++`) to compile on first run.
