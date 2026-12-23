"""3D procedural crystalline Ice Flower, frozen-lake cracks, core, and stars."""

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


def build_crystal_petals(petal_count: int = 9) -> tuple[Float32, Uint32]:
    """Build 3D faceted diamond crystal petals: (pos3, norm3, col3, radial_u1)."""
    verts = []
    indices = []
    nu = 26
    u_vals = np.linspace(0.08, 1.50, nu)
    base_col = np.array([0.72, 0.93, 1.00])
    tip_col = np.array([0.92, 0.98, 1.00])

    for k in range(petal_count):
        angle = k * (2.0 * np.pi / petal_count)
        ca, sa = np.cos(angle), np.sin(angle)
        nx, ny = -sa, ca
        start_idx = len(verts)

        for iu, r in enumerate(u_vals):
            t = iu / (nu - 1)
            w = 0.28 * (np.sin(np.pi * t) ** 0.72)
            ridge_z = 0.14 * np.sin(np.pi * t) + 0.05 * (k % 2)
            col = base_col * (1.0 - t) + tip_col * t

            # Left edge, top ridge, right edge, bottom keel
            pts = [
                (r * ca - w * nx, r * sa - w * ny, ridge_z * 0.45, -nx * 0.7, -ny * 0.7, 0.6),
                (r * ca,          r * sa,          ridge_z + 0.06,  0.0,       0.0,      1.0),
                (r * ca + w * nx, r * sa + w * ny, ridge_z * 0.45,  nx * 0.7,  ny * 0.7, 0.6),
                (r * ca,          r * sa,          ridge_z * 0.15,  0.0,       0.0,     -1.0),
            ]
            for px, py, pz, pnx, pny, pnz in pts:
                verts.append([px, py, pz, pnx, pny, pnz, col[0], col[1], col[2], t])

        for iu in range(nu - 1):
            a = start_idx + iu * 4
            b = a + 4
            # Upper facets (left-ridge, ridge-right) and lower facets
            indices.extend([a + 0, a + 1, b + 0, b + 0, a + 1, b + 1])
            indices.extend([a + 1, a + 2, b + 1, b + 1, a + 2, b + 2])
            indices.extend([a + 2, a + 3, b + 2, b + 2, a + 3, b + 3])
            indices.extend([a + 3, a + 0, b + 3, b + 3, a + 0, b + 0])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_ice_cracks(crack_count: int, rng: np.random.Generator) -> Float32:
    """Build line-segment vertices (pos3, col3) for frozen-lake polygonal cracks."""
    verts = []
    col = [0.32, 0.48, 0.57]
    for _ in range(crack_count):
        cx, cy = rng.uniform(-2.6, 2.6, 2)
        length = rng.uniform(0.30, 1.35)
        a = rng.uniform(0.0, 2.0 * np.pi)
        t = np.linspace(0.0, 1.0, 9)
        wobble = np.cumsum(rng.normal(0.0, 0.025, len(t)))
        px = cx + length * t * np.cos(a) + wobble
        py = cy + length * t * np.sin(a)
        for i in range(len(t) - 1):
            verts.append([px[i], py[i], -0.02, col[0], col[1], col[2]])
            verts.append([px[i + 1], py[i + 1], -0.02, col[0], col[1], col[2]])
    return np.asarray(verts, dtype=np.float32)


def build_ice_core_and_stars(star_count: int, rng: np.random.Generator) -> tuple[Float32, Uint32, Float32]:
    """Build central glowing crystal sphere and distant snow stars."""
    verts, indices = [], []
    stacks, slices = 14, 20
    r = 0.16
    for i in range(stacks + 1):
        phi = np.pi * i / stacks
        for j in range(slices + 1):
            th = 2.0 * np.pi * j / slices
            nx = np.sin(phi) * np.cos(th)
            ny = np.sin(phi) * np.sin(th)
            nz = np.cos(phi)
            verts.append([r * nx, r * ny, 0.08 + r * nz, nx, ny, nz, 1.0, 0.91, 0.78, 0.0])
    stride = slices + 1
    for i in range(stacks):
        for j in range(slices):
            a = i * stride + j
            b = a + stride
            indices.extend([a, b, a + 1, b, b + 1, a + 1])

    stars = []
    for _ in range(star_count):
        sx, sy = rng.uniform(-3.2, 3.2, 2)
        sz = rng.uniform(0.05, 2.2)
        stars.append([sx, sy, sz, 0.85, 0.96, 1.0])

    return (
        np.asarray(verts, dtype=np.float32),
        np.asarray(indices, dtype=np.uint32),
        np.asarray(stars, dtype=np.float32),
    )
