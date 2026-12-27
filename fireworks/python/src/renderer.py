"""Upgraded Fireworks: comet streak trails (GL_LINES), willow/chrysanthemum/ring shells, lit city & bay reflection."""

from pathlib import Path
import numpy as np
import glfw
import moderngl

from src.config import AppConfig


def build_city_and_stars(rng: np.random.Generator) -> tuple[np.ndarray, np.ndarray]:
    """Build city silhouette + warm lit windows (pos2, col3) and stars (pos2, col3, size1, alpha1)."""
    city_verts = []
    bldg_col = [0.035, 0.055, 0.105]
    water_y = -0.66
    xs = np.linspace(-1.0, 1.0, 30, endpoint=False)
    for x in xs:
        w = float(rng.uniform(0.050, 0.105))
        h = float(rng.uniform(0.09, 0.40))
        x0, x1 = float(x), float(x + w)
        y0, y1 = water_y, water_y + h
        city_verts.extend([
            [x0, y0, *bldg_col], [x1, y0, *bldg_col], [x1, y1, *bldg_col],
            [x0, y0, *bldg_col], [x1, y1, *bldg_col], [x0, y1, *bldg_col],
        ])
        rows = int(h / 0.028)
        cols = max(1, int(w / 0.020))
        for r in range(1, rows):
            for c in range(cols):
                if rng.uniform(0.0, 1.0) < 0.34:
                    wx = x0 + 0.007 + c * 0.018
                    wy = y0 + 0.010 + r * 0.026
                    if wx + 0.007 < x1 and wy + 0.010 < y1:
                        wc = [1.0, 0.84, 0.45] if rng.uniform(0, 1) < 0.72 else [0.60, 0.86, 1.0]
                        city_verts.extend([
                            [wx, wy, *wc], [wx + 0.007, wy, *wc], [wx + 0.007, wy + 0.010, *wc],
                            [wx, wy, *wc], [wx + 0.007, wy + 0.010, *wc], [wx, wy + 0.010, *wc],
                        ])

    w0, w1 = [0.018, 0.036, 0.085], [0.008, 0.014, 0.038]
    city_verts.extend([
        [-1.0, -1.0, *w1], [1.0, -1.0, *w1], [1.0, water_y, *w0],
        [-1.0, -1.0, *w1], [1.0, water_y, *w0], [-1.0, water_y, *w0],
    ])

    stars = []
    for _ in range(200):
        stars.append([
            float(rng.uniform(-1.0, 1.0)),
            float(rng.uniform(water_y + 0.08, 0.98)),
            0.85, 0.90, 1.0,
            float(rng.uniform(1.5, 3.8)),
            float(rng.uniform(0.25, 0.75)),
        ])
    return np.asarray(city_verts, dtype=np.float32), np.asarray(stars, dtype=np.float32)


class FireworksRenderer:
    PALETTE = [
        (1.00, 0.80, 0.30),
        (1.00, 0.28, 0.46),
        (0.38, 0.90, 1.00),
        (0.84, 0.56, 1.00),
        (0.58, 0.98, 0.52),
        (1.00, 0.54, 0.22),
    ]

    def __init__(self, cfg: AppConfig, shader_dir: Path) -> None:
        self.cfg = cfg
        self.shader_dir = shader_dir
        self.rng = np.random.default_rng(cfg.seed)
        self.paused = False
        self.speed = 1.0
        self.rocket_timer = 0.0
        self.burst_idx = 0
        self.rockets: list[list[float]] = []
        self.pos = np.empty((0, 2), dtype=np.float32)
        self.tail = np.empty((0, 2), dtype=np.float32)
        self.vel = np.empty((0, 2), dtype=np.float32)
        self.col = np.empty((0, 3), dtype=np.float32)
        self.life = np.empty((0,), dtype=np.float32)
        self.drag = np.empty((0,), dtype=np.float32)

    def launch_rocket(self) -> None:
        rx = float(self.rng.uniform(-0.74, 0.74))
        vx = float(self.rng.uniform(-0.10, 0.10))
        vy = float(self.rng.uniform(1.10, 1.50))
        ty = float(self.rng.uniform(0.20, 0.76))
        c_idx = self.burst_idx % len(self.PALETTE)
        self.burst_idx += 1
        self.rockets.append([rx, -0.66, vx, vy, ty, float(c_idx)])

    def spawn_burst(self, cx: float, cy: float, color: tuple[float, float, float]) -> None:
        kind = self.burst_idx % 3
        n = 240 if kind == 0 else (210 if kind == 1 else 180)
        angles = self.rng.uniform(0.0, 2.0 * np.pi, n)
        if kind == 1:  # Double concentric ring
            speeds = np.where(np.arange(n) % 2 == 0, 0.68, 0.36) + self.rng.normal(0.0, 0.025, n)
            drag_val = 1.15
        elif kind == 2:  # Golden drooping willow
            speeds = self.rng.uniform(0.20, 0.72, n)
            color = (1.00, 0.84, 0.42)
            drag_val = 0.60
        else:  # Chrysanthemum
            speeds = self.rng.uniform(0.25, 0.92, n)
            drag_val = 0.95

        new_pos = np.tile([cx, cy], (n, 1)).astype(np.float32)
        new_vel = np.column_stack([np.cos(angles) * speeds, np.sin(angles) * speeds]).astype(np.float32)
        c2 = self.PALETTE[(self.burst_idx + 2) % len(self.PALETTE)]
        new_col = np.where((np.arange(n) % 4 == 0)[:, None], np.array(c2), np.array(color)).astype(np.float32)
        new_life = self.rng.uniform(0.85, 1.15, n).astype(np.float32)
        new_drag = np.full(n, drag_val, dtype=np.float32)

        self.pos = np.vstack([self.pos, new_pos]) if len(self.pos) else new_pos
        self.tail = np.vstack([self.tail, new_pos]) if len(self.tail) else new_pos
        self.vel = np.vstack([self.vel, new_vel]) if len(self.vel) else new_vel
        self.col = np.vstack([self.col, new_col]) if len(self.col) else new_col
        self.life = np.concatenate([self.life, new_life]) if len(self.life) else new_life
        self.drag = np.concatenate([self.drag, new_drag]) if len(self.drag) else new_drag

    def step(self, dt: float) -> None:
        self.rocket_timer += dt
        if self.rocket_timer >= 0.42:
            self.rocket_timer = 0.0
            self.launch_rocket()

        rem = []
        r_pos, r_tail, r_col = [], [], []
        for r in self.rockets:
            px, py = r[0], r[1]
            r[0] += r[2] * dt
            r[1] += r[3] * dt
            r[3] -= 0.40 * dt
            r_pos.append([r[0], r[1]])
            r_tail.append([px - r[2] * 0.04, py - r[3] * 0.04])
            r_col.append([1.0, 0.92, 0.70])
            if r[1] >= r[4] or r[3] <= 0.15:
                self.spawn_burst(r[0], r[1], self.PALETTE[int(r[5])])
            else:
                rem.append(r)
        self.rockets = rem

        if r_pos:
            rp = np.asarray(r_pos, dtype=np.float32)
            rt = np.asarray(r_tail, dtype=np.float32)
            rc = np.asarray(r_col, dtype=np.float32)
            zv = np.zeros((len(rp), 2), dtype=np.float32)
            self.pos = np.vstack([self.pos, rp]) if len(self.pos) else rp
            self.tail = np.vstack([self.tail, rt]) if len(self.tail) else rt
            self.vel = np.vstack([self.vel, zv]) if len(self.vel) else zv
            self.col = np.vstack([self.col, rc]) if len(self.col) else rc
            self.life = np.concatenate([self.life, np.full(len(rp), 0.35, dtype=np.float32)])
            self.drag = np.concatenate([self.drag, np.full(len(rp), 1.0, dtype=np.float32)])

        if len(self.pos) == 0:
            return
        self.tail = self.pos - self.vel * 0.055
        self.pos += self.vel * dt
        self.vel[:, 1] -= 0.42 * dt
        self.vel *= np.maximum(0.0, 1.0 - self.drag[:, None] * dt)
        self.life -= 0.58 * dt
        alive = (self.life > 0.0) & (self.pos[:, 1] > -0.66)
        self.pos, self.tail, self.vel, self.col, self.life, self.drag = (
            self.pos[alive], self.tail[alive], self.vel[alive], self.col[alive], self.life[alive], self.drag[alive]
        )

    def run(self) -> int:
        if not glfw.init():
            raise RuntimeError("Failed to initialize GLFW.")
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
        glfw.window_hint(glfw.SAMPLES, 4)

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

        dyn_pts = ctx.buffer(reserve=20000 * 28)
        vao_fw = ctx.vertex_array(prog_pts, [(dyn_pts, "2f 3f 1f 1f", "aPos", "aColor", "aSize", "aAlpha")])
        dyn_lines = ctx.buffer(reserve=40000 * 20)
        vao_lines = ctx.vertex_array(prog_city, [(dyn_lines, "2f 3f", "aPos", "aColor")])
        self.launch_rocket()

        def draw_frame(fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            ctx.clear(0.014, 0.020, 0.052, 1.0)
            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
            vao_stars.render(moderngl.POINTS)
            vao_city.render(moderngl.TRIANGLES)

            if len(self.pos) > 0:
                # 1. Comet streak lines (additive)
                n = len(self.pos)
                alpha_col = self.col * np.clip(self.life[:, None], 0.0, 1.0)
                line_data = np.empty((n * 2, 5), dtype=np.float32)
                line_data[0::2, :2] = self.pos
                line_data[0::2, 2:] = alpha_col
                line_data[1::2, :2] = self.tail
                line_data[1::2, 2:] = alpha_col * 0.15
                if line_data.nbytes > dyn_lines.size:
                    dyn_lines.orphan(line_data.nbytes * 2)
                dyn_lines.write(line_data.tobytes())

                ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
                vao_lines.render(moderngl.LINES, vertices=n * 2)

                # 2. Glowing spark heads + water reflection
                sky_packed = np.column_stack([self.pos, self.col, 7.5 * np.clip(self.life, 0.0, 1.0), np.clip(self.life, 0.0, 1.0)])
                refl_pos = np.column_stack([self.pos[:, 0], -0.66 - (self.pos[:, 1] + 0.66) * 0.25])
                refl_packed = np.column_stack([refl_pos, self.col * 0.60, 6.5 * np.clip(self.life, 0.0, 1.0), np.clip(self.life, 0.0, 1.0) * 0.32])
                packed = np.vstack([sky_packed, refl_packed]).astype(np.float32)
                if packed.nbytes > dyn_pts.size:
                    dyn_pts.orphan(packed.nbytes * 2)
                dyn_pts.write(packed.tobytes())
                vao_fw.render(moderngl.POINTS, vertices=len(packed))

        def on_key(_w, key, _sc, act, _m):
            if act not in (glfw.PRESS, glfw.REPEAT):
                return
            if key == glfw.KEY_ESCAPE:
                glfw.set_window_should_close(window, True)
            elif key == glfw.KEY_SPACE and act == glfw.PRESS:
                self.paused = not self.paused
            elif key == glfw.KEY_R and act == glfw.PRESS:
                self.launch_rocket()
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
