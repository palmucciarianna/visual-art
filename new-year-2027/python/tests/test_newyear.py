import numpy as np
from src.scene import build_newyear_stippled_scene


def test_newyear_stippled_scene() -> None:
    pts = build_newyear_stippled_scene()
    assert pts.ndim == 2 and pts.shape[1] == 8
    assert np.all(np.isfinite(pts))
    assert len(pts) > 10000
