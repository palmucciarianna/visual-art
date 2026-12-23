"""CLI entry point for Ice Flower (ModernGL + GLFW)."""

import argparse
from pathlib import Path
import sys

from src.config import AppConfig
from src.renderer import IceFlowerRenderer


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Ice Flower — ModernGL 3D")
    parser.add_argument("--export-mp4", action="store_true")
    args = parser.parse_args(argv)
    cfg = AppConfig(export_mp4=args.export_mp4)
    return IceFlowerRenderer(cfg, Path(__file__).resolve().parent / "shaders").run()


if __name__ == "__main__":
    sys.exit(main())
