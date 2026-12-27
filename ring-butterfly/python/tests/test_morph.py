import numpy as np
from main import build_morph_particles


def test_ring_butterfly_particles() -> None:
    pts, stars = build_morph_particles(4500)
    assert pts.ndim == 2 and pts.shape[1] == 11
    assert np.all(np.isfinite(pts)) and np.all(np.isfinite(stars))
    assert len(pts) == 4500 and len(stars) == 220
