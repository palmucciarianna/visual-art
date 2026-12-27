import numpy as np
from main import build_garden_geometry


def test_garden_geometry() -> None:
    h, f, ff, st = build_garden_geometry()
    for arr in (h, f, ff, st):
        assert np.all(np.isfinite(arr)) and len(arr) > 0
