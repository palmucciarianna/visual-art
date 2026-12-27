"""Upgraded 3D Ring / Butterfly morphing particle system (ModernGL + GLFW)."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np


def smoothstep(x: float) -> float:
    t = float(np.clip(x, 0.0, 1.0))
    return t * t * (3.0 - 2.0 * t)


def perspective(fov_deg: float, aspect: float, near: float, far: float) -> np.ndarray:
    f = 1.0 / np.tan(np.radians(fov_deg) * 0.5)
    m = np.zeros((4, 4), dtype=np.float32)
    m[0, 0] = f / max(aspect, 1e-4)
    m[1, 1] = f
    m[2, 2] = (far + near) / (near - far)
    m[2, 3] = (2.0 * far * near) / (near - far)
    m[3, 2] = -1.0
    return m


def look_at(eye: np.ndarray, target: np.ndarray, up: np.ndarray) -> np.ndarray:
    f = target - eye
    f /= np.maximum(np.linalg.norm(f), 1e-8)
    s = np.cross(f, up)
    s /= np.maximum(np.linalg.norm(s), 1e-8)
    u = np.cross(s, f)
    m = np.eye(4, dtype=np.float32)
    m[0, :3] = s
    m[1, :3] = u
    m[2, :3] = -f
    m[0, 3] = -float(np.dot(s, eye))
    m[1, 3] = -float(np.dot(u, eye))
    m[2, 3] = float(np.dot(f, eye))
    return m


def build_morph_particles(n: int = 4500, seed: int = 4) -> tuple[np.ndarray, np.ndarray]:
    """Build 3D ring<->butterfly morph particles (N, 11) and stardust."""
    rng = np.random.default_rng(seed)
    T = np.linspace(0.0, 12.0 * np.pi, n)
    r = np.exp(np.cos(T)) - 2.0 * np.cos(4.0 * T) + np.sin(T / 12.0) ** 5
    # Fill interior wing veins slightly for richer volume
    fill = rng.uniform(0.65, 1.04, n)
    bx = r * np.sin(T) * 0.38 * fill
    by = r * np.cos(T) * 0.38 * fill
    bz = rng.normal(0.0, 0.03, n)

    A = np.linspace(0.0, 2.0 * np.pi, n, endpoint=False)
    ring_r = np.where(np.arange(n) % 3 == 0, 0.88, 1.24) + rng.normal(0.0, 0.035, n)
    rx = ring_r * np.cos(A)
    ry = ring_r * np.sin(A)
    rz = rng.normal(0.0, 0.04, n)

    q = np.linspace(0.0, 1.0, n)
    col = np.column_stack([
        0.18 + 0.82 * q,
        0.88 - 0.52 * q,
        1.00 - 0.08 * q,
    ])
    size = rng.uniform(4.5, 11.5, n)
    phase = rng.uniform(0.0, 2.0 * np.pi, n)
    particles = np.column_stack([rx, ry, rz, bx, by, bz, col, size, phase]).astype(np.float32)

    s_pos = rng.uniform(-3.0, 3.0, (220, 3))
    s_col = np.tile([0.72, 0.87, 1.0], (220, 1))
    s_sz = rng.uniform(2.0, 5.0, (220, 1))
    s_ph = rng.uniform(0.0, 2.0 * np.pi, (220, 1))
    stars = np.column_stack([s_pos, s_pos, s_col, s_sz, s_ph]).astype(np.float32)
    return particles, stars


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)

    window = glfw.create_window(960, 960, "Ring / Butterfly — ModernGL 3D", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)
    ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE

    sdir = Path(__file__).resolve().parent / "shaders"
    prog = ctx.program(
        vertex_shader=(sdir / "morph.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "morph.frag").read_text(encoding="utf-8"),
    )

    pts, stars = build_morph_particles()
    vao_pts = ctx.vertex_array(prog, [(ctx.buffer(pts.tobytes()), "3f 3f 3f 1f 1f", "aRingPos", "aButterflyPos", "aColor", "aSize", "aPhase")])
    vao_stars = ctx.vertex_array(prog, [(ctx.buffer(stars.tobytes()), "3f 3f 3f 1f 1f", "aRingPos", "aButterflyPos", "aColor", "aSize", "aPhase")])

    st = {"time": 0.0, "speed": 1.0, "paused": False, "yaw": -90.0, "pitch": 18.0, "dist": 4.2, "drag": False, "lx": 0.0, "ly": 0.0}

    def on_key(_w, k, _s, act, _m):
        if act not in (glfw.PRESS, glfw.REPEAT):
            return
        if k == glfw.KEY_ESCAPE:
            glfw.set_window_should_close(window, True)
        elif k == glfw.KEY_SPACE and act == glfw.PRESS:
            st["paused"] = not st["paused"]
        elif k == glfw.KEY_R and act == glfw.PRESS:
            st["time"] = 0.0
        elif k in (glfw.KEY_UP, glfw.KEY_RIGHT):
            st["speed"] = min(4.0, st["speed"] + 0.2)
        elif k in (glfw.KEY_DOWN, glfw.KEY_LEFT):
            st["speed"] = max(0.2, st["speed"] - 0.2)
        elif k in (glfw.KEY_EQUAL, glfw.KEY_KP_ADD, glfw.KEY_W):
            st["dist"] = float(np.clip(st["dist"] - 0.4, 1.8, 12.0))
        elif k in (glfw.KEY_MINUS, glfw.KEY_KP_SUBTRACT, glfw.KEY_S):
            st["dist"] = float(np.clip(st["dist"] + 0.4, 1.8, 12.0))

    def on_btn(_w, b, a, _m):
        if b == glfw.MOUSE_BUTTON_LEFT:
            st["drag"] = a == glfw.PRESS
            st["lx"], st["ly"] = glfw.get_cursor_pos(window)

    def on_cur(_w, x, y):
        if not st["drag"]:
            return
        st["yaw"] -= (x - st["lx"]) * 0.35
        st["pitch"] = float(np.clip(st["pitch"] + (y - st["ly"]) * 0.35, -75.0, 75.0))
        st["lx"], st["ly"] = x, y

    def on_scroll(_w, _xo, yo):
        st["dist"] = float(np.clip(st["dist"] - yo * 0.5, 1.8, 12.0))

    glfw.set_key_callback(window, on_key)
    glfw.set_mouse_button_callback(window, on_btn)
    glfw.set_cursor_pos_callback(window, on_cur)
    glfw.set_scroll_callback(window, on_scroll)

    last = glfw.get_time()
    while not glfw.window_should_close(window):
        now = glfw.get_time()
        dt = now - last
        last = now
        if not st["paused"]:
            st["time"] += dt * st["speed"]

        fb_w, fb_h = glfw.get_framebuffer_size(window)
        ctx.viewport = (0, 0, fb_w, fb_h)
        ctx.clear(0.016, 0.022, 0.055, 1.0)

        az = np.radians(st["yaw"])
        el = np.radians(st["pitch"])
        target = np.array([0.0, 0.0, 0.0], dtype=np.float64)
        eye = np.array([st["dist"] * np.cos(el) * np.cos(az), st["dist"] * np.cos(el) * np.sin(az), st["dist"] * np.sin(el)])
        view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
        proj = perspective(44.0, fb_w / max(fb_h, 1), 0.1, 30.0)

        p = (st["time"] % 10.0) / 10.0
        blend = smoothstep((p - 0.12) / 0.28) if p < 0.5 else 1.0 - smoothstep((p - 0.62) / 0.28)

        prog["uView"].write(view.T.tobytes())
        prog["uProj"].write(proj.T.tobytes())
        prog["uTime"].value = st["time"]
        prog["uBlend"].value = 0.0
        vao_stars.render(moderngl.POINTS)
        prog["uBlend"].value = blend
        vao_pts.render(moderngl.POINTS)

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
