"""Centralized configuration for Digital Bouquet."""

from dataclasses import dataclass, field
from pathlib import Path
from typing import Literal


@dataclass(frozen=True)
class PaletteConfig:
    """RGB color palette in [0, 1] range."""

    background: str = "#08090d"
    pink_light: tuple[float, float, float] = (1.00, 0.68, 0.79)
    pink: tuple[float, float, float] = (0.87, 0.29, 0.52)
    pink_dark: tuple[float, float, float] = (0.43, 0.13, 0.29)
    white: tuple[float, float, float] = (1.00, 0.88, 0.90)
    green: tuple[float, float, float] = (0.18, 0.34, 0.20)
    green_light: tuple[float, float, float] = (0.39, 0.52, 0.29)
    yellow: tuple[float, float, float] = (0.91, 0.55, 0.19)
    paper: tuple[float, float, float] = (0.72, 0.39, 0.52)
    paper_light: tuple[float, float, float] = (0.88, 0.59, 0.69)


@dataclass(frozen=True)
class BouquetConfig:
    """Procedural bouquet composition parameters."""

    num_roses: int = 4
    num_lilies: int = 4
    num_leaves: int = 16
    bouquet_scale: float = 1.0
    flower_scale: float = 0.68
    density_multiplier: float = 1.0


@dataclass(frozen=True)
class ParticleConfig:
    """Particle cloud and dispersion parameters."""

    max_particles: int = 28000
    min_dispersion: float = 1.1
    max_dispersion: float = 4.0
    drift: tuple[float, float, float] = (0.9, 0.25, 0.15)
    swirl_strength: float = 0.85
    noise_amplitude: float = 0.32
    stagger_amount: float = 0.35


@dataclass(frozen=True)
class AnimationConfig:
    """Timeline and camera animation parameters."""

    fps: int = 24
    duration: float = 10.0
    hold_start: float = 2.0
    dissolve_end: float = 5.0
    cloud_end: float = 7.0
    base_elevation: float = 17.0
    base_azimuth: float = -55.0
    azimuth_speed: float = 3.2


@dataclass(frozen=True)
class RenderConfig:
    """Rendering quality and video export settings."""

    quality: Literal["preview", "high"] = "high"
    width_px: int = 990
    height_px: int = 990
    dpi: int = 110
    bitrate: int = 4500
    point_size: float = 5.5
    output_dir: Path = field(default_factory=lambda: Path("output"))
    output_name: str = "digital_bouquet"
    output_format: Literal["mp4", "gif"] = "mp4"


@dataclass(frozen=True)
class AppConfig:
    """Top-level application configuration."""

    seed: int = 42
    palette: PaletteConfig = field(default_factory=PaletteConfig)
    bouquet: BouquetConfig = field(default_factory=BouquetConfig)
    particles: ParticleConfig = field(default_factory=ParticleConfig)
    animation: AnimationConfig = field(default_factory=AnimationConfig)
    render: RenderConfig = field(default_factory=RenderConfig)


def make_preset_config(
    quality: Literal["preview", "high"] = "high",
    seed: int = 42,
    num_roses: int = 4,
    num_lilies: int = 4,
    max_particles: int | None = None,
    fps: int | None = None,
    duration: float = 10.0,
    output_dir: Path | None = None,
    output_format: Literal["mp4", "gif"] = "mp4",
) -> AppConfig:
    """Build an AppConfig for either fast preview or high-quality rendering."""
    if quality == "preview":
        resolved_particles = max_particles if max_particles is not None else 9000
        resolved_fps = fps if fps is not None else 15
        render_cfg = RenderConfig(
            quality="preview",
            width_px=640,
            height_px=640,
            dpi=80,
            bitrate=2200,
            point_size=4.5,
            output_dir=output_dir or Path("output"),
            output_format=output_format,
        )
        density = 0.65
    else:
        resolved_particles = max_particles if max_particles is not None else 28000
        resolved_fps = fps if fps is not None else 24
        render_cfg = RenderConfig(
            quality="high",
            width_px=990,
            height_px=990,
            dpi=110,
            bitrate=4500,
            point_size=5.5,
            output_dir=output_dir or Path("output"),
            output_format=output_format,
        )
        density = 1.0

    return AppConfig(
        seed=seed,
        bouquet=BouquetConfig(
            num_roses=num_roses,
            num_lilies=num_lilies,
            density_multiplier=density,
        ),
        particles=ParticleConfig(max_particles=resolved_particles),
        animation=AnimationConfig(fps=resolved_fps, duration=duration),
        render=render_cfg,
    )
