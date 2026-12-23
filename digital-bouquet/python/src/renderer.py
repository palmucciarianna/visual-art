"""Streaming 3D renderer and video/GIF exporter (low memory footprint)."""

from pathlib import Path
import shutil
import subprocess
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from PIL import Image

from src.animation import AnimationTimeline
from src.config import AppConfig
from src.particles import ParticleSystem


def has_ffmpeg() -> bool:
    """Return True if ffmpeg is available on PATH."""
    return shutil.which("ffmpeg") is not None


def _canvas_to_rgb_bytes(fig: plt.Figure) -> bytes:
    """Extract raw RGB24 bytes from a Matplotlib Agg figure canvas."""
    fig.canvas.draw()
    rgba = np.asarray(fig.canvas.buffer_rgba())
    return rgba[:, :, :3].tobytes()


def render_animation(
    config: AppConfig,
    particles: ParticleSystem,
    timeline: AnimationTimeline,
) -> Path:
    """Render frames progressively to MP4 (via FFmpeg pipe) or GIF (via Pillow).

    Frames are streamed one at a time so the full video is never buffered in RAM.
    """
    r_cfg = config.render
    r_cfg.output_dir.mkdir(parents=True, exist_ok=True)

    use_mp4 = r_cfg.output_format == "mp4" and has_ffmpeg()
    if r_cfg.output_format == "mp4" and not use_mp4:
        print("Warning: ffmpeg not found on PATH; falling back to GIF export via Pillow.")

    ext = "mp4" if use_mp4 else "gif"
    output_path = r_cfg.output_dir / f"{r_cfg.output_name}_{r_cfg.quality}.{ext}"

    fig_w = r_cfg.width_px / r_cfg.dpi
    fig_h = r_cfg.height_px / r_cfg.dpi
    fig = plt.figure(figsize=(fig_w, fig_h), dpi=r_cfg.dpi, facecolor=config.palette.background)
    ax = fig.add_subplot(111, projection="3d")
    ax.set_facecolor(config.palette.background)
    ax.set_xlim(-4.2, 4.2)
    ax.set_ylim(-4.2, 4.2)
    ax.set_zlim(-2.4, 3.4)
    ax.set_box_aspect((1, 1, 1))
    ax.set_axis_off()

    scatter = ax.scatter(
        particles.origin[:, 0],
        particles.origin[:, 1],
        particles.origin[:, 2],
        c=particles.colors,
        s=r_cfg.point_size * particles.sizes,
        marker="s",
        depthshade=False,
        linewidths=0,
    )

    # Determine actual pixel dimensions from canvas
    fig.canvas.draw()
    canvas_w, canvas_h = fig.canvas.get_width_height()

    ffmpeg_proc: subprocess.Popen[bytes] | None = None
    gif_frames: list[Image.Image] = []

    if use_mp4:
        cmd = [
            "ffmpeg",
            "-y",
            "-f",
            "rawvideo",
            "-vcodec",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-s",
            f"{canvas_w}x{canvas_h}",
            "-r",
            str(config.animation.fps),
            "-i",
            "-",
            "-an",
            "-vcodec",
            "libx264",
            "-pix_fmt",
            "yuv420p",
            "-b:v",
            f"{r_cfg.bitrate}k",
            str(output_path),
        ]
        ffmpeg_proc = subprocess.Popen(
            cmd,
            stdin=subprocess.PIPE,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
        )

    total = timeline.total_frames
    try:
        for frame_idx in range(total):
            state = timeline.evaluate(frame_idx)
            pts = particles.evaluate(state.dispersion_amount, state.time)
            scatter._offsets3d = (pts[:, 0], pts[:, 1], pts[:, 2])
            ax.view_init(elev=state.elevation, azim=state.azimuth)

            rgb_bytes = _canvas_to_rgb_bytes(fig)
            if ffmpeg_proc is not None and ffmpeg_proc.stdin is not None:
                ffmpeg_proc.stdin.write(rgb_bytes)
            else:
                img = Image.frombytes("RGB", (canvas_w, canvas_h), rgb_bytes)
                gif_frames.append(img.convert("P", palette=Image.ADAPTIVE, colors=256))

            if (frame_idx + 1) % max(1, total // 10) == 0 or frame_idx + 1 == total:
                print(f"Rendered {frame_idx + 1}/{total} frames ({state.phase})")

        if ffmpeg_proc is not None:
            if ffmpeg_proc.stdin is not None:
                ffmpeg_proc.stdin.close()
            ret = ffmpeg_proc.wait()
            if ret != 0:
                err_msg = ffmpeg_proc.stderr.read().decode("utf-8", errors="replace") if ffmpeg_proc.stderr else ""
                raise RuntimeError(f"ffmpeg exited with code {ret}: {err_msg}")
        elif gif_frames:
            duration_ms = int(round(1000.0 / max(config.animation.fps, 1)))
            gif_frames[0].save(
                output_path,
                save_all=True,
                append_images=gif_frames[1:],
                duration=duration_ms,
                loop=0,
                optimize=True,
            )
    except KeyboardInterrupt:
        print("\nRendering interrupted by user.")
        if ffmpeg_proc is not None:
            ffmpeg_proc.terminate()
            ffmpeg_proc.wait()
        raise
    finally:
        plt.close(fig)

    return output_path
