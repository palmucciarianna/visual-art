# Digital Bouquet — C++17 / OpenGL 4.1 Core Profile Edition

A real-time GPU-accelerated 3D Computer Graphics implementation of the Digital Bouquet using **C++17**, **OpenGL 4.1 Core Profile**, **GLSL 4.10**, **GLFW**, **GLAD**, **GLM**, and **CMake**. Designed for native compatibility with **macOS Apple Silicon (M1–M5)**, Windows 10/11, and Linux.

## Features

- **OpenGL 4.1 Core Profile**: Fully compatible with macOS without compute shaders or SSBOs.
- **GPU Instanced Voxel Rendering**: Renders up to 36,000+ 3D cube voxels in a single `glDrawElementsInstanced` draw call.
- **GLSL 4.10 Procedural Particle Animation**: Smoothstep + cubic easing, per-particle stagger, tangential swirl, and 3D trigonometric turbulence computed directly in the vertex shader.
- **Blinn-Phong Lighting**: Directional diffuse, wrap back-light, specular highlights, and fresnel rim glow in `voxel.frag`.
- **Interactive Camera & Playback**: Mouse orbit, scroll zoom, pause/play, restart, speed control, and preview/high-quality toggle.
- **Streaming MP4 Export**: Headless `--export-mp4` mode pipes raw RGB frames one at a time to `ffmpeg` without buffering frames in RAM.
- **Zero Vendored Dependencies**: `FetchContent` stores GLFW, GLAD, and GLM in an external shared cache outside the repository, and builds happen in an external build directory.

## Architecture

```text
digital-bouquet/cpp-opengl/
├── CMakeLists.txt
├── setup_mac.sh / setup_linux.sh / setup_windows.ps1
├── include/
│   ├── Application.h       # GLFW window, input callbacks, interactive & export loops
│   ├── Animation.h         # 4-phase timeline controller
│   ├── Bouquet.h           # Bouquet composition, florist wrap, bow
│   ├── Camera.h            # Perspective orbit camera (Z-up)
│   ├── Flower.h            # Rose, lily, leaf, stem procedural interfaces
│   ├── Mesh.h              # VAO/VBO/EBO RAII wrapper
│   ├── ParticleSystem.h    # Instanced unit-cube VAO + per-instance VBOs
│   ├── Renderer.h          # OpenGL 4.1 render pass
│   └── Shader.h            # GLSL 4.10 compile/link/uniform helper
├── src/
│   ├── main.cpp
│   ├── Application.cpp
│   ├── Animation.cpp
│   ├── Bouquet.cpp
│   ├── Camera.cpp
│   ├── Flower.cpp
│   ├── Rose.cpp
│   ├── Lily.cpp
│   ├── Leaf.cpp
│   ├── Mesh.cpp
│   ├── ParticleSystem.cpp
│   ├── Renderer.cpp
│   └── Shader.cpp
└── shaders/
    ├── voxel.vert          # Instanced voxel animation & transform
    ├── voxel.frag          # Blinn-Phong + fresnel shading
    ├── flower.vert         # Solid mesh vertex shader
    └── flower.frag         # Solid mesh fragment shader
```

## Requirements

- CMake 3.20+
- C++17 compiler (Clang on macOS, GCC/Clang on Linux, MSVC on Windows)
- Git (for `FetchContent`)
- `ffmpeg` (optional, only needed for `--export-mp4`)

## Build Instructions

All setup scripts configure an **external build directory** and **external dependency cache** so nothing is polluted inside the Git repository.

### macOS (Apple Silicon / Intel)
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

## Running & Controls

Run from the external build directory printed at the end of setup:
```bash
cd ~/.cache/cpp-builds/digital-bouquet
./digital_bouquet
```

CLI flags:
- `--preview` — start in lower-density preview mode (11,000 voxels)
- `--export-mp4` — render 10 seconds headlessly and stream frames to `ffmpeg`
- `--output <path>` — output MP4 path (default: `output/digital_bouquet_cpp.mp4`)

Interactive controls:
- **Left Mouse Drag**: Orbit camera
- **Scroll Wheel**: Zoom in/out
- **Space**: Pause / Resume animation
- **R**: Restart animation
- **Up / Right Arrow**: Increase animation speed
- **Down / Left Arrow**: Decrease animation speed
- **P**: Toggle Preview / High quality
- **ESC**: Exit

## Animation Phases

1. **0% – 20% (`Bouquet`)**: Full bouquet hold.
2. **20% – 50% (`Dissolve`)**: Staggered smoothstep + swirl dispersion into a 3D cloud.
3. **50% – 70% (`Cloud`)**: Suspended particle cloud with gentle turbulence drift.
4. **70% – 100% (`Reconstruct`)**: Smooth return of each voxel to its origin.

## Troubleshooting

- **macOS OpenGL context fails**: Ensure `glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE)` is active (already configured in `Application.cpp`).
- **Missing `shaders/` at runtime**: Always run `./digital_bouquet` from the build directory where CMake copied `shaders/`, or pass `--shaders /path/to/shaders`.
