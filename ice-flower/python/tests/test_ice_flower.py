import numpy as np
from src.geometry import build_aurora_ribbons, build_ice_cracks_and_snow, build_layered_ice_lotus, build_mountains_and_cabin


def test_ice_flower_geometry() -> None:
    rng = np.random.default_rng(12)
    lv, li = build_layered_ice_lotus()
    av, ai = build_aurora_ribbons()
    mv, mi = build_mountains_and_cabin()
    cracks, snow = build_ice_cracks_and_snow(rng)
    for arr in (lv, av, mv, cracks, snow):
        assert np.all(np.isfinite(arr))
    assert len(li) > 0 and len(ai) > 0 and len(mi) > 0
