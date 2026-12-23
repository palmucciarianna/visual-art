import numpy as np
from src.renderer import build_city_and_stars


def test_fireworks_city_and_stars() -> None:
    city, stars = build_city_and_stars(np.random.default_rng(7))
    assert np.all(np.isfinite(city))
    assert np.all(np.isfinite(stars))
    assert len(city) > 0 and len(stars) == 130
