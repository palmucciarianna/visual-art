"""Procedural bouquet composition, florist wrapping paper, and bow."""

import numpy as np

from src.config import AppConfig, PaletteConfig
from src.flowers import build_lily, build_rose
from src.geometry import FloatArray, GeometryBuffer, apply_directional_lighting, compute_grid_normals
from src.leaves import build_leaf, build_stem


def build_paper(buffer: GeometryBuffer, palette: PaletteConfig, scale: float = 1.0, density: float = 1.0) -> None:
    """Generate a pleated conical florist wrap with subtle folds and lighting."""
    paper = np.asarray(palette.paper, dtype=np.float64)
    paper_light = np.asarray(palette.paper_light, dtype=np.float64)

    na = max(60, int(round(100 * density)))
    nh = max(35, int(round(60 * density)))
    angles = np.linspace(0.0, 2.0 * np.pi, na)
    heights = np.linspace(0.0, 1.0, nh)

    a_grid, t_grid = np.meshgrid(angles, heights)
    pleat = 0.045 * np.sin(a_grid * 12.0) * (1.0 - 0.65 * t_grid)
    radius = scale * (0.96 - 0.68 * t_grid + pleat)

    x = radius * np.cos(a_grid)
    y = radius * np.sin(a_grid)
    z = scale * (0.16 - 1.66 * t_grid)

    points = np.stack([x, y, z], axis=-1)
    normals = compute_grid_normals(points)

    stripe = np.sin(a_grid * 12.0) * 0.08
    tone = np.clip(0.50 + stripe + 0.14 * t_grid, 0.0, 1.0)
    colors = paper[None, None, :] * (1.0 - tone[..., None]) + paper_light[None, None, :] * tone[..., None]
    shaded = apply_directional_lighting(colors, normals)
    buffer.add(points, shaded, normals, size=1.0)


def build_bow(buffer: GeometryBuffer, palette: PaletteConfig, scale: float = 1.0, density: float = 1.0) -> None:
    """Generate a decorative bow with two ribbon loops, two tails, and a central knot."""
    white = np.asarray(palette.white, dtype=np.float64)
    pink_light = np.asarray(palette.pink_light, dtype=np.float64)

    n_loop = max(100, int(round(180 * density)))
    t = np.linspace(0.0, 2.0 * np.pi, n_loop)

    # Two 3D ribbon loops
    for sign in (-1.0, 1.0):
        for w in (-0.025, 0.0, 0.025):
            x = scale * (sign * 0.28 + 0.27 * np.cos(t))
            y = scale * (0.31 + 0.11 * np.sin(t) + w)
            z = scale * (-1.05 + 0.10 * np.sin(2.0 * t) + w * 0.5)
            points = np.column_stack([x, y, z])
            buffer.add(points, np.tile(white, (len(t), 1)), size=1.05)

    # Two hanging ribbon tails
    n_tail = max(30, int(round(50 * density)))
    s = np.linspace(0.0, 1.0, n_tail)
    for sign in (-1.0, 1.0):
        tx = scale * (sign * (0.08 + 0.22 * s) + 0.02 * np.sin(s * 6.0))
        ty = scale * (0.33 + 0.04 * s)
        tz = scale * (-1.08 - 0.38 * s)
        buffer.add(np.column_stack([tx, ty, tz]), np.tile(white, (n_tail, 1)), size=1.0)

    # Central knot
    n_knot = max(30, int(round(50 * density)))
    tk = np.linspace(0.0, 2.0 * np.pi, n_knot)
    knot_pts = np.column_stack([
        scale * 0.10 * np.cos(tk),
        scale * (0.31 + 0.08 * np.sin(tk)),
        scale * (-1.05 + 0.03 * np.cos(2.0 * tk)),
    ])
    buffer.add(knot_pts, np.tile(pink_light, (n_knot, 1)), size=1.15)


def _generate_flower_layout(num_roses: int, num_lilies: int, scale: float) -> list[tuple[float, float, float, str]]:
    """Create a balanced dome arrangement for the requested number of roses and lilies."""
    total = num_roses + num_lilies
    if total == 0:
        return []

    kinds: list[str] = []
    # Interleave roses and lilies evenly for visual balance
    r_rem, l_rem = num_roses, num_lilies
    while r_rem > 0 or l_rem > 0:
        if r_rem >= l_rem and r_rem > 0:
            kinds.append("rose")
            r_rem -= 1
        elif l_rem > 0:
            kinds.append("lily")
            l_rem -= 1

    golden_angle = 2.39996323
    layout: list[tuple[float, float, float, str]] = []
    for idx, kind in enumerate(kinds):
        if idx == 0:
            r, theta, z = 0.0, 0.0, 1.35
        else:
            frac = idx / max(total - 1, 1)
            r = 0.38 + 0.52 * np.sqrt(frac)
            theta = idx * golden_angle
            z = 1.24 - 0.36 * frac
        layout.append((scale * r * np.cos(theta), scale * r * np.sin(theta), scale * z, kind))
    return layout


def build_bouquet(config: AppConfig) -> tuple[FloatArray, FloatArray, FloatArray, FloatArray]:
    """Build the full procedural 3D bouquet point cloud."""
    buffer = GeometryBuffer()
    b_cfg = config.bouquet
    pal = config.palette
    scale = b_cfg.bouquet_scale
    density = b_cfg.density_multiplier

    flowers = _generate_flower_layout(b_cfg.num_roses, b_cfg.num_lilies, scale)
    for i, (x, y, z, kind) in enumerate(flowers):
        f_scale = b_cfg.flower_scale * scale * (1.0 - 0.03 * (i % 3))
        if kind == "lily":
            build_lily(buffer, (x, y, z), pal, scale=f_scale, rotation=i * 0.72, density=density)
        else:
            build_rose(buffer, (x, y, z), pal, scale=f_scale, rotation=i * 0.72, density=density)
        build_stem(buffer, x, y, z, pal, count=int(round(90 * density)), phase=i * 0.6)

    # Ring of outer foliage leaves
    n_leaves = max(4, b_cfg.num_leaves)
    for i in range(n_leaves):
        angle = i * (2.0 * np.pi / n_leaves)
        lx = scale * 0.27 * np.cos(angle)
        ly = scale * 0.27 * np.sin(angle)
        lz = scale * (-0.34 + 0.04 * np.sin(i * 1.7))
        build_leaf(buffer, (lx, ly, lz), angle, pal, scale=0.78 * scale, density=density)

    build_paper(buffer, pal, scale=scale, density=density)
    build_bow(buffer, pal, scale=scale, density=density)

    return buffer.build()
