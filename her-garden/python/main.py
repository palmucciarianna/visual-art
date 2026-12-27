"""True 3D navigable Her Garden: 3D rolling meadow, 400+ 3D flowers, 900+ grass blades, stars, fireflies."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np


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


def terrain_height(x: float, y: float) -> float:
    return float(0.45 * np.sin(x * 0.42) * np.cos(y * 0.42) + 0.18 * np.sin(x * 0.9 + y * 0.7))


def build_garden_geometry(seed: int = 22) -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Build 3D terrain, 3D flowers+grass (pos3, col3, sway1), 3D fireflies, and 3D stars."""
    rng = np.random.default_rng(seed)
    hill_verts = []
    n_grid = 56
    xs = np.linspace(-10.0, 10.0, n_grid)
    ys = np.linspace(-10.0, 10.0, n_grid)
    for i in range(n_grid - 1):
        for j in range(n_grid - 1):
            x0, x1 = float(xs[i]), float(xs[i + 1])
            y0, y1 = float(ys[j]), float(ys[j + 1])
            z00, z10 = terrain_height(x0, y0), terrain_height(x1, y0)
            z01, z11 = terrain_height(x0, y1), terrain_height(x1, y1)
            shade = 0.75 + 0.25 * (z00 + 0.6)
            col = (0.06 * shade, 0.20 * shade, 0.14 * shade)
            hill_verts.extend([
                [x0, y0, z00, *col, 0.0], [x1, y0, z10, *col, 0.0], [x1, y1, z11, *col, 0.0],
                [x0, y0, z00, *col, 0.0], [x1, y1, z11, *col, 0.0], [x0, y1, z01, *col, 0.0],
            ])

    flower_verts = []
    # 900 3D swaying grass blades
    for _ in range(900):
        gx, gy = float(rng.uniform(-8.5, 8.5)), float(rng.uniform(-8.5, 8.5))
        gz = terrain_height(gx, gy)
        gh = float(rng.uniform(0.18, 0.42))
        gw = 0.025
        a = float(rng.uniform(0.0, np.pi))
        dx, dy = gw * np.cos(a), gw * np.sin(a)
        flower_verts.extend([
            [gx - dx, gy - dy, gz, 0.10, 0.34, 0.18, 0.0],
            [gx + dx, gy + dy, gz, 0.10, 0.34, 0.18, 0.0],
            [gx, gy, gz + gh, 0.24, 0.56, 0.30, 1.0],
        ])

    # 400 3D blossoms
    palette = [
        (1.00, 0.44, 0.62),
        (0.98, 0.74, 0.84),
        (0.98, 0.86, 0.42),
        (0.76, 0.64, 1.00),
        (1.00, 0.98, 0.96),
    ]
    for idx in range(400):
        px, py = float(rng.uniform(-8.2, 8.2)), float(rng.uniform(-8.2, 8.2))
        pz = terrain_height(px, py)
        h = float(rng.uniform(0.32, 0.78))
        col = palette[idx % len(palette)]
        sw = 0.022
        flower_verts.extend([
            [px - sw, py, pz, 0.18, 0.46, 0.24, 0.0],
            [px + sw, py, pz, 0.18, 0.46, 0.24, 0.0],
            [px, py, pz + h, 0.28, 0.62, 0.34, 1.0],
        ])
        top_z = pz + h
        r = float(rng.uniform(0.09, 0.16))
        for k in range(6):
            a0 = k * (2.0 * np.pi / 6.0)
            a1 = a0 + (2.0 * np.pi / 6.0) * 0.72
            flower_verts.extend([
                [px, py, top_z, *col, 1.0],
                [px + r * np.cos(a0), py + r * np.sin(a0), top_z + 0.03, *col, 1.0],
                [px + r * np.cos(a1), py + r * np.sin(a1), top_z + 0.03, *col, 1.0],
            ])
        rc = r * 0.35
        for k in range(5):
            a0 = k * (2.0 * np.pi / 5.0)
            a1 = (k + 1) * (2.0 * np.pi / 5.0)
            flower_verts.extend([
                [px, py, top_z + 0.035, 1.0, 0.88, 0.38, 1.0],
                [px + rc * np.cos(a0), py + rc * np.sin(a0), top_z + 0.04, 1.0, 0.88, 0.38, 1.0],
                [px + rc * np.cos(a1), py + rc * np.sin(a1), top_z + 0.04, 1.0, 0.88, 0.38, 1.0],
            ])

    fireflies = []
    for _ in range(140):
        fx, fy = float(rng.uniform(-8.0, 8.0)), float(rng.uniform(-8.0, 8.0))
        fz = terrain_height(fx, fy) + float(rng.uniform(0.35, 2.2))
        fireflies.append([fx, fy, fz, float(rng.uniform(9.0, 20.0)), float(rng.uniform(0.0, 2.0 * np.pi))])

    stars = []
    for _ in range(300):
        ang = float(rng.uniform(0.0, 2.0 * np.pi))
        el = float(rng.uniform(0.08, np.pi * 0.48))
        rad = 26.0
        stars.append([
            rad * np.cos(el) * np.cos(ang),
            rad * np.cos(el) * np.sin(ang),
            rad * np.sin(el),
            float(rng.uniform(2.5, 5.5)),
            float(rng.uniform(0.0, 2.0 * np.pi)),
        ])

    return (
        np.asarray(hill_verts, dtype=np.float32),
        np.asarray(flower_verts, dtype=np.float32),
        np.asarray(fireflies, dtype=np.float32),
        np.asarray(stars, dtype=np.float32),
    )


def main() -> int:
    if not glfw.init():
        return 1
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
    glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
    glfw.window_hint(glfw.SAMPLES, 4)

    window = glfw.create_window(1100, 720, "Her Garden 3D — ModernGL (WASD + Mouse)", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

    sdir = Path(__file__).resolve().parent / "shaders"
    prog_g = ctx.program(
        vertex_shader=(sdir / "garden.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "garden.frag").read_text(encoding="utf-8"),
    )
    prog_f = ctx.program(
        vertex_shader=(sdir / "firefly.vert").read_text(encoding="utf-8"),
        fragment_shader=(sdir / "firefly.frag").read_text(encoding="utf-8"),
    )

    hills, flowers, flies, stars = build_garden_geometry()
    vao_h = ctx.vertex_array(prog_g, [(ctx.buffer(hills.tobytes()), "3f 3f 1f", "aPos", "aColor", "aSway")])
    vao_fl = ctx.vertex_array(prog_g, [(ctx.buffer(flowers.tobytes()), "3f 3f 1f", "aPos", "aColor", "aSway")])
    vao_ff = ctx.vertex_array(prog_f, [(ctx.buffer(flies.tobytes()), "3f 1f 1f", "aPos", "aSize", "aPhase")])
    vao_st = ctx.vertex_array(prog_f, [(ctx.buffer(stars.tobytes()), "3f 1f 1f", "aPos", "aSize", "aPhase")])

    st = {
        "time": 0.0, "paused": False,
        "pos": np.array([0.0, -4.2, 1.35], dtype=np.float64),
        "yaw": 90.0, "pitch": -6.0, "drag": False, "lx": 0.0, "ly": 0.0,
    }

    def on_key(_w, k, _s, act, _m):
        if act == glfw.PRESS and k == glfw.KEY_ESCAPE:
            glfw.set_window_should_close(window, True)
        elif act == glfw.PRESS and k == glfw.KEY_SPACE:
            st["paused"] = not st["paused"]
        elif act == glfw.PRESS and k == glfw.KEY_R:
            st["pos"] = np.array([0.0, -4.2, 1.35], dtype=np.float64)
            st["yaw"], st["pitch"] = 90.0, -6.0

    def on_btn(_w, b, a, _m):
        if b == glfw.MOUSE_BUTTON_LEFT:
            st["drag"] = a == glfw.PRESS
            st["lx"], st["ly"] = glfw.get_cursor_pos(window)

    def on_cur(_w, x, y):
        if not st["drag"]:
            return
        st["yaw"] -= (x - st["lx"]) * 0.25
        st["pitch"] = float(np.clip(st["pitch"] - (y - st["ly"]) * 0.25, -75.0, 75.0))
        st["lx"], st["ly"] = x, y

    def on_scroll(_w, _xo, yo):
        yaw_r = np.radians(st["yaw"])
        st["pos"] += np.array([np.cos(yaw_r), np.sin(yaw_r), 0.0]) * (yo * 0.45)

    glfw.set_key_callback(window, on_key)
    glfw.set_mouse_button_callback(window, on_btn)
    glfw.set_cursor_pos_callback(window, on_cur)
    glfw.set_scroll_callback(window, on_scroll)

    last = glfw.get_time()
    while not glfw.window_should_close(window):
        now = glfw.get_time()
        dt = min(now - last, 0.05)
        last = now
        if not st["paused"]:
            st["time"] += dt

        # Smooth WASD / Arrow camera flight in 3D space
        yr, pr = np.radians(st["yaw"]), np.radians(st["pitch"])
        fwd = np.array([np.cos(pr) * np.cos(yr), np.cos(pr) * np.sin(yr), np.sin(pr)])
        right = np.cross(fwd, np.array([0.0, 0.0, 1.0]))
        right /= np.maximum(np.linalg.norm(right), 1e-6)
        mv = 3.2 * dt
        if glfw.get_key(window, glfw.KEY_W) == glfw.PRESS or glfw.get_key(window, glfw.KEY_UP) == glfw.PRESS:
            st["pos"] += fwd * mv
        if glfw.get_key(window, glfw.KEY_S) == glfw.PRESS or glfw.get_key(window, glfw.KEY_DOWN) == glfw.PRESS:
            st["pos"] -= fwd * mv
        if glfw.get_key(window, glfw.KEY_D) == glfw.PRESS or glfw.get_key(window, glfw.KEY_RIGHT) == glfw.PRESS:
            st["pos"] += right * mv
        if glfw.get_key(window, glfw.KEY_A) == glfw.PRESS or glfw.get_key(window, glfw.KEY_LEFT) == glfw.PRESS:
            st["pos"] -= right * mv
        if glfw.get_key(window, glfw.KEY_E) == glfw.PRESS:
            st["pos"][2] += mv
        if glfw.get_key(window, glfw.KEY_Q) == glfw.PRESS:
            st["pos"][2] = max(0.35, st["pos"][2] - mv)

        fb_w, fb_h = glfw.get_framebuffer_size(window)
        ctx.viewport = (0, 0, fb_w, fb_h)
        daylight = float((np.cos(2.0 * np.pi * (st["time"] / 18.0)) + 1.0) * 0.5)
        ctx.clear(0.020 + 0.18 * daylight, 0.032 + 0.36 * daylight, 0.10 + 0.44 * daylight, 1.0)

        view = look_at(st["pos"], st["pos"] + fwd, np.array([0.0, 0.0, 1.0]))
        proj = perspective(50.0, fb_w / max(fb_h, 1), 0.1, 60.0)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
        prog_f["uView"].write(view.T.tobytes())
        prog_f["uProj"].write(proj.T.tobytes())
        prog_f["uTime"].value = st["time"] * 0.4
        prog_f["uNight"].value = max(0.0, 1.0 - daylight * 1.3)
        vao_st.render(moderngl.POINTS)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
        prog_g["uView"].write(view.T.tobytes())
        prog_g["uProj"].write(proj.T.tobytes())
        prog_g["uTime"].value = st["time"]
        vao_h.render(moderngl.TRIANGLES)
        vao_fl.render(moderngl.TRIANGLES)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
        prog_f["uTime"].value = st["time"]
        prog_f["uNight"].value = 1.0 - daylight * 0.80
        vao_ff.render(moderngl.POINTS)

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
