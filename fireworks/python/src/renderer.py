"""Upgraded Fireworks: launching rockets, multi-stage bursts, trails, lit city skyline, and bay reflection."""

from pathlib import Path
import numpy as np
import glfw
import moderngl

from src.config import AppConfig


def build_city_and_stars(rng: np.random.Generator) -> tuple[np.ndarray, np.ndarray]:
    """Build city silhouette + warm lit windows (pos2, col3) and stars (pos2, col3, size1, alpha1)."""
    city_verts = []
    bldg_col = [0.045, 0.072, 0.125]
    water_y = -0.68
    xs = np.linspace(-1.0, 1.0, 28, endpoint=False)
    for x in xs:
        w = float(rng.uniform(0.055, 0.11))
        h = float(rng.uniform(0.10, 0.42))
        x0, x1 = float(x), float(x + w)
        y0, y1 = water_y, water_y + h
        city_verts.extend([
            [x0, y0, *bldg_col], [x1, y0, *bldg_col], [x1, y1, *bldg_col],
            [x0, y0, *bldg_col], [x1, y1, *bldg_col], [x0, y1, *bldg_col],
        ])
        # Lit windows
        rows = int(h / 0.032)
        cols = max(1, int(w / 0.022))
        for r in range(1, rows):
            for c in range(cols):
                if rng.uniform(0.0, 1.0) < 0.36:
                    wx = x0 + 0.008 + c * 0.020
                    wy = y0 + 0.012 + r * 0.030
                    if wx + 0.008 < x1 and wy + 0.012 < y1:
                        wc = [1.0, 0.84, 0.48] if rng.uniform(0, 1) < 0.7 else [0.65, 0.88, 1.0]
                        city_verts.extend([
                            [wx, wy, *wc], [wx + 0.008, wy, *wc], [wx + 0.008, wy + 0.012, *wc],
                            [wx, wy, *wc], [wx + 0.008, wy + 0.012, *wc], [wx, wy + 0.012, *wc],
                        ])

    # Dark bay water band
    w0, w1 = [0.02, 0.04, 0.09], [0.01, 0.02, 0.05]
    city_verts.extend([
        [-1.0, -1.0, *w1], [1.0, -1.0, *w1], [1.0, water_y, *w0],
        [-1.0, -1.0, *w1], [1.0, water_y, *w0], [-1.0, water_y, *w0],
    ])

    stars = []
    for _ in range(180):
        stars.append([
            float(rng.uniform(-1.0, 1.0)),
            float(rng.uniform(water_y + 0.08, 0.98)),
            0.85, 0.90, 1.0,
            float(rng.uniform(1.8, 4.2)),
            float(rng.uniform(0.25, 0.75)),
        ])
    return np.asarray(city_verts, dtype=np.float32), np.asarray(stars, dtype=np.float32)


class FireworksRenderer:
    PALETTE = [
        (1.00, 0.82, 0.36),
        (1.00, 0.34, 0.48),
        (0.45, 0.92, 1.00),
        (0.84, 0.62, 1.00),
        (0.66, 0.98, 0.56),
        (1.00, 0.58, 0.25),
    ]

    def __init__(self, cfg: AppConfig, shader_dir: Path) -> None:
        self.cfg = cfg
        self.shader_dir = shader_dir
        self.rng = np.random.default_rng(cfg.seed)
        self.paused = False
        self.speed = 1.0
        self.rocket_timer = 0.0
        self.burst_idx = 0
        self.rockets: list[list[float]] = []  # [x, y, vx, vy, target_y, color_idx]
        self.pos = np.empty((0, 2), dtype=np.float32)
        self.prev_pos = np.empty((0, 2), dtype=np.float32)
        self.vel = np.empty((0, 2), dtype=np.float32)
        self.col = np.empty((0, 3), dtype=np.float32)
        self.life = np.empty((0,), dtype=np.float32)
        self.size = np.empty((0,), dtype=np.float32)

    def launch_rocket(self) -> None:
        rx = float(self.rng.uniform(-0.72, 0.72))
        vx = float(self.rng.uniform(-0.12, 0.12))
        vy = float(self.rng.uniform(1.05, 1.45))
        ty = float(self.rng.uniform(0.18, 0.74))
        c_idx = self.burst_idx % len(self.PALETTE)
        self.burst_idx += 1
        self.rockets.append([rx, -0.68, vx, vy, ty, float(c_idx)])

    def spawn_burst(self, cx: float, cy: float, color: tuple[float, float, float]) -> None:
        kind = self.burst_idx % 3
        n = 170 if kind != 1 else 200
        angles = self.rng.uniform(0.0, 2.0 * np.pi, n)
        if kind == 1:  # Double ring
            speeds = np.where(np.arange(n) % 2 == 0, 0.62, 0.34) + self.rng.normal(0.0, 0.03, n)
        else:
            speeds = self.rng.uniform(0.18, 0.88, n)

        new_pos = np.tile([cx, cy], (n, 1)).astype(np.float32)
        new_vel = np.column_stack([np.cos(angles) * speeds, np.sin(angles) * speeds]).astype(np.float32)
        c2 = self.PALETTE[(self.burst_idx + 2) % len(self.PALETTE)]
        new_col = np.where((np.arange(n) % 3 == 0)[:, None], np.array(c2), np.array(color)).astype(np.float32)
        new_life = np.ones(n, dtype=np.float32)
        new_size = self.rng.uniform(6.0, 14.0, n).astype(np.float32)

        self.pos = np.vstack([self.pos, new_pos]) if len(self.pos) else new_pos
        self.prev_pos = np.vstack([self.prev_pos, new_pos]) if len(self.prev_pos) else new_pos
        self.vel = np.vstack([self.vel, new_vel]) if len(self.vel) else new_vel
        self.col = np.vstack([self.col, new_col]) if len(self.col) else new_col
        self.life = np.concatenate([self.life, new_life]) if len(self.life) else new_life
        self.size = np.concatenate([self.size, new_size]) if len(self.size) else new_size

    def step(self, dt: float) -> None:
        self.rocket_timer += dt
        if self.rocket_timer >= 0.45:
            self.rocket_timer = 0.0
            self.launch_rocket()

        remaining_rockets = []
        trail_p, trail_c = [], []
        for r in self.rockets:
            r[0] += r[2] * dt
            r[1] += r[3] * dt
            r[3] -= 0.42 * dt
            trail_p.append([r[0], r[1]])
            trail_c.append([1.0, 0.90, 0.65])
            if r[1] >= r[4] or r[3] <= 0.15:
                self.spawn_burst(r[0], r[1], self.PALETTE[int(r[5])])
            else:
                remaining_rockets.append(r)
        self.rockets = remaining_rockets

        if trail_p:
            tp = np.asarray(trail_p, dtype=np.float32)
            tc = np.asarray(trail_c, dtype=np.float32)
            zv = np.zeros((len(tp), 2), dtype=np.float32)
            self.pos = np.vstack([self.pos, tp]) if len(self.pos) else tp
            self.prev_pos = np.vstack([self.prev_pos, tp]) if len(self.prev_pos) else tp
            self.vel = np.vstack([self.vel, zv]) if len(self.vel) else zv
            self.col = np.vstack([self.col, tc]) if len(self.col) else tc
            self.life = np.concatenate([self.life, np.full(len(tp), 0.45, dtype=np.float32)])
            self.size = np.concatenate([self.size, np.full(len(tp), 9.0, dtype=np.float32)])

        if len(self.pos) == 0:
            return
        self.prev_pos = self.pos.copy()
        self.pos += self.vel * dt
        self.vel[:, 1] -= 0.46 * dt
        self.vel *= (1.0 - 0.72 * dt)
        self.life -= 0.62 * dt
        alive = (self.life > 0.0) & (self.pos[:, 1] > -0.68)
        self.pos, self.prev_pos, self.vel, self.col, self.life, self.size = (
            self.pos[alive], self.prev_pos[alive], self.vel[alive], self.col[alive], self.life[alive], self.size[alive]
        )

    def run(self) -> int:
        if not glfw.init():
            raise RuntimeError("Failed to initialize GLFW.")
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)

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

        dyn_buf = ctx.buffer(reserve=16384 * 28)
        vao_fw = ctx.vertex_array(prog_pts, [(dyn_buf, "2f 3f 1f 1f", "aPos", "aColor", "aSize", "aAlpha")])
        self.launch_rocket()

        def draw_frame(fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            ctx.clear(0.016, 0.024, 0.058, 1.0)
            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
            vao_stars.render(moderngl.POINTS)
            vao_city.render(moderngl.TRIANGLES)

            if len(self.pos) > 0:
                # Sky sparks + reflected bay sparks
                sky_packed = np.column_stack([self.pos, self.col, self.size * self.life, self.life])
                refl_pos = np.column_stack([self.pos[:, 0], -0.68 - (self.pos[:, 1] + 0.68) * 0.28])
                refl_packed = np.column_stack([refl_pos, self.col * 0.65, self.size * self.life * 0.85, self.life * 0.35])
                packed = np.vstack([sky_packed, refl_packed]).astype(np.float32)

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
