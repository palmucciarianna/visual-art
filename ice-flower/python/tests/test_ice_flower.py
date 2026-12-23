import numpy as np
from src.geometry import build_crystal_petals, build_ice_core_and_stars, build_ice_cracks


def test_ice_flower_geometry() -> None:
    rng = np.random.default_rng(12)
    pv, pi = build_crystal_petals(9)
    cv, ci, stars = build_ice_core_and_stars(140, rng)
    cracks = build_ice_cracks(38, rng)
    for arr in (pv, cv, stars, cracks):
        assert np.all(np.isfinite(arr))
    assert len(pi) > 0 and len(ci) > 0
