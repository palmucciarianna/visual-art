"""Modular scene components for New Year 2027 (Sky, Mountains, Trees, Lake, Fireworks, Title)."""

from dataclasses import dataclass
import math
import random
import pygame

from src.config import LandscapeConfig


@dataclass
class Star:
    x: float
    y: float
    size: float
    phase: float
    speed: float


class Sky:
    """Gradient night sky with twinkling stars."""

    def __init__(self, cfg: LandscapeConfig, rng: random.Random) -> None:
        self.cfg = cfg
        self.stars = [
            Star(
                x=rng.uniform(0, cfg.width),
                y=rng.uniform(0, cfg.lake_y - 20),
                size=rng.uniform(0.8, 2.6),
                phase=rng.uniform(0.0, math.tau),
                speed=rng.uniform(1.5, 4.0),
            )
            for _ in range(cfg.star_count)
        ]
        self._bg = pygame.Surface((cfg.width, cfg.lake_y))
        for y in range(cfg.lake_y):
            t = y / max(cfg.lake_y - 1, 1)
            r = int(cfg.sky_top[0] * (1 - t) + cfg.sky_bottom[0] * t)
            g = int(cfg.sky_top[1] * (1 - t) + cfg.sky_bottom[1] * t)
            b = int(cfg.sky_top[2] * (1 - t) + cfg.sky_bottom[2] * t)
            pygame.draw.line(self._bg, (r, g, b), (0, y), (cfg.width, y))

    def draw(self, surface: pygame.Surface, time_sec: float) -> None:
        surface.blit(self._bg, (0, 0))
        for s in self.stars:
            b = int(145 + 110 * (0.5 + 0.5 * math.sin(time_sec * s.speed + s.phase)))
            pygame.draw.circle(surface, (b, b, 255), (int(s.x), int(s.y)), max(1, int(s.size)))


class Mountains:
    """Layered procedural snow-capped mountain ranges."""

    def __init__(self, cfg: LandscapeConfig) -> None:
        self.cfg = cfg
        self.far_ridge = [(0, 440), (160, 240), (340, 390), (540, 195), (760, 385), (980, 235), (1200, 430)]
        self.mid_ridge = [(0, 460), (240, 315), (490, 445), (740, 290), (990, 450), (1200, 340)]

    def draw(self, surface: pygame.Surface) -> None:
        w, ly = self.cfg.width, self.cfg.lake_y
        pygame.draw.polygon(surface, (42, 52, 108), self.far_ridge + [(w, ly), (0, ly)])
        # Snow caps on far peaks
        for idx in (1, 3, 5):
            px, py = self.far_ridge[idx]
            cap = [(px, py), (px - 36, py + 48), (px, py + 36), (px + 36, py + 48)]
            pygame.draw.polygon(surface, (215, 226, 252), cap)

        pygame.draw.polygon(surface, (26, 40, 86), self.mid_ridge + [(w, ly), (0, ly)])
        for idx in (1, 3):
            px, py = self.mid_ridge[idx]
            cap = [(px, py), (px - 28, py + 38), (px, py + 28), (px + 28, py + 38)]
            pygame.draw.polygon(surface, (185, 204, 240), cap)


class PineTrees:
    """Shoreline pine silhouettes."""

    def __init__(self, cfg: LandscapeConfig, rng: random.Random) -> None:
        self.trees = [
            (rng.randint(15, cfg.width - 15), cfg.lake_y + rng.randint(-4, 6), rng.randint(24, 54))
            for _ in range(cfg.tree_count)
        ]

    def draw(self, surface: pygame.Surface) -> None:
        for x, base_y, h in self.trees:
            for tier in range(3):
                ty = base_y - tier * (h * 0.25)
                tw = (h * 0.42) * (1.0 - tier * 0.24)
                th = h * 0.42
                pts = [(x, ty - th), (x - tw, ty), (x + tw, ty)]
                pygame.draw.polygon(surface, (12, 34, 48), pts)


class Lake:
    """Reflective foreground lake with animated ripples."""

    def __init__(self, cfg: LandscapeConfig, rng: random.Random) -> None:
        self.cfg = cfg
        self.ripples = [
            (rng.uniform(0, cfg.width), rng.uniform(cfg.lake_y + 8, cfg.height - 6), rng.uniform(12, 46), rng.uniform(0, math.tau))
            for _ in range(110)
        ]

    def draw(self, surface: pygame.Surface, time_sec: float) -> None:
        ly = self.cfg.lake_y
        lake_h = self.cfg.height - ly
        # Mirror upper scene vertically into the lake
        upper = surface.subsurface((0, max(0, ly - lake_h), self.cfg.width, lake_h))
        reflected = pygame.transform.flip(upper, False, True)
        reflected.set_alpha(95)
        pygame.draw.rect(surface, (10, 28, 72), (0, ly, self.cfg.width, lake_h))
        surface.blit(reflected, (0, ly))

        for rx, ry, length, phase in self.ripples:
            dx = math.sin(time_sec * 2.2 + phase) * 8.0
            alpha_col = (75, 125, 195)
            pygame.draw.line(surface, alpha_col, (int(rx + dx), int(ry)), (int(rx + dx + length), int(ry)), 1)


@dataclass
class Spark:
    x: float
    y: float
    vx: float
    vy: float
    color: tuple[int, int, int]
    life: float


class Fireworks:
    """Procedural multi-color firework bursts."""

    PALETTE = [
        (255, 209, 102),
        (255, 93, 115),
        (155, 246, 255),
        (205, 180, 219),
        (184, 242, 139),
    ]

    def __init__(self, cfg: LandscapeConfig, rng: random.Random) -> None:
        self.cfg = cfg
        self.rng = rng
        self.sparks: list[Spark] = []
        self.timer = 0.0
        self.idx = 0

    def spawn_burst(self) -> None:
        cx = self.rng.uniform(140, self.cfg.width - 140)
        cy = self.rng.uniform(80, self.cfg.lake_y - 140)
        col = self.PALETTE[self.idx % len(self.PALETTE)]
        self.idx += 1
        for _ in range(self.rng.randint(70, 120)):
            a = self.rng.uniform(0, math.tau)
            sp = self.rng.uniform(60, 230)
            self.sparks.append(Spark(cx, cy, math.cos(a) * sp, math.sin(a) * sp, col, 1.0))

    def update(self, dt: float) -> None:
        self.timer += dt
        if self.timer >= 0.85:
            self.timer = 0.0
            self.spawn_burst()
        alive = []
        for s in self.sparks:
            s.x += s.vx * dt
            s.y += s.vy * dt
            s.vy += 120.0 * dt
            s.vx *= 1.0 - 0.6 * dt
            s.life -= 0.72 * dt
            if s.life > 0 and s.y < self.cfg.lake_y:
                alive.append(s)
        self.sparks = alive

    def draw(self, surface: pygame.Surface) -> None:
        for s in self.sparks:
            r = max(1, int(3.2 * s.life))
            c = tuple(int(ch * min(1.0, s.life * 1.1)) for ch in s.color)
            pygame.draw.circle(surface, c, (int(s.x), int(s.y)), r)


class Title2027:
    """Gradually appearing luminous 2027 centerpiece."""

    def __init__(self, cfg: LandscapeConfig) -> None:
        self.cfg = cfg
        self.font = pygame.font.SysFont("Arial", 104, bold=True)

    def draw(self, surface: pygame.Surface, time_sec: float) -> None:
        alpha = int(255 * min(1.0, max(0.0, (time_sec - 0.5) / 2.5)))
        if alpha <= 2:
            return
        glow_surf = self.font.render("2027", True, (255, 224, 140))
        glow_surf.set_alpha(int(alpha * 0.35))
        text_surf = self.font.render("2027", True, (245, 248, 255))
        text_surf.set_alpha(alpha)

        tx = self.cfg.width // 2 - text_surf.get_width() // 2
        ty = 180
        surface.blit(glow_surf, (tx + 2, ty + 2))
        surface.blit(text_surf, (tx, ty))
