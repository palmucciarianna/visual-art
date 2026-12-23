"""Automated tests for Digital Bouquet geometry, particles, timeline, and renderer fallbacks."""

from pathlib import Path
from unittest import mock

import numpy as np

from src.animation import AnimationTimeline
from src.bouquet import build_bouquet
from src.config import make_preset_config
from src.particles import ParticleSystem
from src.renderer import has_ffmpeg


def test_bouquet_geometry_valid_and_finite() -> None:
    cfg = make_preset_config(quality="preview", num_roses=3, num_lilies=3)
    positions, colors, normals, sizes = build_bouquet(cfg)

    assert positions.ndim == 2 and positions.shape[1] == 3
    assert colors.shape == positions.shape
    assert normals.shape == positions.shape
    assert sizes.shape == (len(positions),)
    assert len(positions) > 1000

    assert np.all(np.isfinite(positions))
    assert np.all(np.isfinite(colors))
    assert np.all(np.isfinite(normals))
    assert np.all((colors >= 0.0) & (colors <= 1.0))


def test_particle_system_dispersion_and_reconstruction() -> None:
    cfg = make_preset_config(quality="preview", max_particles=1500)
    positions, colors, _normals, sizes = build_bouquet(cfg)
    ps = ParticleSystem(positions, colors, sizes, cfg.particles, seed=cfg.seed)

    assert ps.count <= 1500
    at_start = ps.evaluate(amount=0.0, time=0.0)
    assert np.allclose(at_start, ps.origin)

    at_peak = ps.evaluate(amount=1.0, time=6.0)
    assert np.all(np.isfinite(at_peak))
    mean_disp = np.mean(np.linalg.norm(at_peak - ps.origin, axis=1))
    assert mean_disp > 1.0


def test_animation_timeline_phases() -> None:
    cfg = make_preset_config(quality="preview", fps=10, duration=10.0)
    timeline = AnimationTimeline(cfg.animation)
    assert timeline.total_frames == 100

    s0 = timeline.evaluate(0)
    assert s0.phase == "bouquet" and s0.dispersion_amount == 0.0

    s_dissolve = timeline.evaluate(35)
    assert s_dissolve.phase == "dissolve" and 0.0 < s_dissolve.dispersion_amount < 1.0

    s_cloud = timeline.evaluate(60)
    assert s_cloud.phase == "cloud" and s_cloud.dispersion_amount == 1.0

    s_reconstruct = timeline.evaluate(85)
    assert s_reconstruct.phase == "reconstruct" and 0.0 < s_reconstruct.dispersion_amount < 1.0


def test_cross_platform_output_path_and_missing_ffmpeg() -> None:
    cfg = make_preset_config(quality="preview", output_dir=Path("output") / "sub")
    assert isinstance(cfg.render.output_dir, Path)

    with mock.patch("shutil.which", return_value=None):
        assert has_ffmpeg() is False
