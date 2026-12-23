import numpy as np
from main import build_morph_particles


def test_ring_butterfly_particles() -> None:
    pts, stars = build_morph_particles(1600)
    assert np.all(np.isfinite(pts)) and np.all(np.isfinite(stars))
    assert len(pts) == 1600 and len(stars) == 140
