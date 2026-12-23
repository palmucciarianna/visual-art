"""ModernGL + GLFW real-time renderer for Ice Flower."""

from pathlib import Path
import shutil
import subprocess

import glfw
import moderngl
import numpy as np

from src.config import AppConfig
from src.geometry import (
    build_crystal_petals,
    build_ice_core_and_stars,
    build_ice_cracks,
    look_at,
    perspective,
)


class IceFlowerRenderer:
    def __init__(self, cfg: AppConfig, shader_dir: Path) -> None:
        self.cfg = cfg
        self.shader_dir = shader_dir
        self.paused = False
        self.speed = 1.0
        self.time_acc = 0.0
        self.yaw = -35.0
        self.pitch = 58.0
        self.distance = 3.8
        self.dragging = False
        self.last_mouse = (0.0, 0.0)

    def _prog(self, ctx: moderngl.Context, v: str, f: str) -> moderngl.Program:
        return ctx.program(
            vertex_shader=(self.shader_dir / v).read_text(encoding="utf-8"),
            fragment_shader=(self.shader_dir / f).read_text(encoding="utf-8"),
        )

    def run(self) -> int:
        if not glfw.init():
            raise RuntimeError("Failed to initialize GLFW.")
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
        glfw.window_hint(glfw.SAMPLES, 4)
        if self.cfg.export_mp4:
            glfw.window_hint(glfw.VISIBLE, False)

        window = glfw.create_window(self.cfg.width, self.cfg.height, "Ice Flower — ModernGL", None, None)
        if not window:
            glfw.terminate()
            raise RuntimeError("Failed to create OpenGL 4.1 window.")

        glfw.make_context_current(window)
        glfw.swap_interval(1)
        ctx = moderngl.create_context()
        ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)
        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA

        prog_crys = self._prog(ctx, "crystal.vert", "crystal.frag")
        prog_simp = self._prog(ctx, "simple.vert", "simple.frag")

        rng = np.random.default_rng(self.cfg.seed)
        pv, pi = build_crystal_petals(self.cfg.petal_count)
        vao_petals = ctx.vertex_array(
            prog_crys,
            [(ctx.buffer(pv.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aRadial")],
            ctx.buffer(pi.tobytes()),
        )

        cv, ci, stars = build_ice_core_and_stars(self.cfg.star_count, rng)
        vao_core = ctx.vertex_array(
            prog_crys,
            [(ctx.buffer(cv.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aRadial")],
            ctx.buffer(ci.tobytes()),
        )
        vao_stars = ctx.vertex_array(prog_simp, [(ctx.buffer(stars.tobytes()), "3f 3f", "aPos", "aColor")])
        cracks = build_ice_cracks(self.cfg.crack_count, rng)
        vao_cracks = ctx.vertex_array(prog_simp, [(ctx.buffer(cracks.tobytes()), "3f 3f", "aPos", "aColor")])

        def draw_frame(sim_t: float, fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            ctx.clear(0.027, 0.075, 0.129, 1.0)  # #071321

            az = np.radians(self.yaw + sim_t * 6.0)
            el = np.radians(np.clip(self.pitch, 10.0, 88.0))
            target = np.array([0.0, 0.0, 0.05], dtype=np.float64)
            eye = target + np.array([
                self.distance * np.cos(el) * np.cos(az),
                self.distance * np.cos(el) * np.sin(az),
                self.distance * np.sin(el),
            ])
            view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
            proj = perspective(45.0, fb_w / max(fb_h, 1), 0.1, 40.0)

            prog_simp["uView"].write(view.T.tobytes())
            prog_simp["uProj"].write(proj.T.tobytes())
            prog_simp["uPointSize"].value = 3.5
            prog_simp["uAlpha"].value = 0.28
            vao_cracks.render(moderngl.LINES)
            prog_simp["uAlpha"].value = 0.65
            vao_stars.render(moderngl.POINTS)

            grow = float(np.clip((sim_t % self.cfg.duration) / (self.cfg.duration * 0.45), 0.0, 1.0))
            pulse = float(1.0 + 0.04 * np.sin(sim_t * 3.0))

            prog_crys["uView"].write(view.T.tobytes())
            prog_crys["uProj"].write(proj.T.tobytes())
            prog_crys["uCameraPos"].write(eye.astype(np.float32).tobytes())
            prog_crys["uGrow"].value = grow
            prog_crys["uPulse"].value = pulse
            prog_crys["uIsCore"].value = 0.0
            vao_petals.render()
            prog_crys["uIsCore"].value = 1.0
            vao_core.render()

        if self.cfg.export_mp4:
            if not shutil.which("ffmpeg"):
                glfw.terminate()
                raise RuntimeError("ffmpeg not found.")
            self.cfg.output_dir.mkdir(parents=True, exist_ok=True)
            out_path = self.cfg.output_dir / "ice_flower_py.mp4"
            fb_w, fb_h = glfw.get_framebuffer_size(window)
            cmd = [
                "ffmpeg", "-y", "-f", "rawvideo", "-vcodec", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{fb_w}x{fb_h}", "-r", str(self.cfg.fps), "-i", "-",
                "-vf", "vflip", "-an", "-vcodec", "libx264", "-pix_fmt", "yuv420p", "-b:v", "4500k",
                str(out_path),
            ]
            proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            total = int(self.cfg.fps * self.cfg.duration)
            for f in range(total):
                draw_frame(f / self.cfg.fps, fb_w, fb_h)
                if proc.stdin:
                    proc.stdin.write(ctx.screen.read(components=3))
            if proc.stdin:
                proc.stdin.close()
            proc.wait()
            glfw.terminate()
            return 0

        def on_key(_w, key, _sc, action, _mods):
            if action not in (glfw.PRESS, glfw.REPEAT):
                return
            if key == glfw.KEY_ESCAPE:
                glfw.set_window_should_close(window, True)
            elif key == glfw.KEY_SPACE and action == glfw.PRESS:
                self.paused = not self.paused
            elif key == glfw.KEY_R and action == glfw.PRESS:
                self.time_acc = 0.0
            elif key in (glfw.KEY_UP, glfw.KEY_RIGHT):
                self.speed = min(4.0, self.speed + 0.2)
            elif key in (glfw.KEY_DOWN, glfw.KEY_LEFT):
                self.speed = max(0.1, self.speed - 0.2)
            elif key in (glfw.KEY_EQUAL, glfw.KEY_KP_ADD, glfw.KEY_W):
                self.distance = float(np.clip(self.distance - 0.4, 1.5, 12.0))
            elif key in (glfw.KEY_MINUS, glfw.KEY_KP_SUBTRACT, glfw.KEY_S):
                self.distance = float(np.clip(self.distance + 0.4, 1.5, 12.0))

        def on_mouse(_w, btn, act, _m):
            if btn == glfw.MOUSE_BUTTON_LEFT:
                self.dragging = act == glfw.PRESS
                self.last_mouse = glfw.get_cursor_pos(window)

        def on_cursor(_w, x, y):
            if not self.dragging:
                return
            dx, dy = x - self.last_mouse[0], y - self.last_mouse[1]
            self.last_mouse = (x, y)
            self.yaw -= dx * 0.35
            self.pitch = float(np.clip(self.pitch + dy * 0.35, 10.0, 88.0))

        def on_scroll(_w, _xo, yo):
            self.distance = float(np.clip(self.distance - yo * 0.5, 1.5, 12.0))

        glfw.set_key_callback(window, on_key)
        glfw.set_mouse_button_callback(window, on_mouse)
        glfw.set_cursor_pos_callback(window, on_cursor)
        glfw.set_scroll_callback(window, on_scroll)

        last = glfw.get_time()
        while not glfw.window_should_close(window):
            now = glfw.get_time()
            dt = now - last
            last = now
            if not self.paused:
                self.time_acc += dt * self.speed
            fb_w, fb_h = glfw.get_framebuffer_size(window)
            draw_frame(self.time_acc, fb_w, fb_h)
            glfw.swap_buffers(window)
            glfw.poll_events()

        glfw.terminate()
        return 0
