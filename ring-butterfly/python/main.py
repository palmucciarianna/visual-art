"""Ring / Butterfly morphing particle system (ModernGL + GLFW)."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np


def smoothstep(x: float) -> float:
    t = float(np.clip(x, 0.0, 1.0))
    return t * t * (3.0 - 2.0 * t)


def build_morph_particles(n: int = 1600, seed: int = 4) -> tuple[np.ndarray, np.ndarray]:
    """Build ring<->butterfly morph particles and background stardust."""
    rng = np.random.default_rng(seed)
    T = np.linspace(0.0, 12.0 * np.pi, n)
    r = np.exp(np.cos(T)) - 2.0 * np.cos(4.0 * T) + np.sin(T / 12.0) ** 5
    bx = r * np.cos(T) * 0.36
    by = r * np.sin(T) * 0.36

    A = np.linspace(0.0, 2.0 * np.pi, n, endpoint=False)
    rx = 1.15 * np.cos(A)
    ry = 1.15 * np.sin(A)

    q = np.linspace(0.0, 1.0, n)
    # Cyan -> Violet -> Magenta gradient
    col = np.column_stack([
        0.20 + 0.80 * q,
        0.92 - 0.55 * q,
        1.00 - 0.10 * q,
    ])
    size = rng.uniform(5.0, 13.0, n)
    phase = rng.uniform(0.0, 2.0 * np.pi, n)
    particles = np.column_stack([rx, ry, bx, by, col, size, phase]).astype(np.float32)

    s_pos = rng.uniform(-1.7, 1.7, (140, 2))
    s_col = np.tile([0.72, 0.87, 1.0], (140, 1))
    s_sz = rng.uniform(2.0, 5.0, (140, 1))
    s_ph = rng.uniform(0.0, 2.0 * np.pi, (140, 1))
    stars = np.column_stack([s_pos, s_pos, s_col, s_sz, s_ph]).astype(np.float32)
    return particles, stars


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)

    window = glfw.create_window(960, 960, "Ring / Butterfly — ModernGL", None, None)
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
    vao_pts = ctx.vertex_array(prog, [(ctx.buffer(pts.tobytes()), "2f 2f 3f 1f 1f", "aRingPos", "aButterflyPos", "aColor", "aSize", "aPhase")])
    vao_stars = ctx.vertex_array(prog, [(ctx.buffer(stars.tobytes()), "2f 2f 3f 1f 1f", "aRingPos", "aButterflyPos", "aColor", "aSize", "aPhase")])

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
        elif k in (glfw.KEY_UP, glfw.KEY_RIGHT):
            st["speed"] = min(4.0, st["speed"] + 0.2)
        elif k in (glfw.KEY_DOWN, glfw.KEY_LEFT):
            st["speed"] = max(0.2, st["speed"] - 0.2)

    glfw.set_key_callback(window, on_key)
    last = glfw.get_time()
    while not glfw.window_should_close(window):
        now = glfw.get_time()
        dt = now - last
        last = now
        if not st["paused"]:
            st["time"] += dt * st["speed"]

        fb_w, fb_h = glfw.get_framebuffer_size(window)
        ctx.viewport = (0, 0, fb_w, fb_h)
        ctx.clear(0.020, 0.027, 0.067, 1.0)  # #050711

        p = (st["time"] % 10.0) / 10.0
        blend = smoothstep((p - 0.12) / 0.28) if p < 0.5 else 1.0 - smoothstep((p - 0.62) / 0.28)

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
