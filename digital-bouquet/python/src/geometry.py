"""Mathematical utilities, procedural noise, shading, and geometry buffer."""

from dataclasses import dataclass, field
import numpy as np
from numpy.typing import NDArray

FloatArray = NDArray[np.float64]


def smoothstep(t: FloatArray | float) -> FloatArray | float:
    """Hermite smoothstep interpolation clamped to [0, 1]."""
    x = np.clip(t, 0.0, 1.0)
    return x * x * (3.0 - 2.0 * x)


def smootherstep(t: FloatArray | float) -> FloatArray | float:
    """Ken Perlin's 5th-order smoothstep with zero 1st and 2nd derivatives at edges."""
    x = np.clip(t, 0.0, 1.0)
    return x * x * x * (x * (x * 6.0 - 15.0) + 10.0)


def ease_in_out_cubic(t: FloatArray | float) -> FloatArray | float:
    """Cubic ease-in-out curve on [0, 1]."""
    x = np.clip(t, 0.0, 1.0)
    return np.where(x < 0.5, 4.0 * x * x * x, 1.0 - ((-2.0 * x + 2.0) ** 3) / 2.0)


def normalize_vectors(vectors: FloatArray, eps: float = 1e-8) -> FloatArray:
    """Normalize an array of 3D vectors safely along the last axis."""
    norms = np.linalg.norm(vectors, axis=-1, keepdims=True)
    return vectors / np.maximum(norms, eps)


def compute_grid_normals(points_grid: FloatArray) -> FloatArray:
    """Compute surface normals for a 2D parametric grid (H, W, 3)."""
    du = np.gradient(points_grid, axis=0)
    dv = np.gradient(points_grid, axis=1)
    normals = np.cross(du, dv)
    return normalize_vectors(normals)


def apply_directional_lighting(
    base_colors: FloatArray,
    normals: FloatArray,
    light_dir: tuple[float, float, float] = (0.45, 0.35, 0.82),
    ambient: float = 0.42,
    diffuse: float = 0.58,
) -> FloatArray:
    """Shade base RGB colors using Lambertian directional lighting."""
    l_vec = np.asarray(light_dir, dtype=np.float64)
    l_vec = l_vec / np.linalg.norm(l_vec)
    n_dot_l = np.clip(np.sum(normals * l_vec, axis=-1, keepdims=True), 0.0, 1.0)
    # Soft wrap-around back lighting so dark petals retain depth
    back_light = 0.12 * np.clip(-np.sum(normals * l_vec, axis=-1, keepdims=True), 0.0, 1.0)
    intensity = ambient + diffuse * n_dot_l + back_light
    return np.clip(base_colors * intensity, 0.0, 1.0)


def procedural_turbulence(positions: FloatArray, time: float, seed_phase: FloatArray) -> FloatArray:
    """Generate smooth 3D trigonometric turbulence for organic particle drift."""
    px = positions[:, 0]
    py = positions[:, 1]
    pz = positions[:, 2]

    dx = np.sin(py * 2.1 + time * 1.9 + seed_phase) * np.cos(pz * 1.7 - time * 1.1)
    dy = np.cos(pz * 2.3 + time * 1.6 + seed_phase * 1.3) * np.sin(px * 1.9 + time * 0.9)
    dz = np.sin(px * 1.8 - time * 1.4 + seed_phase * 0.7) * np.cos(py * 2.2 + time * 1.3)
    return np.column_stack([dx, dy, dz])


@dataclass
class GeometryBuffer:
    """Accumulator for procedural 3D point clouds with colors and normals."""

    _positions: list[FloatArray] = field(default_factory=list)
    _colors: list[FloatArray] = field(default_factory=list)
    _normals: list[FloatArray] = field(default_factory=list)
    _sizes: list[FloatArray] = field(default_factory=list)

    def add(
        self,
        positions: FloatArray,
        colors: FloatArray,
        normals: FloatArray | None = None,
        size: float = 1.0,
    ) -> None:
        """Append points, colors, and optional normals to the buffer."""
        flat_pos = np.asarray(positions, dtype=np.float64).reshape(-1, 3)
        flat_col = np.clip(np.asarray(colors, dtype=np.float64).reshape(-1, 3), 0.0, 1.0)

        if normals is None:
            flat_nrm = np.tile(np.array([0.0, 0.0, 1.0], dtype=np.float64), (len(flat_pos), 1))
        else:
            flat_nrm = normalize_vectors(np.asarray(normals, dtype=np.float64).reshape(-1, 3))

        flat_sz = np.full(len(flat_pos), float(size), dtype=np.float64)

        self._positions.append(flat_pos)
        self._colors.append(flat_col)
        self._normals.append(flat_nrm)
        self._sizes.append(flat_sz)

    def build(self) -> tuple[FloatArray, FloatArray, FloatArray, FloatArray]:
        """Concatenate all accumulated arrays into contiguous (N, 3) arrays."""
        if not self._positions:
            empty_vec = np.empty((0, 3), dtype=np.float64)
            empty_sz = np.empty((0,), dtype=np.float64)
            return empty_vec, empty_vec, empty_vec, empty_sz

        positions = np.concatenate(self._positions, axis=0)
        colors = np.concatenate(self._colors, axis=0)
        normals = np.concatenate(self._normals, axis=0)
        sizes = np.concatenate(self._sizes, axis=0)
        return positions, colors, normals, sizes
