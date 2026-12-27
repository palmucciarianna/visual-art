"""ModernGL + GLFW real-time 3D Botanical Bouquet renderer."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np

from src.geometry import build_botanical_bouquet, look_at, perspective


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
    glfw.window_hint(glfw.SAMPLES, 4)

    window = glfw.create_window(960, 1080, "The Digital Bouquet — ModernGL 3D", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)
    ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA

    sdir = Path(__file__).resolve().parent / "shaders"
    prog = ctx.program(
        vertex_shader=(sdir / "botanical.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "botanical.frag").read_text(encoding="utf-8"),
    )
    pts = build_botanical_bouquet(15, 42)
    vao = ctx.vertex_array(prog, [(ctx.buffer(pts.tobytes()), "3f 3f 1f 1f 1f 1f", "aPos", "aColor", "aSize", "aBirth", "aKind", "aPhase")])

    st = {"yaw": -45.0, "pitch": 18.0, "dist": 4.8, "speed": 1.0, "time": 0.0, "paused": False, "drag": False, "lx": 0.0, "ly": 0.0}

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
        st["pitch"] = float(np.clip(st["pitch"] + (y - st["ly"]) * 0.35, -10.0, 80.0))
        st["lx"], st["ly"] = x, y

    def on_scroll(_w, _xo, yo):
        st["dist"] = float(np.clip(st["dist"] - yo * 0.55, 1.8, 12.0))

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
        ctx.clear(0.055, 0.024, 0.035, 1.0)  # Deep burgundy-black

        az = np.radians(st["yaw"] + st["time"] * 4.0)
        el = np.radians(st["pitch"])
        target = np.array([0.0, 0.0, 1.35], dtype=np.float64)
        eye = target + np.array([
            st["dist"] * np.cos(el) * np.cos(az),
            st["dist"] * np.cos(el) * np.sin(az),
            st["dist"] * np.sin(el),
        ])
        view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
        proj = perspective(44.0, fb_w / max(fb_h, 1), 0.1, 40.0)

        prog["uView"].write(view.T.tobytes())
        prog["uProj"].write(proj.T.tobytes())
        prog["uTime"].value = st["time"]
        prog["uProgress"].value = float(np.clip(st["time"] / 8.5, 0.0, 1.0))
        vao.render(moderngl.POINTS)

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
