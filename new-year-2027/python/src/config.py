"""Centralized configuration for New Year 2027 Generative Landscape."""

from dataclasses import dataclass


@dataclass(frozen=True)
class LandscapeConfig:
    width: int = 1200
    height: int = 700
    fps: int = 60
    star_count: int = 320
    tree_count: int = 38
    lake_y: int = 460
    seed: int = 2027
    sky_top: tuple[int, int, int] = (10, 8, 36)
    sky_bottom: tuple[int, int, int] = (28, 22, 74)
