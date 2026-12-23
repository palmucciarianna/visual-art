"""Procedural night-sky fireworks simulation with city skyline, stars, trails, and gravity."""

from pathlib import Path
import shutil
import subprocess

import glfw
import moderngl
import numpy as np

from src.config import AppConfig


def build_city_and_stars(rng: np.random.Generator) -> tuple[np.ndarray, np.ndarray]:
    """Build city silhouette triangles (pos2, col3) and sky stars (pos2, col3, size1, alpha1)."""
    city_verts = []
    col = [0.063, 0.102, 0.169]  # #101a2b
    xs = np.linspace(-1.0, 1.0, 26, endpoint=False)
    for x in xs:
        w = float(rng.uniform(0.045, 0.10))
        h = float(rng.uniform(0.08, 0.34))
        y0, y1 = -1.0, -1.0 + h
        x0, x1 = float(x), float(x + w)
        city_verts.extend([
            [x0, y0, *col], [x1, y0, *col], [x1, y1, *col],
            [x0, y0, *col], [x1, y1, *col], [x0, y1, *col],
        ])

    stars = []
    for _ in range(130):
        sx = float(rng.uniform(-1.0, 1.0))
        sy = float(rng.uniform(-0.5, 0.98))
        sz = float(rng.uniform(2.0, 4.5))
        stars.append([sx, sy, 0.85, 0.90, 1.0, sz, float(rng.uniform(0.25, 0.65))])

    return np.asarray(city_verts, dtype=np.float32), np.asarray(stars, dtype=np.float32)


class FireworksRenderer:
    PALETTE = [
        (1.00, 0.82, 0.40),
        (1.00, 0.36, 0.45),
        (0.61, 0.96, 1.00),
        (0.80, 0.71, 0.86),
        (1.00, 1.00, 1.00),
        (0.72, 0.95, 0.55),
    ]

    def __init__(self, cfg: AppConfig, shader_dir: Path) -> None:
        self.cfg = cfg
        self.shader_dir = shader_dir
        self.rng = np.random.default_rng(cfg.seed)
        self.paused = False
        self.speed = 1.0
        self.burst_timer = 0.0
        self.burst_idx = 0
        self.pos = np.empty((0, 2), dtype=np.float32)
        self.vel = np.empty((0, 2), dtype=np.float32)
        self.col = np.empty((0, 3), dtype=np.float32)
        self.life = np.empty((0,), dtype=np.float32)
        self.size = np.empty((0,), dtype=np.float32)

    def spawn_burst(self) -> None:
        cx = float(self.rng.uniform(-0.72, 0.72))
        cy = float(self.rng.uniform(0.05, 0.72))
        color = self.PALETTE[self.burst_idx % len(self.PALETTE)]
        self.burst_idx += 1

        n = int(self.rng.integers(95, 165))
        angles = self.rng.uniform(0.0, 2.0 * np.pi, n)
        speeds = self.rng.uniform(0.22, 0.88, n)
        new_pos = np.tile([cx, cy], (n, 1)).astype(np.float32)
        new_vel = np.column_stack([np.cos(angles) * speeds, np.sin(angles) * speeds]).astype(np.float32)
        new_col = np.tile(color, (n, 1)).astype(np.float32)
        new_life = np.ones(n, dtype=np.float32)
        new_size = self.rng.uniform(6.0, 14.0, n).astype(np.float32)

        self.pos = np.vstack([self.pos, new_pos]) if len(self.pos) else new_pos
        self.vel = np.vstack([self.vel, new_vel]) if len(self.vel) else new_vel
        self.col = np.vstack([self.col, new_col]) if len(self.col) else new_col
        self.life = np.concatenate([self.life, new_life]) if len(self.life) else new_life
        self.size = np.concatenate([self.size, new_size]) if len(self.size) else new_size

    def step(self, dt: float) -> None:
        self.burst_timer += dt
        if self.burst_timer >= 0.55:
            self.burst_timer = 0.0
            self.spawn_burst()

        if len(self.pos) == 0:
            return
        self.pos += self.vel * dt
        self.vel[:, 1] -= 0.52 * dt
        self.vel *= (1.0 - 0.65 * dt)
        self.life -= 0.68 * dt
        alive = (self.life > 0.0) & (self.pos[:, 1] > -0.95)
        self.pos = self.pos[alive]
        self.vel = self.vel[alive]
        self.col = self.col[alive]
        self.life = self.life[alive]
        self.size = self.size[alive]

    def run(self) -> int:
        if not glfw.init():
            raise RuntimeError("Failed to initialize GLFW.")
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
        if self.cfg.export_mp4:
            glfw.window_hint(glfw.VISIBLE, False)

        window = glfw.create_window(self.cfg.width, self.cfg.height, "Fireworks — ModernGL", None, None)
        if not window:
            glfw.terminate()
            return 1
        glfw.make_context_current(window)
        glfw.swap_interval(1)
        ctx = moderngl.create_context()
        ctx.enable(moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

        prog_city = ctx.program(
            vertex_shader=(self.shader_dir / "city.vert").read_text(encoding="utf-8"),
            fragment_shader=(self.shader_dir / "city.frag").read_text(encoding="utf-8"),
        )
        prog_pts = ctx.program(
            vertex_shader=(self.shader_dir / "fw_point.vert").read_text(encoding="utf-8"),
            fragment_shader=(self.shader_dir / "fw_point.frag").read_text(encoding="utf-8"),
        )

        city_v, stars_v = build_city_and_stars(self.rng)
        vao_city = ctx.vertex_array(prog_city, [(ctx.buffer(city_v.tobytes()), "2f 3f", "aPos", "aColor")])
        vao_stars = ctx.vertex_array(prog_pts, [(ctx.buffer(stars_v.tobytes()), "2f 3f 1f 1f", "aPos", "aColor", "aSize", "aAlpha")])

        dyn_buf = ctx.buffer(reserve=4096 * 28)
        vao_fw = ctx.vertex_array(prog_pts, [(dyn_buf, "2f 3f 1f 1f", "aPos", "aColor", "aSize", "aAlpha")])
        self.spawn_burst()

        def draw_frame(fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            ctx.clear(0.020, 0.031, 0.071, 1.0)  # #050812
            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
            vao_stars.render(moderngl.POINTS)
            vao_city.render(moderngl.TRIANGLES)

            if len(self.pos) > 0:
                packed = np.column_stack([
                    self.pos,
                    self.col,
                    self.size * self.life,
                    self.life,
                ]).astype(np.float32)
                n_bytes = len(packed) * 28
                if n_bytes > dyn_buf.size:
                    dyn_buf.orphan(n_bytes * 2)
                dyn_buf.write(packed.tobytes())
                ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
                vao_fw.render(moderngl.POINTS, vertices=len(packed))

        def on_key(_w, key, _sc, act, _m):
            if act not in (glfw.PRESS, glfw.REPEAT):
                return
            if key == glfw.KEY_ESCAPE:
                glfw.set_window_should_close(window, True)
            elif key == glfw.KEY_SPACE and act == glfw.PRESS:
                self.paused = not self.paused
            elif key == glfw.KEY_R and act == glfw.PRESS:
                self.spawn_burst()
            elif key in (glfw.KEY_UP, glfw.KEY_RIGHT):
                self.speed = min(3.0, self.speed + 0.2)
            elif key in (glfw.KEY_DOWN, glfw.KEY_LEFT):
                self.speed = max(0.2, self.speed - 0.2)

        glfw.set_key_callback(window, on_key)
        last = glfw.get_time()
        while not glfw.window_should_close(window):
            now = glfw.get_time()
            dt = min(now - last, 0.05)
            last = now
            if not self.paused:
                self.step(dt * self.speed)
            fb_w, fb_h = glfw.get_framebuffer_size(window)
            draw_frame(fb_w, fb_h)
            glfw.swap_buffers(window)
            glfw.poll_events()

        glfw.terminate()
        return 0
