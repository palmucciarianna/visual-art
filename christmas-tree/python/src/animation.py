"""Animation timeline for progressive Christmas tree growth."""

from dataclasses import dataclass

from src.config import AnimationConfig
from src.geometry import smoothstep


@dataclass(frozen=True)
class TreeFrameState:
    """State for a single frame."""

    time: float
    progress: float
    azimuth: float
    elevation: float


class TreeTimeline:
    """Controls progressive bottom-to-top tree growth and camera orbit."""

    def __init__(self, config: AnimationConfig) -> None:
        self.config = config
        self.total_frames = max(1, int(round(config.fps * config.duration)))

    def evaluate(self, time: float) -> TreeFrameState:
        """Compute normalized growth progress in [0, 1] and camera angles."""
        cfg = self.config
        t = time % cfg.duration if cfg.duration > 0 else 0.0
        # Reach full tree around 90% of duration, hold for final 10%
        progress = float(smoothstep(t / max(cfg.duration * 0.90, 1e-4)))
        azimuth = cfg.camera_azimuth + t * cfg.azimuth_speed
        return TreeFrameState(
            time=t,
            progress=progress,
            azimuth=azimuth,
            elevation=cfg.camera_elevation,
        )
