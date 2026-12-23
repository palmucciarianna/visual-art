"""Procedural leaves and stems for the bouquet."""

import numpy as np

from src.config import PaletteConfig
from src.geometry import GeometryBuffer, apply_directional_lighting, compute_grid_normals


def build_leaf(
    buffer: GeometryBuffer,
    center: tuple[float, float, float],
    angle: float,
    palette: PaletteConfig,
    scale: float = 1.0,
    tilt: float = 0.14,
    density: float = 1.0,
) -> None:
    """Generate a curved parametric leaf with central midrib and shaded blade."""
    cx, cy, cz = center
    green = np.asarray(palette.green, dtype=np.float64)
    green_light = np.asarray(palette.green_light, dtype=np.float64)

    nu = max(12, int(round(22 * density)))
    nv = max(8, int(round(13 * density)))
    u = np.linspace(0.0, 1.0, nu)
    v = np.linspace(-1.0, 1.0, nv)
    u_grid, v_grid = np.meshgrid(u, v)

    length = scale * u_grid
    # Tapered botanical blade profile
    width = scale * 0.24 * np.sin(np.pi * (u_grid**0.85))

    x = cx + length * np.cos(angle) - width * v_grid * np.sin(angle)
    y = cy + length * np.sin(angle) + width * v_grid * np.cos(angle)
    z = cz + tilt * scale * np.sin(np.pi * u_grid) - 0.08 * scale * (u_grid**2) + 0.055 * scale * (v_grid**2)

    points = np.stack([x, y, z], axis=-1)
    normals = compute_grid_normals(points)

    midrib = np.exp(-18.0 * (v_grid**2))
    tone = np.clip(0.42 + 0.40 * np.sin(np.pi * u_grid) + 0.18 * midrib, 0.0, 1.0)
    colors = green[None, None, :] * (1.0 - tone[..., None]) + green_light[None, None, :] * tone[..., None]
    shaded = apply_directional_lighting(colors, normals)
    buffer.add(points, shaded, normals, size=0.95)


def build_stem(
    buffer: GeometryBuffer,
    x: float,
    y: float,
    height: float,
    palette: PaletteConfig,
    count: int = 90,
    phase: float = 0.0,
) -> None:
    """Generate a gently curving organic flower stem from the wrap base up to the bloom."""
    green = np.asarray(palette.green, dtype=np.float64)
    green_light = np.asarray(palette.green_light, dtype=np.float64)

    z = np.linspace(-1.30, height, max(20, count))
    t = (z + 1.30) / max(height + 1.30, 1e-4)

    sx = x + 0.028 * np.sin(z * 2.1 + phase)
    sy = y + 0.028 * np.cos(z * 2.0 + phase)
    points = np.column_stack([sx, sy, z])

    tone = 0.25 + 0.35 * t[:, None]
    colors = green[None, :] * (1.0 - tone) + green_light[None, :] * tone
    buffer.add(points, colors, size=0.9)
