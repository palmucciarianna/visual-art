import numpy as np
from src.geometry import build_botanical_bouquet


def test_botanical_bouquet_geometry() -> None:
    pts = build_botanical_bouquet(15, 42)
    assert pts.ndim == 2 and pts.shape[1] == 10
    assert np.all(np.isfinite(pts))
    assert len(pts) > 15000
