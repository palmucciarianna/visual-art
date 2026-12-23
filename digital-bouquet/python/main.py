"""CLI entry point for Digital Bouquet (Python procedural edition)."""

import argparse
from pathlib import Path
import sys

from src.animation import AnimationTimeline
from src.bouquet import build_bouquet
from src.config import make_preset_config
from src.particles import ParticleSystem
from src.renderer import render_animation


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    """Parse command-line options for bouquet generation and rendering."""
    parser = argparse.ArgumentParser(description="Digital Bouquet — Procedural 3D Voxel Graphics")
    parser.add_argument("--quality", choices=["preview", "high"], default="high", help="Rendering quality preset")
    parser.add_argument("--roses", type=int, default=4, help="Number of roses in the bouquet")
    parser.add_argument("--lilies", type=int, default=4, help="Number of lilies in the bouquet")
    parser.add_argument("--particles", type=int, default=None, help="Maximum voxel particle count")
    parser.add_argument("--fps", type=int, default=None, help="Frames per second")
    parser.add_argument("--duration", type=float, default=10.0, help="Animation duration in seconds")
    parser.add_argument("--seed", type=int, default=42, help="Deterministic random seed")
    parser.add_argument("--format", choices=["mp4", "gif"], default="mp4", help="Output video format")
    parser.add_argument("--output-dir", type=Path, default=Path("output"), help="Directory for rendered output")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    """Run procedural bouquet generation, particle simulation, and video export."""
    args = parse_args(argv)
    config = make_preset_config(
        quality=args.quality,
        seed=args.seed,
        num_roses=max(0, args.roses),
        num_lilies=max(0, args.lilies),
        max_particles=args.particles,
        fps=args.fps,
        duration=max(1.0, args.duration),
        output_dir=args.output_dir,
        output_format=args.format,
    )

    print(f"Building procedural bouquet ({config.bouquet.num_roses} roses, {config.bouquet.num_lilies} lilies)...")
    positions, colors, _normals, sizes = build_bouquet(config)
    particles = ParticleSystem(positions, colors, sizes, config.particles, seed=config.seed)
    timeline = AnimationTimeline(config.animation)
    print(f"Particle cloud ready: {particles.count} voxels, {timeline.total_frames} frames @ {config.animation.fps} fps.")

    try:
        output_path = render_animation(config, particles, timeline)
    except KeyboardInterrupt:
        return 130

    print(f"Saved animation to: {output_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
