"""Modular botanical classes: Stem, Leaf, FlowerBud, Rose, Bouquet."""

import math
import random
import pygame

from src.config import BouquetConfig


class Leaf:
    """Pointed, shaded botanical leaf attached along a stem."""

    def __init__(self, t_pos: float, side: int, length: float, angle_offset: float) -> None:
        self.t_pos = t_pos
        self.side = side
        self.length = length
        self.angle_offset = angle_offset
        self.growth = 0.0

    def draw(self, surface: pygame.Surface, attach_x: float, attach_y: float, stem_progress: float) -> None:
        if stem_progress < self.t_pos:
            return
        self.growth = min(1.0, (stem_progress - self.t_pos) / 0.22)
        L = self.length * self.growth
        if L < 2.0:
            return
        angle = (-math.pi / 2.0) + self.side * (0.75 + self.angle_offset)
        tip_x = attach_x + math.cos(angle) * L
        tip_y = attach_y + math.sin(angle) * L
        nx, ny = -math.sin(angle), math.cos(angle)
        mid_x = (attach_x + tip_x) * 0.5
        mid_y = (attach_y + tip_y) * 0.5
        w = L * 0.28
        poly = [
            (attach_x, attach_y),
            (mid_x + nx * w, mid_y + ny * w),
            (tip_x, tip_y),
            (mid_x - nx * w, mid_y - ny * w),
        ]
        pygame.draw.polygon(surface, (42, 138, 76), poly)
        pygame.draw.line(surface, (95, 195, 118), (attach_x, attach_y), (tip_x, tip_y), 1)


class FlowerBud:
    """Small colored bud at the stem tip before the rose opens."""

    def __init__(self, color: tuple[int, int, int]) -> None:
        self.color = color

    def draw(self, surface: pygame.Surface, x: float, y: float, progress: float) -> None:
        if progress <= 0.0:
            return
        r = max(2, int(7 * progress))
        pygame.draw.circle(surface, self.color, (int(x), int(y)), r)


class Rose:
    """Multi-layered procedural rose with overlapping organic petals."""

    def __init__(self, color: tuple[int, int, int], max_radius: float) -> None:
        self.color = color
        self.max_radius = max_radius
        self.opening = 0.0

    def draw(self, surface: pygame.Surface, cx: float, cy: float) -> None:
        if self.opening <= 0.02:
            return
        layers = 4
        for layer in range(layers):
            q = (layer + 1) / layers
            petals = 5 + layer * 2
            ring_r = self.max_radius * q * self.opening * 0.68
            petal_r = max(2, int(self.max_radius * (0.28 + 0.14 * q) * self.opening))
            shade = 0.55 + 0.45 * q
            col = tuple(min(255, int(c * shade)) for c in self.color)
            rim = tuple(min(255, int(c * 1.15)) for c in col)
            for k in range(petals):
                a = layer * 0.6 + (math.tau * k / petals)
                px = cx + math.cos(a) * ring_r
                py = cy + math.sin(a) * ring_r * 0.85
                pygame.draw.circle(surface, col, (int(px), int(py)), petal_r)
                pygame.draw.circle(surface, rim, (int(px), int(py)), petal_r, 1)

        core_r = max(2, int(5 * self.opening))
        pygame.draw.circle(surface, (238, 196, 98), (int(cx), int(cy)), core_r)


class Stem:
    """Parametrically curved stem with attached leaves, bud, and rose."""

    def __init__(
        self,
        base_x: float,
        height: float,
        curve: float,
        delay: float,
        color: tuple[int, int, int],
        rng: random.Random,
    ) -> None:
        self.base_x = base_x
        self.height = height
        self.curve = curve
        self.delay = delay
        self.progress = 0.0
        self.leaves = [
            Leaf(rng.uniform(0.30, 0.55), -1, rng.uniform(28, 46), rng.uniform(-0.15, 0.15)),
            Leaf(rng.uniform(0.50, 0.78), 1, rng.uniform(28, 46), rng.uniform(-0.15, 0.15)),
        ]
        self.bud = FlowerBud(color)
        self.rose = Rose(color, rng.uniform(24, 34))

    def point_at(self, t: float, screen_h: int) -> tuple[float, float]:
        x = self.base_x + self.curve * math.sin(t * math.pi * 0.5)
        y = screen_h - self.height * t
        return x, y

    def update(self, dt: float, elapsed: float) -> None:
        if elapsed < self.delay:
            return
        self.progress = min(1.0, self.progress + 0.24 * dt)
        if self.progress > 0.82:
            self.rose.opening = min(1.0, self.rose.opening + 0.45 * dt)

    def draw(self, surface: pygame.Surface, screen_h: int) -> None:
        if self.progress <= 0.01:
            return
        pts = [self.point_at(self.progress * (i / 29.0), screen_h) for i in range(30)]
        pygame.draw.lines(surface, (42, 155, 88), False, [(int(x), int(y)) for x, y in pts], 3)

        for leaf in self.leaves:
            lx, ly = self.point_at(leaf.t_pos, screen_h)
            leaf.draw(surface, lx, ly, self.progress)

        tx, ty = pts[-1]
        if self.progress > 0.65 and self.rose.opening < 0.35:
            self.bud.draw(surface, tx, ty, min(1.0, (self.progress - 0.65) / 0.25))
        self.rose.draw(surface, tx, ty)


class Bouquet:
    """Complete animated botanical bouquet."""

    PALETTE = [
        (240, 100, 150),
        (220, 35, 75),
        (248, 224, 232),
        (255, 130, 172),
    ]

    def __init__(self, cfg: BouquetConfig) -> None:
        self.cfg = cfg
        rng = random.Random(cfg.seed)
        self.stems: list[Stem] = []
        for i in range(cfg.flower_count):
            spread = (i / max(cfg.flower_count - 1, 1)) - 0.5
            bx = cfg.width * 0.5 + spread * 140.0 + rng.uniform(-25, 25)
            h = rng.uniform(280, 520)
            curve = spread * 260.0 + rng.uniform(-65, 65)
            delay = i * 0.14
            col = self.PALETTE[i % len(self.PALETTE)]
            self.stems.append(Stem(bx, h, curve, delay, col, rng))

    def update(self, dt: float, elapsed: float) -> None:
        for stem in self.stems:
            stem.update(dt, elapsed)

    def draw(self, surface: pygame.Surface) -> None:
        for stem in self.stems:
            stem.draw(surface, self.cfg.height)
