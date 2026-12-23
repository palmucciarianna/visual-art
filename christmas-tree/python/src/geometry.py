"""Shared math, silhouette, and primitive mesh builders."""

import numpy as np
from numpy.typing import NDArray

Float32Array = NDArray[np.float32]
Uint32Array = NDArray[np.uint32]


def smoothstep(x: float | NDArray[np.float64]) -> float | NDArray[np.float64]:
    """Hermite smoothstep clamped to [0, 1]."""
    t = np.clip(x, 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def tree_radius_at(z: float | NDArray[np.float64], height: float, base_radius: float) -> float | NDArray[np.float64]:
    """Tapered evergreen silhouette radius at height z."""
    q = np.clip(np.asarray(z, dtype=np.float64) / max(height, 1e-4), 0.0, 1.0)
    return base_radius * ((1.0 - q) ** 0.82)


def perspective(fov_deg: float, aspect: float, near: float, far: float) -> Float32Array:
    """Column-major 4x4 perspective projection matrix for OpenGL."""
    f = 1.0 / np.tan(np.radians(fov_deg) * 0.5)
    mat = np.zeros((4, 4), dtype=np.float32)
    mat[0, 0] = f / max(aspect, 1e-4)
    mat[1, 1] = f
    mat[2, 2] = (far + near) / (near - far)
    mat[2, 3] = (2.0 * far * near) / (near - far)
    mat[3, 2] = -1.0
    return mat


def look_at(eye: NDArray[np.float64], target: NDArray[np.float64], up: NDArray[np.float64]) -> Float32Array:
    """Column-major 4x4 view matrix."""
    f = target - eye
    f = f / np.maximum(np.linalg.norm(f), 1e-8)
    s = np.cross(f, up)
    s = s / np.maximum(np.linalg.norm(s), 1e-8)
    u = np.cross(s, f)

    mat = np.eye(4, dtype=np.float32)
    mat[0, :3] = s.astype(np.float32)
    mat[1, :3] = u.astype(np.float32)
    mat[2, :3] = -f.astype(np.float32)
    mat[0, 3] = -float(np.dot(s, eye))
    mat[1, 3] = -float(np.dot(u, eye))
    mat[2, 3] = float(np.dot(f, eye))
    return mat


def make_unit_sphere(stacks: int = 10, slices: int = 14) -> tuple[Float32Array, Uint32Array]:
    """Generate a unit sphere (pos3, normal3) and triangle indices."""
    verts = []
    indices = []
    for i in range(stacks + 1):
        phi = np.pi * i / stacks
        sp, cp = np.sin(phi), np.cos(phi)
        for j in range(slices + 1):
            theta = 2.0 * np.pi * j / slices
            x = sp * np.cos(theta)
            y = sp * np.sin(theta)
            z = cp
            verts.append([x, y, z, x, y, z])

    stride = slices + 1
    for i in range(stacks):
        for j in range(slices):
            a = i * stride + j
            b = a + stride
            indices.extend([a, b, a + 1, b, b + 1, a + 1])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def make_needle_prism() -> tuple[Float32Array, Uint32Array]:
    """Generate a slender 3D diamond-prism needle cluster for instanced foliage."""
    verts = np.asarray([
        # Base tip -> mid ring -> outer tip
        [0.0,  0.0,  0.0,  0.0, -1.0,  0.0],
        [0.14, 0.28, 0.0,  0.6,  0.2,  0.8],
        [0.0,  0.28, 0.14, 0.0,  0.2,  1.0],
        [-0.14, 0.28, 0.0, -0.6, 0.2,  0.8],
        [0.0,  0.28, -0.14, 0.0, 0.2, -1.0],
        [0.0,  1.0,  0.0,  0.0,  1.0,  0.0],
    ], dtype=np.float32)
    indices = np.asarray([
        0, 1, 2,  0, 2, 3,  0, 3, 4,  0, 4, 1,
        5, 2, 1,  5, 3, 2,  5, 4, 3,  5, 1, 4,
    ], dtype=np.uint32)
    return verts, indices


def make_unit_cylinder(segments: int = 12) -> tuple[Float32Array, Uint32Array]:
    """Generate a unit cylinder along Z in [0, 1] with radius 1."""
    verts = []
    indices = []
    for ring, z in enumerate((0.0, 1.0)):
        for j in range(segments + 1):
            a = 2.0 * np.pi * j / segments
            ca, sa = np.cos(a), np.sin(a)
            verts.append([ca, sa, z, ca, sa, 0.0])

    stride = segments + 1
    for j in range(segments):
        a = j
        b = j + stride
        indices.extend([a, a + 1, b, b, a + 1, b + 1])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)
