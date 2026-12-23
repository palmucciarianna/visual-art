"""Procedural flower generators (lilies and roses)."""

import numpy as np

from src.config import PaletteConfig
from src.geometry import GeometryBuffer, apply_directional_lighting, compute_grid_normals


def build_lily(
    buffer: GeometryBuffer,
    center: tuple[float, float, float],
    palette: PaletteConfig,
    scale: float = 1.0,
    rotation: float = 0.0,
    density: float = 1.0,
) -> None:
    """Generate a 3D procedural lily with 6 curved petals, white edges, and stamens."""
    cx, cy, cz = center
    pink_dark = np.asarray(palette.pink_dark, dtype=np.float64)
    pink_light = np.asarray(palette.pink_light, dtype=np.float64)
    white = np.asarray(palette.white, dtype=np.float64)
    yellow = np.asarray(palette.yellow, dtype=np.float64)
    green_light = np.asarray(palette.green_light, dtype=np.float64)

    nu = max(14, int(round(26 * density)))
    nv = max(9, int(round(15 * density)))
    u = np.linspace(0.04, 1.0, nu)
    v = np.linspace(-1.0, 1.0, nv)
    u_grid, v_grid = np.meshgrid(u, v)

    for k in range(6):
        # Alternate inner and outer whorl slightly for realistic lily layering
        whorl_offset = 0.06 if (k % 2 == 0) else -0.04
        angle = rotation + k * (2.0 * np.pi / 6.0)

        reach = scale * (0.22 + 0.80 * u_grid)
        spread = (0.35 * (1.0 - u_grid) + 0.06) * (1.0 - 0.25 * u_grid**2)
        theta = angle + v_grid * spread

        x = cx + reach * np.cos(theta)
        y = cy + reach * np.sin(theta)
        # Trumpet arch + outward recurve at tips + subtle midrib fold
        z = (
            cz
            + scale * (0.26 + whorl_offset) * np.sin(np.pi * u_grid)
            - scale * 0.16 * (u_grid**1.6)
            + scale * 0.075 * (v_grid**2)
        )

        points = np.stack([x, y, z], axis=-1)
        normals = compute_grid_normals(points)

        tone = np.clip(0.50 + 0.38 * np.sin(np.pi * u_grid) + 0.10 * np.cos(v_grid * 4.0), 0.0, 1.0)
        colors = pink_dark[None, None, :] * (1.0 - tone[..., None]) + pink_light[None, None, :] * tone[..., None]

        # White outer margins and subtle throat highlight
        edge_mask = np.abs(v_grid) > 0.80
        colors[edge_mask] = white
        shaded = apply_directional_lighting(colors, normals)
        buffer.add(points, shaded, normals, size=1.0)

    # Central pistil + 5 arched stamens with pollen anthers
    stamen_steps = max(6, int(round(10 * density)))
    t_s = np.linspace(0.0, 1.0, stamen_steps)
    for i in range(5):
        a = rotation + i * (2.0 * np.pi / 5.0) + 0.25
        sx = cx + 0.18 * scale * t_s * np.cos(a)
        sy = cy + 0.18 * scale * t_s * np.sin(a)
        sz = cz + scale * (0.04 + 0.16 * np.sin(np.pi * 0.55 * t_s))
        filament_pts = np.column_stack([sx, sy, sz])
        filament_cols = np.tile(green_light, (stamen_steps, 1))
        buffer.add(filament_pts[:-1], filament_cols[:-1], size=0.85)
        buffer.add(filament_pts[-1:], yellow[None, :], size=1.35)


def build_rose(
    buffer: GeometryBuffer,
    center: tuple[float, float, float],
    palette: PaletteConfig,
    scale: float = 1.0,
    rotation: float = 0.0,
    density: float = 1.0,
) -> None:
    """Generate a multi-layered procedural rose with overlapping cupped petals."""
    cx, cy, cz = center
    pink_dark = np.asarray(palette.pink_dark, dtype=np.float64)
    pink = np.asarray(palette.pink, dtype=np.float64)
    pink_light = np.asarray(palette.pink_light, dtype=np.float64)
    white = np.asarray(palette.white, dtype=np.float64)

    golden_angle = 2.39996323
    nu = max(10, int(round(16 * density)))
    nv = max(8, int(round(12 * density)))
    u = np.linspace(0.05, 1.0, nu)
    v = np.linspace(-1.0, 1.0, nv)
    u_grid, v_grid = np.meshgrid(u, v)

    layers = 5
    for layer in range(layers):
        petals = 7 + layer * 2
        q = layer / (layers - 1)
        reach = scale * (0.20 + 0.27 * q)
        span = 1.38 - 0.52 * q

        for k in range(petals):
            angle = rotation + layer * golden_angle + 2.0 * np.pi * k / petals
            cup = 0.24 + 0.76 * u_grid + 0.14 * np.sin(np.pi * u_grid) * np.cos(v_grid * np.pi * 0.5)
            r = reach * cup
            theta = angle + v_grid * span * (1.0 - u_grid * 0.62)

            x = cx + r * np.cos(theta)
            y = cy + r * np.sin(theta)
            # Inner petals sit higher and tighter; outer petals curl slightly outward at the rim
            tip_curl = -0.055 * q * (u_grid**2.5)
            z = (
                cz
                + scale * (0.31 - 0.13 * q)
                + scale * 0.14 * np.sin(np.pi * u_grid)
                - scale * 0.06 * (v_grid**2)
                + scale * tip_curl
            )

            points = np.stack([x, y, z], axis=-1)
            normals = compute_grid_normals(points)

            tone = np.clip(0.22 + 0.58 * u_grid + 0.14 * np.cos(v_grid * 2.0) + 0.10 * q, 0.0, 1.0)
            mid_color = pink_dark * (1.0 - q * 0.35) + pink * (q * 0.35)
            colors = mid_color[None, None, :] * (1.0 - tone[..., None]) + pink_light[None, None, :] * tone[..., None]

            rim_mask = (u_grid > 0.88) & (q > 0.45)
            colors[rim_mask] = 0.72 * colors[rim_mask] + 0.28 * white
            shaded = apply_directional_lighting(colors, normals)
            buffer.add(points, shaded, normals, size=1.0)
