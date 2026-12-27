"""ModernGL + GLFW real-time 3D blooming Rose with floating embers."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np

from src.geometry import build_embers, build_rose_mesh, look_at, perspective


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
    glfw.window_hint(glfw.SAMPLES, 4)

    window = glfw.create_window(960, 960, "Rose — ModernGL 3D", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

    sdir = Path(__file__).resolve().parent / "shaders"
    prog = ctx.program(
        vertex_shader=(sdir / "rose.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "rose.frag").read_text(encoding="utf-8"),
    )
    prog_emb = ctx.program(
        vertex_shader=(sdir / "ember.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "ember.frag").read_text(encoding="utf-8"),
    )
    rv, ri = build_rose_mesh()
    vao = ctx.vertex_array(prog, [(ctx.buffer(rv.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aBloomDelay")], ctx.buffer(ri.tobytes()))
    emb = build_embers()
    vao_emb = ctx.vertex_array(prog_emb, [(ctx.buffer(emb.tobytes()), "3f 1f", "aPos", "aPhase")])

    state = {"yaw": 35.0, "pitch": 24.0, "dist": 3.1, "speed": 1.0, "time": 0.0, "paused": False, "drag": False, "lx": 0.0, "ly": 0.0}

    def on_key(_w, k, _s, act, _m):
        if act not in (glfw.PRESS, glfw.REPEAT):
            return
        if k == glfw.KEY_ESCAPE:
            glfw.set_window_should_close(window, True)
        elif k == glfw.KEY_SPACE and act == glfw.PRESS:
            state["paused"] = not state["paused"]
        elif k == glfw.KEY_R and act == glfw.PRESS:
            state["time"] = 0.0
        elif k in (glfw.KEY_UP, glfw.KEY_RIGHT):
            state["speed"] = min(4.0, state["speed"] + 0.2)
        elif k in (glfw.KEY_DOWN, glfw.KEY_LEFT):
            state["speed"] = max(0.1, state["speed"] - 0.2)
        elif k in (glfw.KEY_EQUAL, glfw.KEY_KP_ADD, glfw.KEY_W):
            state["dist"] = float(np.clip(state["dist"] - 0.35, 1.4, 10.0))
        elif k in (glfw.KEY_MINUS, glfw.KEY_KP_SUBTRACT, glfw.KEY_S):
            state["dist"] = float(np.clip(state["dist"] + 0.35, 1.4, 10.0))

    def on_btn(_w, b, a, _m):
        if b == glfw.MOUSE_BUTTON_LEFT:
            state["drag"] = a == glfw.PRESS
            state["lx"], state["ly"] = glfw.get_cursor_pos(window)

    def on_cur(_w, x, y):
        if not state["drag"]:
            return
        state["yaw"] -= (x - state["lx"]) * 0.35
        state["pitch"] = float(np.clip(state["pitch"] + (y - state["ly"]) * 0.35, -60.0, 80.0))
        state["lx"], state["ly"] = x, y

    def on_scroll(_w, _xo, yo):
        state["dist"] = float(np.clip(state["dist"] - yo * 0.5, 1.4, 10.0))

    glfw.set_key_callback(window, on_key)
    glfw.set_mouse_button_callback(window, on_btn)
    glfw.set_cursor_pos_callback(window, on_cur)
    glfw.set_scroll_callback(window, on_scroll)

    last = glfw.get_time()
    while not glfw.window_should_close(window):
        now = glfw.get_time()
        dt = now - last
        last = now
        if not state["paused"]:
            state["time"] += dt * state["speed"]

        fb_w, fb_h = glfw.get_framebuffer_size(window)
        ctx.viewport = (0, 0, fb_w, fb_h)
        ctx.clear(0.035, 0.020, 0.030, 1.0)

        az = np.radians(state["yaw"] + state["time"] * 12.0)
        el = np.radians(state["pitch"])
        target = np.array([0.0, 0.0, 0.12], dtype=np.float64)
        eye = target + np.array([
            state["dist"] * np.cos(el) * np.cos(az),
            state["dist"] * np.cos(el) * np.sin(az),
            state["dist"] * np.sin(el),
        ])
        view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
        proj = perspective(42.0, fb_w / max(fb_h, 1), 0.1, 30.0)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
        prog["uView"].write(view.T.tobytes())
        prog["uProj"].write(proj.T.tobytes())
        prog["uCameraPos"].write(eye.astype(np.float32).tobytes())
        prog["uBloom"].value = float(np.clip(state["time"] / 5.5, 0.0, 1.0))
        prog["uTime"].value = state["time"]
        vao.render()

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
        prog_emb["uView"].write(view.T.tobytes())
        prog_emb["uProj"].write(proj.T.tobytes())
        prog_emb["uTime"].value = state["time"]
        vao_emb.render(moderngl.POINTS)

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
