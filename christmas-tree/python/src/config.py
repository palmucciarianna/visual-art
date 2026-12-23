"""Centralized configuration for Procedural Christmas Tree (ModernGL + GLFW)."""

from dataclasses import dataclass, field
from pathlib import Path
from typing import Literal


@dataclass(frozen=True)
class PaletteConfig:
    """Dark teal nighttime palette and festive material colors."""

    background: tuple[float, float, float] = (0.024, 0.102, 0.125)  # #061a20
    snow_ground: tuple[float, float, float] = (0.86, 0.91, 0.92)
    trunk_dark: tuple[float, float, float] = (0.24, 0.15, 0.10)
    trunk_light: tuple[float, float, float] = (0.40, 0.25, 0.16)
    pine_dark: tuple[float, float, float] = (0.02, 0.11, 0.08)
    pine_mid: tuple[float, float, float] = (0.04, 0.24, 0.14)
    pine_light: tuple[float, float, float] = (0.11, 0.36, 0.20)
    gold: tuple[float, float, float] = (1.00, 0.68, 0.16)
    warm_light: tuple[float, float, float] = (1.00, 0.85, 0.45)
    red: tuple[float, float, float] = (0.80, 0.05, 0.08)
    silver: tuple[float, float, float] = (0.80, 0.88, 0.92)
    white: tuple[float, float, float] = (0.96, 0.98, 1.00)


@dataclass(frozen=True)
class TreeConfig:
    """Procedural tree geometry and decoration counts."""

    height: float = 5.8
    base_radius: float = 1.60
    branch_levels: int = 24
    branches_per_level: int = 12
    needles_per_twig: int = 10
    ornament_count: int = 40
    garland_turns: float = 6.5
    garland_samples: int = 900
    fairy_light_count: int = 260
    snow_particle_count: int = 350
    star_count: int = 240
    detail: float = 1.0


@dataclass(frozen=True)
class AnimationConfig:
    """Progressive growth timeline and camera parameters."""

    fps: int = 24
    duration: float = 10.0
    camera_distance: float = 8.4
    camera_elevation: float = 15.0
    camera_azimuth: float = -55.0
    azimuth_speed: float = 4.0


@dataclass(frozen=True)
class RenderConfig:
    """Window resolution, quality preset, and export settings."""

    quality: Literal["preview", "high"] = "high"
    width: int = 960
    height: int = 1080
    export_mp4: bool = False
    output_dir: Path = field(default_factory=lambda: Path("output"))
    output_name: str = "christmas_tree_py"


@dataclass(frozen=True)
class AppConfig:
    """Top-level configuration."""

    seed: int = 12
    palette: PaletteConfig = field(default_factory=PaletteConfig)
    tree: TreeConfig = field(default_factory=TreeConfig)
    animation: AnimationConfig = field(default_factory=AnimationConfig)
    render: RenderConfig = field(default_factory=RenderConfig)


def make_preset_config(
    quality: Literal["preview", "high"] = "high",
    seed: int = 12,
    export_mp4: bool = False,
    fps: int = 24,
    duration: float = 10.0,
    output_dir: Path | None = None,
) -> AppConfig:
    """Create a preview or high-quality configuration."""
    if quality == "preview":
        tree = TreeConfig(detail=0.55, ornament_count=24, fairy_light_count=140, snow_particle_count=160)
        render = RenderConfig(
            quality="preview",
            width=640,
            height=720,
            export_mp4=export_mp4,
            output_dir=output_dir or Path("output"),
        )
    else:
        tree = TreeConfig(detail=1.0)
        render = RenderConfig(
            quality="high",
            width=960,
            height=1080,
            export_mp4=export_mp4,
            output_dir=output_dir or Path("output"),
        )

    return AppConfig(
        seed=seed,
        tree=tree,
        animation=AnimationConfig(fps=fps, duration=duration),
        render=render,
    )
