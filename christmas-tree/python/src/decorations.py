"""Ornaments, parametric helix garland, fairy lights, 5-pointed star, and snow/stars."""

import numpy as np

from src.config import PaletteConfig, TreeConfig
from src.geometry import Float32Array, tree_radius_at


def garland_point(p: np.ndarray, cfg: TreeConfig) -> np.ndarray:
    """Parametric helix following the tapered tree silhouette (inspired by tree.js)."""
    z = 0.20 + (cfg.height - 0.22) * p
    radius = tree_radius_at(z, cfg.height, cfg.base_radius) + 0.11
    angle = 2.0 * np.pi * cfg.garland_turns * p
    return np.column_stack([radius * np.cos(angle), radius * np.sin(angle), z])


def build_ornaments(cfg: TreeConfig, pal: PaletteConfig, rng: np.random.Generator) -> Float32Array:
    """Generate instanced spherical ornaments: (N, 8) -> pos3, radius1, color3, birth1."""
    palette = [
        np.asarray(pal.red, dtype=np.float64),
        np.asarray(pal.gold, dtype=np.float64),
        np.asarray(pal.silver, dtype=np.float64),
        np.asarray(pal.white, dtype=np.float64),
    ]
    rows = []
    for i in range(cfg.ornament_count):
        z = float(rng.uniform(0.65, cfg.height * 0.93))
        angle = float(rng.uniform(0.0, 2.0 * np.pi))
        r = float(tree_radius_at(z, cfg.height, cfg.base_radius)) + 0.06
        rad = float(rng.uniform(0.075, 0.115))
        col = palette[i % len(palette)]
        birth = float(0.40 + 0.36 * (z / cfg.height))
        rows.append([r * np.cos(angle), r * np.sin(angle), z, rad, float(col[0]), float(col[1]), float(col[2]), birth])
    return np.asarray(rows, dtype=np.float32)


def build_garland_instances(cfg: TreeConfig, pal: PaletteConfig) -> Float32Array:
    """Generate dense glowing beads along the parametric garland helix."""
    p = np.linspace(0.0, 1.0, cfg.garland_samples)
    pts = garland_point(p, cfg)
    col = np.asarray(pal.gold, dtype=np.float64)
    birth = 0.34 + 0.42 * p
    rows = np.column_stack([
        pts,
        np.full(len(p), 0.032),
        np.tile(col, (len(p), 1)),
        birth,
    ])
    return rows.astype(np.float32)


def build_fairy_lights(cfg: TreeConfig, pal: PaletteConfig) -> Float32Array:
    """Generate warm glowing fairy lights along the spiral."""
    p = np.linspace(0.02, 0.99, cfg.fairy_light_count)
    pts = garland_point(p, cfg) * np.array([1.02, 1.02, 1.0])
    col = np.asarray(pal.warm_light, dtype=np.float64)
    birth = 0.48 + 0.38 * p
    rows = np.column_stack([
        pts,
        np.full(len(p), 0.048),
        np.tile(col, (len(p), 1)),
        birth,
    ])
    return rows.astype(np.float32)


def build_star_mesh(cfg: TreeConfig, pal: PaletteConfig) -> tuple[Float32Array, np.ndarray]:
    """Generate a 3D faceted five-pointed golden star at the tree apex."""
    cz = cfg.height + 0.28
    outer_r = 0.30
    inner_r = 0.125
    depth = 0.08
    gold = pal.gold

    verts = []
    indices = []
    # Front and back apex vertices
    verts.append([0.0, -depth, cz, 0.0, -1.0, 0.0, gold[0], gold[1], gold[2], 0.82])
    verts.append([0.0,  depth, cz, 0.0,  1.0, 0.0, gold[0], gold[1], gold[2], 0.82])

    ring_start = 2
    for i in range(10):
        angle = np.pi * 0.5 + i * np.pi / 5.0
        r = outer_r if (i % 2 == 0) else inner_r
        x = r * np.cos(angle)
        z = cz + r * np.sin(angle)
        verts.append([x, 0.0, z, np.cos(angle), 0.0, np.sin(angle), gold[0], gold[1], gold[2], 0.82])

    for i in range(10):
        nxt = (i + 1) % 10
        indices.extend([0, ring_start + i, ring_start + nxt])
        indices.extend([1, ring_start + nxt, ring_start + i])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_snow_ground(pal: PaletteConfig) -> tuple[Float32Array, np.ndarray]:
    """Build a circular snowy ground plane at z = 0."""
    segs = 48
    radius = 4.2
    c = pal.snow_ground
    verts = [[0.0, 0.0, 0.0, 0.0, 0.0, 1.0, c[0], c[1], c[2], 0.0]]
    for i in range(segs + 1):
        a = 2.0 * np.pi * i / segs
        verts.append([radius * np.cos(a), radius * np.sin(a), 0.0, 0.0, 0.0, 1.0, c[0] * 0.78, c[1] * 0.84, c[2] * 0.86, 0.0])

    indices = []
    for i in range(1, segs + 1):
        indices.extend([0, i, i + 1])

    return np.asarray(verts, dtype=np.float32), np.asarray(indices, dtype=np.uint32)


def build_sky_and_snow_particles(cfg: TreeConfig, rng: np.random.Generator) -> tuple[Float32Array, Float32Array]:
    """Build distant stars and falling snow particle instances: (N, 7) -> pos3, size1, color3."""
    stars_pos = np.column_stack([
        rng.uniform(-7.0, 7.0, cfg.star_count),
        rng.uniform(-7.0, 7.0, cfg.star_count),
        rng.uniform(0.8, cfg.height + 4.5, cfg.star_count),
    ])
    stars_sz = rng.uniform(0.018, 0.042, (cfg.star_count, 1))
    stars_col = np.tile(np.array([0.85, 0.94, 0.95]), (cfg.star_count, 1))
    stars = np.column_stack([stars_pos, stars_sz, stars_col]).astype(np.float32)

    snow_pos = np.column_stack([
        rng.uniform(-3.6, 3.6, cfg.tree.snow_particle_count if hasattr(cfg, "tree") else cfg.snow_particle_count),
        rng.uniform(-3.6, 3.6, cfg.snow_particle_count),
        rng.uniform(0.1, cfg.height + 2.0, cfg.snow_particle_count),
    ])
    snow_sz = rng.uniform(0.018, 0.036, (cfg.snow_particle_count, 1))
    snow_col = np.tile(np.array([0.95, 0.98, 1.0]), (cfg.snow_particle_count, 1))
    snow = np.column_stack([snow_pos, snow_sz, snow_col]).astype(np.float32)
    return stars, snow
