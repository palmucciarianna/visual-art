import numpy as np
from src.geometry import build_embers, build_rose_mesh


def test_rose_mesh_valid() -> None:
    v, i = build_rose_mesh()
    emb = build_embers()
    assert v.ndim == 2 and v.shape[1] == 10
    assert np.all(np.isfinite(v)) and np.all(np.isfinite(emb)) and len(i) > 0
