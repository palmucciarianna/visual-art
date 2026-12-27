"""ModernGL + GLFW real-time New Year 2027 stippled landscape with fireworks."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np

from src.scene import build_newyear_stippled_scene


class FireworksOverlay:
    PALETTE = [(1.0, 0.82, 0.40), (1.0, 0.36, 0.45), (0.61, 0.96, 1.0), (0.80, 0.71, 0.86)]

    def __init__(self, seed: int = 2027) -> None:
        self.rng = np.random.default_rng(seed)
        self.pos = np.empty((0, 2), dtype=np.float32)
        self.vel = np.empty((0, 2), dtype=np.float32)
        self.col = np.empty((0, 3), dtype=np.float32)
        self.life = np.empty((0,), dtype=np.float32)
        self.timer = 0.0
        self.idx = 0

    def spawn(self) -> None:
        cx, cy = float(self.rng.uniform(-0.75, 0.75)), float(self.rng.uniform(0.15, 0.75))
        c = self.PALETTE[self.idx % len(self.PALETTE)]
        self.idx += 1
        n = 110
        a = self.rng.uniform(0.0, 2.0 * np.pi, n)
        sp = self.rng.uniform(0.15, 0.55, n)
        np_p = np.tile([cx, cy], (n, 1)).astype(np.float32)
        np_v = np.column_stack([np.cos(a) * sp, np.sin(a) * sp]).astype(np.float32)
        np_c = np.tile(c, (n, 1)).astype(np.float32)
        np_l = np.ones(n, dtype=np.float32)
        self.pos = np.vstack([self.pos, np_p]) if len(self.pos) else np_p
        self.vel = np.vstack([self.vel, np_v]) if len(self.vel) else np_v
        self.col = np.vstack([self.col, np_c]) if len(self.col) else np_c
        self.life = np.concatenate([self.life, np_l]) if len(self.life) else np_l

    def step(self, dt: float) -> None:
        self.timer += dt
        if self.timer >= 0.9:
            self.timer = 0.0
            self.spawn()
        if len(self.pos) == 0:
            return
        self.pos += self.vel * dt
        self.vel[:, 1] -= 0.35 * dt
        self.life -= 0.65 * dt
        alive = (self.life > 0.0) & (self.pos[:, 1] > -0.22)
        self.pos, self.vel, self.col, self.life = self.pos[alive], self.vel[alive], self.col[alive], self.life[alive]


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)

    window = glfw.create_window(1200, 760, "New Year 2027 — ModernGL", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

    sdir = Path(__file__).resolve().parent / "shaders"
    prog = ctx.program(
        vertex_shader=(sdir / "ny.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "ny.frag").read_text(encoding="utf-8"),
    )

    scene_pts = build_newyear_stippled_scene()
    vao_scene = ctx.vertex_array(prog, [(ctx.buffer(scene_pts.tobytes()), "2f 3f 1f 1f 1f", "aPos", "aColor", "aSize", "aKind", "aPhase")])
    fw_buf = ctx.buffer(reserve=4096 * 32)
    vao_fw = ctx.vertex_array(prog, [(fw_buf, "2f 3f 1f 1f 1f", "aPos", "aColor", "aSize", "aKind", "aPhase")])
    fw = FireworksOverlay()
    fw.spawn()

    st = {"time": 0.0, "speed": 1.0, "paused": False}

    def on_key(_w, k, _s, act, _m):
        if act not in (glfw.PRESS, glfw.REPEAT):
            return
        if k == glfw.KEY_ESCAPE:
            glfw.set_window_should_close(window, True)
        elif k == glfw.KEY_SPACE and act == glfw.PRESS:
            st["paused"] = not st["paused"]
        elif k == glfw.KEY_R and act == glfw.PRESS:
            st["time"] = 0.0
            fw.spawn()
        elif k in (glfw.KEY_UP, glfw.KEY_RIGHT):
            st["speed"] = min(3.0, st["speed"] + 0.2)
        elif k in (glfw.KEY_DOWN, glfw.KEY_LEFT):
            st["speed"] = max(0.2, st["speed"] - 0.2)

    glfw.set_key_callback(window, on_key)
    last = glfw.get_time()
    while not glfw.window_should_close(window):
        now = glfw.get_time()
        dt = min(now - last, 0.05)
        last = now
        if not st["paused"]:
            st["time"] += dt * st["speed"]
            fw.step(dt * st["speed"])

        fb_w, fb_h = glfw.get_framebuffer_size(window)
        ctx.viewport = (0, 0, fb_w, fb_h)
        ctx.clear(0.067, 0.047, 0.165, 1.0)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
        prog["uTime"].value = st["time"]
        vao_scene.render(moderngl.POINTS)

        if len(fw.pos) > 0:
            packed = np.column_stack([
                fw.pos, fw.col, 8.0 * fw.life, np.zeros(len(fw.pos)), np.zeros(len(fw.pos)),
            ]).astype(np.float32)
            fw_buf.write(packed.tobytes())
            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
            vao_fw.render(moderngl.POINTS, vertices=len(packed))

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
