"""Upgraded 3D Rose geometry: 28 spiral petals, calyx sepals, thorns, leaves, and embers."""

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
    return n / np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)


def build_rose_mesh() -> tuple[Float32, Uint32]:
    """Build 28-petal spiral rose, bud, calyx sepals, curved stem, thorns, and 4 leaves: (pos3, norm3, col3, delay1)."""
    verts: list[list[float]] = []
    indices: list[int] = []

    def add_grid(pts: np.ndarray, cols: np.ndarray, delay: float) -> None:
        norms = _compute_grid_normals(pts)
        h, w, _ = pts.shape
        base = len(verts)
        for i in range(h):
            for j in range(w):
                p, n, c = pts[i, j], norms[i, j], cols[i, j]
                verts.append([float(p[0]), float(p[1]), float(p[2]), float(n[0]), float(n[1]), float(n[2]), float(c[0]), float(c[1]), float(c[2]), delay])
        for i in range(h - 1):
            for j in range(w - 1):
                a = base + i * w + j
                b = a + w
                indices.extend([a, a + 1, b, b, a + 1, b + 1])

    # 1. 36 spiral-layered ruffled & cupped rose petals
    nu, nv = 24, 17
    u = np.linspace(0.03, 1.0, nu)
    v = np.linspace(-1.0, 1.0, nv)
    U, V = np.meshgrid(u, v)
    c_deep = np.array([0.36, 0.02, 0.09])
    c_velvet = np.array([0.88, 0.10, 0.28])
    c_rim = np.array([1.00, 0.62, 0.72])
    golden = 2.39996323

    for i in range(36):
        q = i / 35.0
        theta = i * golden
        reach = 0.20 + 0.58 * np.sqrt(q)
        span = 1.36 - 0.54 * q
        ruffle = 0.024 * U * np.sin(V * 5.0 + i)
        cup_r = reach * (0.22 + 0.78 * U + 0.15 * np.sin(np.pi * U) * np.cos(V * np.pi * 0.5)) + ruffle
        ang = theta + V * span * (1.0 - 0.62 * U)
        X = cup_r * np.cos(ang)
        Y = cup_r * np.sin(ang)
        tip_curl = -0.12 * q * (U**2.6)
        Z = 0.68 - 0.24 * q + 0.26 * np.sin(np.pi * U) - 0.09 * (V**2) + tip_curl + ruffle * 0.6
        pts = np.stack([X, Y, Z], axis=-1)

        tone = np.clip(0.18 + 0.68 * U + 0.14 * q, 0.0, 1.0)
        cols = c_deep[None, None, :] * (1.0 - tone[..., None]) + c_velvet[None, None, :] * tone[..., None]
        cols[U > 0.84] = 0.55 * cols[U > 0.84] + 0.45 * c_rim
        add_grid(pts, cols, delay=0.03 + 0.36 * q)

    # 2. Central tight bud
    bu = np.linspace(0.0, 2.0 * np.pi, 22)
    bv = np.linspace(0.0, np.pi, 14)
    BU, BV = np.meshgrid(bu, bv)
    bpts = np.stack([0.16 * np.sin(BV) * np.cos(BU), 0.16 * np.sin(BV) * np.sin(BU), 0.68 + 0.22 * np.cos(BV)], axis=-1)
    add_grid(bpts, np.broadcast_to(np.array([0.52, 0.04, 0.15]), bpts.shape).copy(), delay=0.0)

    # 3. 5 Green calyx sepals under the flower
    su = np.linspace(0.0, 1.0, 12)
    sv = np.linspace(-1.0, 1.0, 9)
    SU, SV = np.meshgrid(su, sv)
    for k in range(5):
        ka = k * (2.0 * np.pi / 5.0)
        sr = 0.06 + 0.34 * SU
        sw = 0.09 * (1.0 - SU)
        sa = ka + SV * sw / np.maximum(sr, 0.05)
        spts = np.stack([sr * np.cos(sa), sr * np.sin(sa), 0.38 - 0.12 * SU + 0.04 * (SV**2)], axis=-1)
        add_grid(spts, np.broadcast_to(np.array([0.18, 0.48, 0.24]), spts.shape).copy(), delay=-1.0)

    # 4. Curved cylindrical stem
    sz = np.linspace(-1.20, 0.40, 32)
    sa = np.linspace(0.0, 2.0 * np.pi, 13)
    SZ, SA = np.meshgrid(sz, sa)
    SX = 0.075 * np.sin(SZ * 2.0) + 0.042 * np.cos(SA)
    SY = 0.075 * np.cos(SZ * 2.0) + 0.042 * np.sin(SA)
    spts = np.stack([SX, SY, SZ], axis=-1)
    add_grid(spts, np.broadcast_to(np.array([0.20, 0.54, 0.29]), spts.shape).copy(), delay=-1.0)

    # 5. 4 detailed leaves
    lu = np.linspace(0.0, 1.0, 18)
    lv = np.linspace(-1.0, 1.0, 11)
    LU, LV = np.meshgrid(lu, lv)
    for idx, (side, z_off, rot_y) in enumerate(((-1.0, -0.30, 0.0), (1.0, -0.45, 0.3), (-0.8, -0.70, -0.4), (0.9, -0.82, 0.5))):
        LX = side * (0.06 + 0.65 * LU) * np.cos(rot_y)
        LY = 0.15 * np.sin(LU * np.pi) + 0.19 * LV * np.sin(np.pi * LU) + side * 0.25 * LU * np.sin(rot_y)
        LZ = z_off + 0.32 * LU - 0.10 * (LU**2) + 0.05 * (LV**2)
        lpts = np.stack([LX, LY, LZ], axis=-1)
        lcols = np.broadcast_to(np.array([0.24, 0.62, 0.34]), lpts.shape).copy()
        lcols[np.abs(LV) < 0.18] = np.array([0.52, 0.80, 0.44])
        add_grid(lpts, lcols, delay=-1.0)

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_embers(count: int = 90, seed: int = 9) -> Float32:
    rng = np.random.default_rng(seed)
    pos = np.column_stack([
        rng.uniform(-1.1, 1.1, count),
        rng.uniform(-1.1, 1.1, count),
        rng.uniform(-0.8, 1.2, count),
    ])
    ph = rng.uniform(0.0, 2.0 * np.pi, (count, 1))
    return np.hstack([pos, ph]).astype(np.float32)
