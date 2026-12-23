"""Animation timeline and camera orbit controller."""

from dataclasses import dataclass

from src.config import AnimationConfig
from src.geometry import smoothstep


@dataclass(frozen=True)
class FrameState:
    """Computed animation state for a single frame."""

    frame_index: int
    time: float
    phase: str
    dispersion_amount: float
    elevation: float
    azimuth: float


class AnimationTimeline:
    """Maps frame indices to timeline phases, dispersion amount, and camera angles."""

    def __init__(self, config: AnimationConfig) -> None:
        self.config = config
        self.total_frames = max(1, int(round(config.fps * config.duration)))

    def evaluate(self, frame_index: int) -> FrameState:
        """Return the FrameState for a given 0-based frame index."""
        cfg = self.config
        time = frame_index / max(cfg.fps, 1)

        if time < cfg.hold_start:
            phase = "bouquet"
            amount = 0.0
        elif time < cfg.dissolve_end:
            phase = "dissolve"
            span = max(cfg.dissolve_end - cfg.hold_start, 1e-6)
            amount = float(smoothstep((time - cfg.hold_start) / span))
        elif time < cfg.cloud_end:
            phase = "cloud"
            amount = 1.0
        else:
            phase = "reconstruct"
            span = max(cfg.duration - cfg.cloud_end, 1e-6)
            amount = 1.0 - float(smoothstep((time - cfg.cloud_end) / span))

        azimuth = cfg.base_azimuth + time * cfg.azimuth_speed
        elevation = cfg.base_elevation + 1.5 * float(smoothstep(amount))

        return FrameState(
            frame_index=frame_index,
            time=time,
            phase=phase,
            dispersion_amount=amount,
            elevation=elevation,
            azimuth=azimuth,
        )
