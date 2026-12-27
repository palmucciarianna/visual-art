from src.bouquet import Bouquet
from src.config import BouquetConfig


def test_botanical_bouquet_growth() -> None:
    cfg = BouquetConfig(flower_count=8)
    bouquet = Bouquet(cfg)
    assert len(bouquet.stems) == 8
    for _ in range(40):
        bouquet.update(0.1, 4.0)
    assert all(s.progress > 0.5 for s in bouquet.stems)
