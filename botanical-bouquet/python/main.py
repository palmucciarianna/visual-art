"""CLI entry point for The Digital Bouquet (Botanical Growth in Pygame)."""

import sys
import pygame

from src.bouquet import Bouquet
from src.config import BouquetConfig


def main() -> int:
    pygame.init()
    cfg = BouquetConfig()
    screen = pygame.display.set_mode((cfg.width, cfg.height), pygame.RESIZABLE)
    pygame.display.set_caption("The Digital Bouquet — Botanical Growth (Pygame)")
    clock = pygame.time.Clock()
    font = pygame.font.SysFont("Arial", 16)

    bouquet = Bouquet(cfg)
    paused = False
    speed = 1.0
    elapsed = 0.0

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
                    bouquet = Bouquet(cfg)
                    elapsed = 0.0
                elif event.key in (pygame.K_UP, pygame.K_RIGHT):
                    speed = min(3.0, speed + 0.2)
                elif event.key in (pygame.K_DOWN, pygame.K_LEFT):
                    speed = max(0.2, speed - 0.2)

        if not paused:
            step_dt = dt * speed
            elapsed += step_dt
            bouquet.update(step_dt, elapsed)

        screen.fill(cfg.bg_color)
        bouquet.draw(screen)
        txt = font.render(f"FPS: {int(clock.get_fps())} | Speed: {speed:.1f}x", True, (180, 210, 195))
        screen.blit(txt, (16, 14))
        pygame.display.flip()


if __name__ == "__main__":
    sys.exit(main())
