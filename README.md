# Visual Art — Procedural 3D & Real-Time Graphics

A collection of procedural visual-art experiments, each implemented twice:
1. **Python** — mathematical geometry generation, particle simulation, and video export (`uv`-managed, zero vendored dependencies).
2. **C++ / OpenGL 4.1 Core Profile** — GPU-accelerated instanced rendering, custom GLSL 4.10 shaders, interactive camera, and optional FFmpeg frame streaming.

## Projects

| Project | Python | C++ / OpenGL 4.1 | Description |
| :--- | :--- | :--- | :--- |
| **Digital Bouquet** | [`digital-bouquet/python`](digital-bouquet/python/README.md) | [`digital-bouquet/cpp-opengl`](digital-bouquet/cpp-opengl/README.md) | Procedural 3D bouquet of roses, lilies, leaves, stems, wrapping paper, and bow that dissolves into a voxel particle cloud and reconstructs. |

## Repository Structure

```text
visual-art/
├── README.md
├── .gitignore
└── digital-bouquet/
    ├── python/       # Procedural Python implementation (NumPy, Matplotlib/Pillow, uv)
    └── cpp-opengl/   # Real-time OpenGL 4.1 Core implementation (C++17, CMake, GLFW, GLAD, GLM)
```
