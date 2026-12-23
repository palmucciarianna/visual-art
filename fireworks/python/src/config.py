"""Configuration for Fireworks (ModernGL + GLFW)."""

from dataclasses import dataclass, field
from pathlib import Path


@dataclass(frozen=True)
class AppConfig:
    seed: int = 7
    width: int = 1080
    height: int = 720
    fps: int = 60
    duration: float = 12.0
    export_mp4: bool = False
    output_dir: Path = field(default_factory=lambda: Path("output"))
