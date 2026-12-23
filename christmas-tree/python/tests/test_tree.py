"""Automated tests for Procedural Christmas Tree geometry, garland, timeline, and shaders."""

from pathlib import Path
import numpy as np

from src.animation import TreeTimeline
from src.config import make_preset_config
from src.decorations import (
    build_fairy_lights,
    build_garland_instances,
    build_ornaments,
    build_snow_ground,
    build_star_mesh,
    garland_point,
)
from src.tree import build_foliage_instances, build_trunk_mesh


def test_tree_geometry_and_silhouette() -> None:
    cfg = make_preset_config(quality="preview")
    rng = np.random.default_rng(cfg.seed)

    tr_v, tr_i = build_trunk_mesh(cfg.tree, cfg.palette)
    fol = build_foliage_instances(cfg.tree, cfg.palette, rng)

    assert tr_v.ndim == 2 and tr_v.shape[1] == 10
    assert len(tr_i) > 0
    assert fol.ndim == 2 and fol.shape[1] == 13
    assert np.all(np.isfinite(tr_v))
    assert np.all(np.isfinite(fol))


def test_garland_continuity_and_decorations() -> None:
    cfg = make_preset_config(quality="preview")
    rng = np.random.default_rng(cfg.seed)

    p = np.linspace(0.0, 1.0, 200)
    pts = garland_point(p, cfg.tree)
    diffs = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    assert np.all(diffs < 0.35)  # Continuous helix without jumps

    orn = build_ornaments(cfg.tree, cfg.palette, rng)
    gar = build_garland_instances(cfg.tree, cfg.palette)
    lgt = build_fairy_lights(cfg.tree, cfg.palette)
    st_v, st_i = build_star_mesh(cfg.tree, cfg.palette)
    gr_v, gr_i = build_snow_ground(cfg.palette)

    for arr in (orn, gar, lgt, st_v, gr_v):
        assert np.all(np.isfinite(arr))
    assert len(st_i) > 0 and len(gr_i) > 0


def test_timeline_and_shaders_present() -> None:
    cfg = make_preset_config(quality="preview", duration=10.0)
    tl = TreeTimeline(cfg.animation)
    assert tl.evaluate(0.0).progress == 0.0
    assert 0.0 < tl.evaluate(4.5).progress < 1.0
    assert tl.evaluate(9.5).progress == 1.0

    shader_dir = Path(__file__).resolve().parent.parent / "shaders"
    for name in ("tree.vert", "tree.frag", "foliage.vert", "foliage.frag", "particle.vert", "particle.frag"):
        assert (shader_dir / name).is_file()
