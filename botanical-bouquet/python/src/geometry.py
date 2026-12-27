"""3D procedural stippled botanical bouquet: soil, swaying stems, folded leaves, and 25-petal roses."""

import numpy as np
from numpy.typing import NDArray

Float32 = NDArray[np.float32]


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


def build_botanical_bouquet(stem_count: int = 15, seed: int = 42) -> Float32:
    """Build (N, 10) float32: pos3, col3, size1, birth1, kind1, phase1."""
    rng = np.random.default_rng(seed)
    pts: list[list[float]] = []

    # 1. Textured 3D soil bed
    for _ in range(4200):
        r = 1.85 * np.sqrt(rng.uniform(0.0, 1.0))
        a = rng.uniform(0.0, 2.0 * np.pi)
        x, y = r * np.cos(a), r * np.sin(a)
        z = 0.04 * np.sin(x * 3.0) * np.cos(y * 3.0) + rng.normal(0.0, 0.018)
        shade = rng.uniform(0.18, 0.44)
        pts.append([x, y, z, shade * 0.72, shade * 0.48, shade * 0.36, rng.uniform(2.5, 4.8), 0.0, 0.0, 0.0])

    rose_palettes = [
        (np.array([0.52, 0.05, 0.16]), np.array([0.92, 0.24, 0.40])),  # crimson
        (np.array([0.62, 0.22, 0.36]), np.array([1.00, 0.68, 0.79])),  # blush pink
        (np.array([0.74, 0.62, 0.64]), np.array([0.99, 0.94, 0.93])),  # ivory white
    ]

    golden = 2.39996323
    for idx in range(stem_count):
        frac = idx / max(stem_count - 1, 1)
        ang = idx * golden
        r_base = 0.14 + 0.42 * np.sqrt(frac)
        bx, by = r_base * np.cos(ang) * 0.45, r_base * np.sin(ang) * 0.45
        reach = 1.65 + 1.05 * (1.0 - frac * 0.55)
        lean_x = np.cos(ang) * (0.28 + 0.55 * frac)
        lean_y = np.sin(ang) * (0.28 + 0.55 * frac)
        phase = float(rng.uniform(0.0, 2.0 * np.pi))

        # 2. Curved ribbed 3D stem
        n_stem = 65
        stem_pts = []
        for i in range(n_stem):
            u = i / (n_stem - 1)
            cx = bx + lean_x * (u**1.35) + 0.06 * np.sin(u * 4.0 + phase)
            cy = by + lean_y * (u**1.35) + 0.06 * np.cos(u * 3.5 + phase)
            cz = reach * u
            stem_pts.append((cx, cy, cz))
            for k in range(4):
                ka = k * (np.pi * 0.5)
                ox, oy = 0.022 * np.cos(ka), 0.022 * np.sin(ka)
                g_tone = 0.35 + 0.45 * u
                pts.append([cx + ox, cy + oy, cz, 0.16 * g_tone, 0.65 * g_tone, 0.30 * g_tone, 3.6, 0.05 + 0.38 * u, 1.0, phase])

        # 3. Long arching 3D folded leaves
        for l_idx in range(3):
            u_att = 0.28 + l_idx * 0.18
            ax, ay, az = stem_pts[int(u_att * (n_stem - 1))]
            l_ang = ang + (l_idx - 1) * 1.45
            l_len = rng.uniform(0.55, 0.92)
            for iu in range(18):
                lu = iu / 17.0
                w = 0.12 * np.sin(np.pi * (lu**0.75))
                for iv in (-1.0, -0.5, 0.0, 0.5, 1.0):
                    lx = ax + l_len * lu * np.cos(l_ang) - w * iv * np.sin(l_ang)
                    ly = ay + l_len * lu * np.sin(l_ang) + w * iv * np.cos(l_ang)
                    lz = az + 0.26 * np.sin(np.pi * lu) - 0.18 * (lu**2) + 0.04 * (iv**2)
                    midrib = 1.0 if abs(iv) < 0.1 else 0.72
                    pts.append([lx, ly, lz, 0.18 * midrib, 0.62 * midrib, 0.28 * midrib, 3.4, 0.25 + 0.25 * lu, 1.0, phase])

        # 4. 25-petal spiral-layered 3D rose at stem tip
        tx, ty, tz = stem_pts[-1]
        c_dark, c_light = rose_palettes[idx % len(rose_palettes)]
        n_petals = 25
        rose_size = 0.28 + 0.12 * (1.0 - frac * 0.4)
        for p_idx in range(n_petals):
            q = p_idx / (n_petals - 1)
            p_ang = ang + p_idx * golden
            p_reach = rose_size * (0.28 + 0.72 * np.sqrt(q))
            p_span = 1.35 - 0.50 * q
            for iu in range(9):
                u = 0.08 + 0.92 * (iu / 8.0)
                for iv in range(7):
                    v = -1.0 + 2.0 * (iv / 6.0)
                    r = p_reach * (0.25 + 0.75 * u)
                    th = p_ang + v * p_span * (1.0 - 0.6 * u)
                    px = tx + r * np.cos(th)
                    py = ty + r * np.sin(th)
                    pz = tz + rose_size * (0.45 - 0.22 * q + 0.24 * np.sin(np.pi * u) - 0.08 * (v**2))
                    col = c_dark * (1.0 - u) + c_light * u
                    pts.append([px, py, pz, float(col[0]), float(col[1]), float(col[2]), 4.2, 0.42 + 0.35 * q, 2.0, phase])

    return np.asarray(pts, dtype=np.float32)
