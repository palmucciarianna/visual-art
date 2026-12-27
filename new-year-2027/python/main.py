"""CLI entry point for New Year 2027 (Pygame)."""

import random
import sys
import pygame

from src.config import LandscapeConfig
from src.scene import Fireworks, Lake, Mountains, PineTrees, Sky, Title2027


def main() -> int:
    pygame.init()
    cfg = LandscapeConfig()
    screen = pygame.display.set_mode((cfg.width, cfg.height), pygame.RESIZABLE)
    pygame.display.set_caption("New Year 2027 — Generative Landscape (Pygame)")
    clock = pygame.time.Clock()
    fps_font = pygame.font.SysFont("Arial", 16)

    rng = random.Random(cfg.seed)
    sky = Sky(cfg, rng)
    mountains = Mountains(cfg)
    trees = PineTrees(cfg, rng)
    lake = Lake(cfg, rng)
    fireworks = Fireworks(cfg, rng)
    title = Title2027(cfg)
    fireworks.spawn_burst()

    paused = False
    speed = 1.0
    sim_time = 0.0

    while True:
        dt = min(clock.tick(cfg.fps) / 1000.0, 0.05)
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                pygame.quit()
                return 0
            if event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    pygame.quit()
                    return 0
                if event.key == pygame.K_SPACE:
                    paused = not paused
                elif event.key == pygame.K_r:
                    sim_time = 0.0
                    fireworks.spawn_burst()
                elif event.key in (pygame.K_UP, pygame.K_RIGHT):
                    speed = min(3.0, speed + 0.2)
                elif event.key in (pygame.K_DOWN, pygame.K_LEFT):
                    speed = max(0.2, speed - 0.2)

        if not paused:
            step_dt = dt * speed
            sim_time += step_dt
            fireworks.update(step_dt)

        sky.draw(screen, sim_time)
        fireworks.draw(screen)
        mountains.draw(screen)
        trees.draw(screen)
        lake.draw(screen, sim_time)
        title.draw(screen, sim_time)

        fps_txt = fps_font.render(f"FPS: {int(clock.get_fps())} | Speed: {speed:.1f}x", True, (190, 210, 240))
        screen.blit(fps_txt, (16, 14))
        pygame.display.flip()


if __name__ == "__main__":
    sys.exit(main())
