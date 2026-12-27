"""3D procedural Ice Lotus, frozen lake cracks, Aurora Borealis, mountains, cabin, and snow."""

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


def build_layered_ice_lotus() -> tuple[Float32, Uint32]:
    """Build 3-whorl translucent crystal lotus: (pos3, norm3, col3, uv2, delay1)."""
    verts: list[list[float]] = []
    indices: list[int] = []

    whorls = [
        # (count, reach, width, lift, droop, delay, base_col, tip_col)
        (9, 1.48, 0.34, 0.38, 0.14, 0.00, np.array([0.52, 0.84, 0.98]), np.array([0.86, 0.97, 1.00])),
        (9, 1.15, 0.29, 0.62, 0.08, 0.14, np.array([0.62, 0.89, 1.00]), np.array([0.92, 0.98, 1.00])),
        (7, 0.82, 0.24, 0.80, 0.02, 0.28, np.array([0.78, 0.93, 1.00]), np.array([1.00, 0.94, 0.86])),
    ]

    nu, nv = 22, 11
    u_vals = np.linspace(0.03, 1.0, nu)
    v_vals = np.linspace(-1.0, 1.0, nv)

    for w_idx, (count, reach, width, lift, droop, delay, c_base, c_tip) in enumerate(whorls):
        for k in range(count):
            ang = k * (2.0 * np.pi / count) + w_idx * 0.34
            ca, sa = np.cos(ang), np.sin(ang)
            nx, ny = -sa, ca

            grid = np.zeros((nu, nv, 3), dtype=np.float64)
            for iu, u in enumerate(u_vals):
                r = 0.06 + reach * u
                w = width * (np.sin(np.pi * (u**0.72)))
                z_arch = lift * np.sin(np.pi * 0.62 * u) - droop * (u**2.2)
                for iv, v in enumerate(v_vals):
                    cup = 0.10 * (v**2) * (1.0 - 0.4 * u)
                    grid[iu, iv] = [
                        r * ca + (w * v) * nx,
                        r * sa + (w * v) * ny,
                        0.06 + z_arch + cup,
                    ]

            du = np.gradient(grid, axis=0)
            dv = np.gradient(grid, axis=1)
            nrms = np.cross(du, dv)
            nrms /= np.maximum(np.linalg.norm(nrms, axis=-1, keepdims=True), 1e-6)

            base = len(verts)
            for iu, u in enumerate(u_vals):
                col = c_base * (1.0 - u) + c_tip * u
                for iv, v in enumerate(v_vals):
                    p = grid[iu, iv]
                    n = nrms[iu, iv]
                    verts.append([
                        float(p[0]), float(p[1]), float(p[2]),
                        float(n[0]), float(n[1]), float(n[2]),
                        float(col[0]), float(col[1]), float(col[2]),
                        float(u), float(v), float(delay),
                    ])

            for iu in range(nu - 1):
                for iv in range(nv - 1):
                    a = base + iu * nv + iv
                    b = a + nv
                    indices.extend([a, a + 1, b, b, a + 1, b + 1])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_aurora_ribbons() -> tuple[Float32, Uint32]:
    """Build 2 flowing Aurora Borealis curtain ribbons in the background sky."""
    verts: list[list[float]] = []
    indices: list[int] = []
    nx, ny = 60, 8
    ribbons = [
        (11.0, 2.2, 4.8, np.array([0.16, 0.88, 0.72]), np.array([0.22, 0.65, 0.96])),
        (13.5, 3.0, 5.8, np.array([0.24, 0.92, 0.62]), np.array([0.45, 0.55, 0.98])),
    ]
    for r_idx, (dist_y, z0, z1, c0, c1) in enumerate(ribbons):
        base = len(verts)
        for ix in range(nx):
            u = ix / (nx - 1)
            x = -12.0 + 24.0 * u
            y = dist_y + 1.8 * np.sin(u * 5.0 + r_idx)
            for iy in range(ny):
                v = iy / (ny - 1)
                z = z0 + (z1 - z0) * v
                col = c0 * (1.0 - v) + c1 * v
                verts.append([float(x), float(y), float(z), float(col[0]), float(col[1]), float(col[2]), float(u), float(v)])
        for ix in range(nx - 1):
            for iy in range(ny - 1):
                a = base + ix * ny + iy
                b = a + ny
                indices.extend([a, a + 1, b, b, a + 1, b + 1])
    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_mountains_and_cabin() -> tuple[Float32, Uint32]:
    """Build distant snow-capped mountains + warm-lit lakeside cabin: (pos3, col3)."""
    verts: list[list[float]] = []
    indices: list[int] = []

    peaks = [
        (-9.5, 10.5, 0.0, 3.8, 4.2),
        (-4.5, 11.2, 0.0, 5.0, 4.8),
        (0.8,  12.0, 0.0, 4.2, 4.0),
        (5.5,  11.0, 0.0, 5.2, 4.5),
        (10.0, 10.6, 0.0, 3.6, 4.0),
    ]
    dark = [0.07, 0.14, 0.22]
    snow = [0.46, 0.65, 0.78]
    for px, py, pz, h, w in peaks:
        b = len(verts)
        verts.extend([
            [px, py, pz + h, *snow],
            [px - w, py - 0.5, pz, *dark],
            [px + w, py - 0.5, pz, *dark],
            [px, py + w * 0.6, pz, *dark],
        ])
        indices.extend([b + 0, b + 1, b + 2, b + 0, b + 2, b + 3, b + 0, b + 3, b + 1])

    # Tiny warm-lit cabin on the far shore
    cx, cy, cz = 0.0, 7.6, 0.0
    cb = len(verts)
    cab_dark = [0.10, 0.12, 0.16]
    warm_win = [1.00, 0.80, 0.42]
    verts.extend([
        [cx - 0.32, cy, cz, *cab_dark], [cx + 0.32, cy, cz, *cab_dark],
        [cx + 0.32, cy, cz + 0.32, *cab_dark], [cx - 0.32, cy, cz + 0.32, *cab_dark],
        [cx, cy, cz + 0.55, *cab_dark],
        # Glowing window
        [cx - 0.10, cy - 0.02, cz + 0.08, *warm_win], [cx + 0.10, cy - 0.02, cz + 0.08, *warm_win],
        [cx + 0.10, cy - 0.02, cz + 0.24, *warm_win], [cx - 0.10, cy - 0.02, cz + 0.24, *warm_win],
    ])
    indices.extend([cb+0,cb+1,cb+2, cb+0,cb+2,cb+3, cb+3,cb+2,cb+4, cb+5,cb+6,cb+7, cb+5,cb+7,cb+8])
    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_ice_cracks_and_snow(rng: np.random.Generator) -> tuple[Float32, Float32]:
    """Build glowing frozen-lake cracks (pos3, col3) and snowflakes (pos3, col3)."""
    cracks = []
    col = [0.46, 0.78, 0.94]
    for _ in range(55):
        cx, cy = rng.uniform(-5.5, 5.5, 2)
        length = rng.uniform(0.45, 2.2)
        a = rng.uniform(0.0, 2.0 * np.pi)
        t = np.linspace(0.0, 1.0, 10)
        wob = np.cumsum(rng.normal(0.0, 0.04, len(t)))
        px = cx + length * t * np.cos(a) + wob
        py = cy + length * t * np.sin(a)
        for i in range(len(t) - 1):
            cracks.append([px[i], py[i], 0.002, *col])
            cracks.append([px[i + 1], py[i + 1], 0.002, *col])

    snow = []
    for _ in range(280):
        snow.append([float(rng.uniform(-7.0, 7.0)), float(rng.uniform(-4.0, 9.0)), float(rng.uniform(0.1, 4.5)), 0.85, 0.96, 1.0])
    return np.asarray(cracks, dtype=np.float32), np.asarray(snow, dtype=np.float32)
