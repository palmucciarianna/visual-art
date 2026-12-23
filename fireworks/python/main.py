"""CLI entry point for Fireworks (ModernGL + GLFW)."""

import argparse
from pathlib import Path
import sys

from src.config import AppConfig
from src.renderer import FireworksRenderer


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Fireworks — ModernGL")
    parser.add_argument("--export-mp4", action="store_true")
    args = parser.parse_args(argv)
    return FireworksRenderer(AppConfig(export_mp4=args.export_mp4), Path(__file__).resolve().parent / "shaders").run()


if __name__ == "__main__":
    sys.exit(main())
