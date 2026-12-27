"""Upgraded Her Garden: starry night/day cycle, moon, 4-layer hills, grass, 280+ blossoms, fireflies."""

from pathlib import Path
import sys
import glfw
import moderngl
import numpy as np


def build_garden_geometry(seed: int = 22) -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Build hills, flowers+grass (pos2, col3, sway1), fireflies (pos2, size1, phase1), and stars (pos2, size1, phase1)."""
    rng = np.random.default_rng(seed)
    hill_verts = []
    xs = np.linspace(0.0, 1.0, 200)
    layers = [
        (0.32, 0.08, 0.5, (0.16, 0.30, 0.32)),
        (0.24, 0.07, 1.8, (0.12, 0.26, 0.26)),
        (0.17, 0.05, 3.2, (0.08, 0.20, 0.21)),
        (0.10, 0.04, 4.6, (0.05, 0.14, 0.17)),
    ]
    for base, amp, phase, col in layers:
        ys = base + amp * np.sin(2.0 * np.pi * xs * 1.3 + phase) + 0.025 * np.sin(2.0 * np.pi * xs * 3.0 + phase)
        for i in range(len(xs) - 1):
            x0, x1 = float(xs[i]), float(xs[i + 1])
            y0, y1 = float(ys[i]), float(ys[i + 1])
            hill_verts.extend([
                [x0, 0.0, *col, 0.0], [x1, 0.0, *col, 0.0], [x1, y1, *col, 0.0],
                [x0, 0.0, *col, 0.0], [x1, y1, *col, 0.0], [x0, y0, *col, 0.0],
            ])

    flower_verts = []
    # Swaying grass blades
    grass_col = (0.16, 0.42, 0.26)
    for _ in range(360):
        gx = float(rng.uniform(0.0, 1.0))
        gy = float(rng.uniform(0.0, 0.28))
        gh = float(rng.uniform(0.03, 0.09))
        gw = 0.0020
        flower_verts.extend([
            [gx - gw, gy, *grass_col, 0.0],
            [gx + gw, gy, *grass_col, 0.0],
            [gx + rng.uniform(-0.006, 0.006), gy + gh, 0.26, 0.58, 0.34, 1.0],
        ])

    # 280 multi-petal blossoms with golden centers
    stem_col = (0.24, 0.52, 0.32)
    palette = [
        (1.00, 0.44, 0.62),
        (0.98, 0.74, 0.84),
        (0.98, 0.86, 0.42),
        (0.76, 0.64, 1.00),
        (1.00, 0.98, 0.96),
    ]
    for idx in range(280):
        px = float(rng.uniform(0.015, 0.985))
        py = float(rng.uniform(0.03, 0.35))
        h = float(rng.uniform(0.05, 0.20))
        col = palette[idx % len(palette)]
        w = 0.0020
        flower_verts.extend([
            [px - w, py, *stem_col, 0.0], [px + w, py, *stem_col, 0.0], [px + w, py + h, *stem_col, 1.0],
            [px - w, py, *stem_col, 0.0], [px + w, py + h, *stem_col, 1.0], [px - w, py + h, *stem_col, 1.0],
        ])
        top_y = py + h
        depth_scale = 0.65 + 0.55 * (1.0 - py / 0.36)
        r = 0.013 * depth_scale
        for k in range(6):
            a0 = k * (2.0 * np.pi / 6.0)
            a1 = a0 + (2.0 * np.pi / 6.0) * 0.72
            flower_verts.extend([
                [px, top_y, *col, 1.0],
                [px + r * np.cos(a0), top_y + r * 1.45 * np.sin(a0), *col, 1.0],
                [px + r * np.cos(a1), top_y + r * 1.45 * np.sin(a1), *col, 1.0],
            ])
        # Golden flower center
        rc = r * 0.38
        for k in range(5):
            a0 = k * (2.0 * np.pi / 5.0)
            a1 = (k + 1) * (2.0 * np.pi / 5.0)
            flower_verts.extend([
                [px, top_y, 1.0, 0.88, 0.38, 1.0],
                [px + rc * np.cos(a0), top_y + rc * 1.45 * np.sin(a0), 1.0, 0.88, 0.38, 1.0],
                [px + rc * np.cos(a1), top_y + rc * 1.45 * np.sin(a1), 1.0, 0.88, 0.38, 1.0],
            ])

    fireflies = []
    for _ in range(75):
        fireflies.append([
            float(rng.uniform(0.03, 0.97)),
            float(rng.uniform(0.10, 0.86)),
            float(rng.uniform(10.0, 22.0)),
            float(rng.uniform(0.0, 2.0 * np.pi)),
        ])

    stars = []
    for _ in range(160):
        stars.append([
            float(rng.uniform(0.0, 1.0)),
            float(rng.uniform(0.35, 0.98)),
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

    window = glfw.create_window(1100, 680, "Her Garden — ModernGL", None, None)
    if not window:
        glfw.terminate()
        return 1
    glfw.make_context_current(window)
    glfw.swap_interval(1)
    ctx = moderngl.create_context()
    ctx.enable(moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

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
    vao_h = ctx.vertex_array(prog_g, [(ctx.buffer(hills.tobytes()), "2f 3f 1f", "aPos", "aColor", "aSway")])
    vao_fl = ctx.vertex_array(prog_g, [(ctx.buffer(flowers.tobytes()), "2f 3f 1f", "aPos", "aColor", "aSway")])
    vao_ff = ctx.vertex_array(prog_f, [(ctx.buffer(flies.tobytes()), "2f 1f 1f", "aPos", "aSize", "aPhase")])
    vao_st = ctx.vertex_array(prog_f, [(ctx.buffer(stars.tobytes()), "2f 1f 1f", "aPos", "aSize", "aPhase")])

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
        daylight = float((np.cos(2.0 * np.pi * (st["time"] / 16.0)) + 1.0) * 0.5)
        ctx.clear(0.020 + 0.18 * daylight, 0.032 + 0.36 * daylight, 0.10 + 0.44 * daylight, 1.0)

        # Stars at night
        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
        prog_f["uTime"].value = st["time"] * 0.4
        prog_f["uNight"].value = max(0.0, 1.0 - daylight * 1.3)
        vao_st.render(moderngl.POINTS)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
        prog_g["uTime"].value = st["time"]
        vao_h.render(moderngl.TRIANGLES)
        vao_fl.render(moderngl.TRIANGLES)

        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
        prog_f["uTime"].value = st["time"]
        prog_f["uNight"].value = 1.0 - daylight * 0.85
        vao_ff.render(moderngl.POINTS)

        glfw.swap_buffers(window)
        glfw.poll_events()

    glfw.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
