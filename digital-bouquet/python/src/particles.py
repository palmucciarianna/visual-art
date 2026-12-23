"""GPU-inspired CPU particle system with procedural dispersion and reconstruction."""

import numpy as np

from src.config import ParticleConfig
from src.geometry import FloatArray, ease_in_out_cubic, normalize_vectors, procedural_turbulence, smoothstep


class ParticleSystem:
    """Manages voxel particles transitioning between bouquet form and dispersed cloud."""

    def __init__(
        self,
        positions: FloatArray,
        colors: FloatArray,
        sizes: FloatArray,
        config: ParticleConfig,
        seed: int = 42,
    ) -> None:
        rng = np.random.default_rng(seed)

        if len(positions) > config.max_particles:
            idx = rng.choice(len(positions), config.max_particles, replace=False)
            positions = positions[idx]
            colors = colors[idx]
            sizes = sizes[idx]

        self.origin: FloatArray = positions.astype(np.float64, copy=True)
        self.colors: FloatArray = np.clip(colors.astype(np.float64, copy=True), 0.0, 1.0)
        self.sizes: FloatArray = sizes.astype(np.float64, copy=True)
        self.count: int = len(self.origin)
        self.config: ParticleConfig = config

        # Outward dispersion vectors + subtle upward/rightward drift
        directions = rng.normal(size=(self.count, 3))
        self.directions: FloatArray = normalize_vectors(directions)
        self.distances: FloatArray = rng.uniform(config.min_dispersion, config.max_dispersion, (self.count, 1))
        self.seed_phase: FloatArray = rng.uniform(0.0, 2.0 * np.pi, size=(self.count,))
        self.stagger: FloatArray = rng.uniform(0.0, config.stagger_amount, size=(self.count,))

        # Tangential swirl axis around Z
        radial_xy = np.column_stack([-self.origin[:, 1], self.origin[:, 0], np.zeros(self.count)])
        self.swirl_vec: FloatArray = normalize_vectors(radial_xy) * config.swirl_strength

        drift = np.asarray(config.drift, dtype=np.float64)
        self.target: FloatArray = self.origin + self.directions * self.distances + drift

    def evaluate(self, amount: float, time: float) -> FloatArray:
        """Compute particle positions at normalized dispersion amount in [0, 1] and elapsed time."""
        if self.count == 0:
            return self.origin

        if amount <= 0.0:
            return self.origin

        # Individual per-particle staggered progress so particles peel away organically
        denom = max(1.0 - self.config.stagger_amount, 1e-4)
        local_t = np.clip((amount - self.stagger * (1.0 - amount)) / denom, 0.0, 1.0)
        eased = ease_in_out_cubic(smoothstep(local_t))[:, None]

        # Arc/swirl trajectory peaking mid-flight
        arc = np.sin(np.pi * local_t)[:, None]
        turbulence = procedural_turbulence(self.origin, time, self.seed_phase)

        current = (
            self.origin * (1.0 - eased)
            + self.target * eased
            + (self.swirl_vec + turbulence * self.config.noise_amplitude) * arc
        )

        # Gentle suspension float when fully dispersed
        if amount >= 0.99:
            current = current + turbulence * (0.14 * self.config.noise_amplitude)

        return current
