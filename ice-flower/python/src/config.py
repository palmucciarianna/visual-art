"""Configuration for Ice Flower (ModernGL + GLFW)."""

from dataclasses import dataclass, field
from pathlib import Path


@dataclass(frozen=True)
class AppConfig:
    seed: int = 12
    petal_count: int = 9
    crack_count: int = 38
    star_count: int = 140
    width: int = 960
    height: int = 960
    fps: int = 60
    duration: float = 8.0
    export_mp4: bool = False
    output_dir: Path = field(default_factory=lambda: Path("output"))
