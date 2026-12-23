"""Procedural trunk, primary/secondary branches, and instanced foliage."""

import numpy as np

from src.config import PaletteConfig, TreeConfig
from src.geometry import Float32Array, tree_radius_at


def build_trunk_mesh(cfg: TreeConfig, pal: PaletteConfig) -> tuple[Float32Array, np.ndarray]:
    """Build tapered 3D trunk mesh vertices (pos3, norm3, col3, birth1) and indices."""
    rings = 24
    segs = 14
    z_vals = np.linspace(0.0, cfg.height * 0.88, rings)
    angles = np.linspace(0.0, 2.0 * np.pi, segs + 1)

    dark = np.asarray(pal.trunk_dark, dtype=np.float64)
    light = np.asarray(pal.trunk_light, dtype=np.float64)

    verts = []
    for z in z_vals:
        q = z / cfg.height
        r = 0.13 * (1.0 - 0.78 * q)
        col = dark * (1.0 - 0.4 * q) + light * (0.4 * q)
        for a in angles:
            ca, sa = np.cos(a), np.sin(a)
            verts.append([r * ca, r * sa, z, ca, sa, 0.08, col[0], col[1], col[2], q * 0.45])

    indices = []
    stride = segs + 1
    for i in range(rings - 1):
        for j in range(segs):
            a = i * stride + j
            b = a + stride
            indices.extend([a, a + 1, b, b, a + 1, b + 1])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_foliage_instances(
    cfg: TreeConfig,
    pal: PaletteConfig,
    rng: np.random.Generator,
) -> Float32Array:
    """Generate instanced needle clusters along layered primary & secondary branches.

    Returns (N, 12) float32: pos3, dir3, scale3, color3, birth1 -> packed as (N, 13).
    """
    levels = max(8, int(round(cfg.branch_levels * cfg.detail)))
    branches = max(6, int(round(cfg.branches_per_level * cfg.detail)))
    needles = max(4, int(round(cfg.needles_per_twig * cfg.detail)))

    pine_dark = np.asarray(pal.pine_dark, dtype=np.float64)
    pine_mid = np.asarray(pal.pine_mid, dtype=np.float64)
    pine_light = np.asarray(pal.pine_light, dtype=np.float64)

    instances: list[list[float]] = []
    golden_angle = 2.39996323

    for level in range(levels):
        z0 = 0.36 + (cfg.height - 0.56) * level / max(1, levels - 1)
        base_r = float(tree_radius_at(z0, cfg.height, cfg.base_radius))
        phase = level * golden_angle

        for b_idx in range(branches):
            angle = phase + 2.0 * np.pi * b_idx / branches + rng.uniform(-0.08, 0.08)
            dir_xy = np.array([np.cos(angle), np.sin(angle), 0.0])
            length = base_r * rng.uniform(0.72, 1.04)
            z_slope = -0.14 * length

            twig_samples = 11
            for s in range(twig_samples):
                u = (s + 1) / twig_samples
                twig_center = np.array([
                    dir_xy[0] * length * u,
                    dir_xy[1] * length * u,
                    z0 + z_slope * u,
                ])

                for _ in range(needles):
                    side = rng.uniform(0.0, 2.0 * np.pi)
                    spread = 0.04 + 0.11 * (1.0 - u)
                    offset = np.array([
                        np.cos(side) * spread,
                        np.sin(side) * spread,
                        rng.uniform(-0.04, 0.08),
                    ])
                    pos = twig_center + offset

                    # Needle orientation: outward along branch + slight upward fan
                    ndir = dir_xy + np.array([
                        np.cos(side) * 0.45,
                        np.sin(side) * 0.45,
                        rng.uniform(0.10, 0.55),
                    ])
                    ndir = ndir / np.maximum(np.linalg.norm(ndir), 1e-6)

                    nlen = rng.uniform(0.12, 0.24) * (0.7 + 0.4 * (1.0 - z0 / cfg.height))
                    nwid = rng.uniform(0.06, 0.11)

                    shade = rng.uniform(0.0, 1.0)
                    col = pine_dark if shade < 0.24 else (pine_mid if shade < 0.76 else pine_light)
                    col = np.clip(col + rng.normal(0.0, 0.015, 3), 0.0, 1.0)

                    birth = float(np.clip(0.08 + 0.52 * (pos[2] / cfg.height) + 0.06 * u, 0.0, 0.75))
                    instances.append([
                        float(pos[0]), float(pos[1]), float(pos[2]),
                        float(ndir[0]), float(ndir[1]), float(ndir[2]),
                        float(nwid), float(nlen), float(nwid),
                        float(col[0]), float(col[1]), float(col[2]),
                        birth,
                    ])

    return np.asarray(instances, dtype=np.float32)
