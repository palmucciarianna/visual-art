"""Configuration for The Digital Bouquet (Botanical Growth in Pygame)."""

from dataclasses import dataclass


@dataclass(frozen=True)
class BouquetConfig:
    width: int = 1000
    height: int = 750
    fps: int = 60
    flower_count: int = 14
    seed: int = 42
    bg_color: tuple[int, int, int] = (5, 3, 10)
