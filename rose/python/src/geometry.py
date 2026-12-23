"""Procedural 3D Rose geometry (petals, bud, curved stem, and leaves)."""

import numpy as np
from numpy.typing import NDArray

Float32 = NDArray[np.float32]
Uint32 = NDArray[np.uint32]


def perspective(fov_deg: float, aspect: float, near: float, far: float) -> Float32:
    f = 1.0 / np.tan(np.radians(fov_deg) * 0.5)
    m = np.zeros((4, 4), dtype=np.float32)
    m[0, 0] = f / max(aspect, 1e-4)
    m[1, 1] = f
    m[2, 2] = (far + near) / (near - far)
    m[2, 3] = (2.0 * far * near) / (near - far)
    m[3, 2] = -1.0
    return m


def look_at(eye: NDArray[np.float64], target: NDArray[np.float64], up: NDArray[np.float64]) -> Float32:
    f = target - eye
    f /= np.maximum(np.linalg.norm(f), 1e-8)
    s = np.cross(f, up)
    s /= np.maximum(np.linalg.norm(s), 1e-8)
    u = np.cross(s, f)
    m = np.eye(4, dtype=np.float32)
    m[0, :3] = s
    m[1, :3] = u
    m[2, :3] = -f
    m[0, 3] = -float(np.dot(s, eye))
    m[1, 3] = -float(np.dot(u, eye))
    m[2, 3] = float(np.dot(f, eye))
    return m


def _compute_grid_normals(pts: np.ndarray) -> np.ndarray:
    du = np.gradient(pts, axis=0)
    dv = np.gradient(pts, axis=1)
    n = np.cross(du, dv)
    norm = np.linalg.norm(n, axis=-1, keepdims=True)
    return n / np.maximum(norm, 1e-6)


def build_rose_mesh() -> tuple[Float32, Uint32]:
    """Build 3D rose petals, central bud, stem, and two leaves: (pos3, norm3, col3)."""
    verts: list[list[float]] = []
    indices: list[int] = []

    def add_grid(pts: np.ndarray, cols: np.ndarray) -> None:
        norms = _compute_grid_normals(pts)
        h, w, _ = pts.shape
        base = len(verts)
        for i in range(h):
            for j in range(w):
                p, n, c = pts[i, j], norms[i, j], cols[i, j]
                verts.append([float(p[0]), float(p[1]), float(p[2]), float(n[0]), float(n[1]), float(n[2]), float(c[0]), float(c[1]), float(c[2])])
        for i in range(h - 1):
            for j in range(w - 1):
                a = base + i * w + j
                b = a + w
                indices.extend([a, a + 1, b, b, a + 1, b + 1])

    # 1. Layered rose petals
    nu, nv = 24, 16
    u = np.linspace(0.0, 1.0, nu)
    v = np.linspace(-1.0, 1.0, nv)
    U, V = np.meshgrid(u, v)
    inner_col = np.array([0.74, 0.09, 0.24])
    outer_col = np.array([0.90, 0.18, 0.31])
    rim_col = np.array([1.00, 0.51, 0.58])

    for i in range(21):
        theta = i * (2.0 * np.pi / 7.0) + (i // 7) * 0.45
        layer = i // 7
        radius = 0.18 + 0.17 * layer
        height = 0.45 + 0.16 * layer
        width = (0.12 + 0.24 * U) * np.sqrt(np.maximum(0.0, 1.0 - V**2))
        R = radius + U * 0.44
        X = R * np.cos(theta) + width * (-np.sin(theta))
        Y = R * np.sin(theta) + width * np.cos(theta)
        Z = height + 0.19 * np.sin(np.pi * U) - 0.12 * (V**2) + 0.06 * np.cos(theta * 3.0) * U
        pts = np.stack([X, Y, Z], axis=-1)
        base_c = inner_col if layer < 2 else outer_col
        cols = np.broadcast_to(base_c, pts.shape).copy()
        cols[U > 0.86] = 0.65 * cols[U > 0.86] + 0.35 * rim_col
        add_grid(pts, cols)

    # 2. Central bud sphere
    bu = np.linspace(0.0, 2.0 * np.pi, 24)
    bv = np.linspace(0.0, np.pi, 16)
    BU, BV = np.meshgrid(bu, bv)
    BX = 0.20 * np.sin(BV) * np.cos(BU)
    BY = 0.20 * np.sin(BV) * np.sin(BU)
    BZ = 0.62 + 0.25 * np.cos(BV)
    bpts = np.stack([BX, BY, BZ], axis=-1)
    bcols = np.broadcast_to(np.array([0.66, 0.05, 0.20]), bpts.shape).copy()
    add_grid(bpts, bcols)

    # 3. Curved cylindrical stem
    sz = np.linspace(-1.15, 0.38, 30)
    sa = np.linspace(0.0, 2.0 * np.pi, 13)
    SZ, SA = np.meshgrid(sz, sa)
    SX = 0.08 * np.sin(SZ * 2.0) + 0.045 * np.cos(SA)
    SY = 0.08 * np.cos(SZ * 2.0) + 0.045 * np.sin(SA)
    spts = np.stack([SX, SY, SZ], axis=-1)
    scols = np.broadcast_to(np.array([0.24, 0.61, 0.34]), spts.shape).copy()
    add_grid(spts, scols)

    # 4. Two procedural leaves
    lu = np.linspace(0.0, 1.0, 18)
    lv = np.linspace(-1.0, 1.0, 11)
    LU, LV = np.meshgrid(lu, lv)
    for side in (-1.0, 1.0):
        LX = side * (0.06 + 0.68 * LU)
        LY = 0.14 * np.sin(LU * np.pi) + 0.18 * LV * np.sin(np.pi * LU)
        LZ = -0.45 + 0.35 * LU + 0.05 * (LV**2)
        lpts = np.stack([LX, LY, LZ], axis=-1)
        lcols = np.broadcast_to(np.array([0.33, 0.72, 0.42]), lpts.shape).copy()
        lcols[np.abs(LV) < 0.18] = np.array([0.63, 0.86, 0.51])
        add_grid(lpts, lcols)

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)
