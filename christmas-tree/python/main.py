"""CLI entry point for Procedural Christmas Tree (ModernGL + GLFW)."""

import argparse
from pathlib import Path
import sys

from src.config import make_preset_config
from src.renderer import ChristmasTreeRenderer


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Procedural Christmas Tree — ModernGL + GLFW")
    parser.add_argument("--quality", choices=["preview", "high"], default="high")
    parser.add_argument("--export-mp4", action="store_true", help="Render offscreen and stream MP4 via FFmpeg")
    parser.add_argument("--fps", type=int, default=24)
    parser.add_argument("--duration", type=float, default=10.0)
    parser.add_argument("--seed", type=int, default=12)
    parser.add_argument("--output-dir", type=Path, default=Path("output"))
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    cfg = make_preset_config(
        quality=args.quality,
        seed=args.seed,
        export_mp4=args.export_mp4,
        fps=args.fps,
        duration=args.duration,
        output_dir=args.output_dir,
    )
    shader_dir = Path(__file__).resolve().parent / "shaders"
    renderer = ChristmasTreeRenderer(cfg, shader_dir)
    return renderer.run()


if __name__ == "__main__":
    sys.exit(main())
