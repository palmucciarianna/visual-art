import random
import pygame
from src.config import LandscapeConfig
from src.scene import Fireworks, Mountains, PineTrees, Sky


def test_newyear_scene_components() -> None:
    pygame.init()
    cfg = LandscapeConfig()
    rng = random.Random(cfg.seed)
    sky = Sky(cfg, rng)
    mountains = Mountains(cfg)
    trees = PineTrees(cfg, rng)
    fw = Fireworks(cfg, rng)
    fw.spawn_burst()
    fw.update(0.1)
    assert len(sky.stars) == cfg.star_count
    assert len(mountains.far_ridge) > 0
    assert len(trees.trees) == cfg.tree_count
    assert len(fw.sparks) > 0
    pygame.quit()
