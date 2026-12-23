import numpy as np
from src.geometry import build_rose_mesh


def test_rose_mesh_valid() -> None:
    v, i = build_rose_mesh()
    assert v.ndim == 2 and v.shape[1] == 9
    assert np.all(np.isfinite(v)) and len(i) > 0
