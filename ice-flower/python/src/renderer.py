"""ModernGL + GLFW real-time renderer for Ice Flower (lotus, reflection, aurora, cabin, snow)."""

from pathlib import Path
import shutil
import subprocess

import glfw
import moderngl
import numpy as np

from src.config import AppConfig
from src.geometry import (
    build_aurora_ribbons,
    build_ice_cracks_and_snow,
    build_layered_ice_lotus,
    build_mountains_and_cabin,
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
        self.yaw = -90.0
        self.pitch = 16.0
        self.distance = 4.6
        self.dragging = False
        self.user_orbited = False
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
            return 1
        glfw.make_context_current(window)
        glfw.swap_interval(1)
        ctx = moderngl.create_context()
        ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND | moderngl.PROGRAM_POINT_SIZE)

        prog_crys = self._prog(ctx, "crystal.vert", "crystal.frag")
        prog_aur = self._prog(ctx, "aurora.vert", "aurora.frag")
        prog_simp = self._prog(ctx, "simple.vert", "simple.frag")

        rng = np.random.default_rng(self.cfg.seed)
        lv, li = build_layered_ice_lotus()
        vao_lotus = ctx.vertex_array(
            prog_crys,
            [(ctx.buffer(lv.tobytes()), "3f 3f 3f 2f 1f", "aPos", "aNormal", "aColor", "aUV", "aDelay")],
            ctx.buffer(li.tobytes()),
        )

        av, ai = build_aurora_ribbons()
        vao_aur = ctx.vertex_array(
            prog_aur,
            [(ctx.buffer(av.tobytes()), "3f 3f 2f", "aPos", "aColor", "aUV")],
            ctx.buffer(ai.tobytes()),
        )

        mv, mi = build_mountains_and_cabin()
        vao_mtn = ctx.vertex_array(prog_simp, [(ctx.buffer(mv.tobytes()), "3f 3f", "aPos", "aColor")], ctx.buffer(mi.tobytes()))

        cracks, snow = build_ice_cracks_and_snow(rng)
        vao_cracks = ctx.vertex_array(prog_simp, [(ctx.buffer(cracks.tobytes()), "3f 3f", "aPos", "aColor")])
        vao_snow = ctx.vertex_array(prog_simp, [(ctx.buffer(snow.tobytes()), "3f 3f", "aPos", "aColor")])

        def draw_frame(sim_t: float, fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            ctx.clear(0.025, 0.068, 0.118, 1.0)

            # Cinematic camera pull-back from overhead crystal bloom -> lake + aurora vista
            cam_prog = float(np.clip(sim_t / 6.5, 0.0, 1.0))
            cam_prog = cam_prog * cam_prog * (3.0 - 2.0 * cam_prog)
            auto_pitch = 62.0 * (1.0 - cam_prog) + 14.0 * cam_prog
            auto_dist = 2.9 * (1.0 - cam_prog) + 4.8 * cam_prog

            az = np.radians(self.yaw + np.sin(sim_t * 0.2) * 8.0)
            el = np.radians(self.pitch if self.user_orbited else auto_pitch)
            dist = self.distance if self.user_orbited else auto_dist
            target = np.array([0.0, 0.4 * cam_prog, 0.25], dtype=np.float64)
            eye = target + np.array([
                dist * np.cos(el) * np.cos(az),
                dist * np.cos(el) * np.sin(az),
                dist * np.sin(el),
            ])
            view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
            proj = perspective(45.0, fb_w / max(fb_h, 1), 0.1, 60.0)

            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA
            prog_simp["uView"].write(view.T.tobytes())
            prog_simp["uProj"].write(proj.T.tobytes())
            prog_simp["uPointSize"].value = 3.2
            prog_simp["uAlpha"].value = 0.95
            vao_mtn.render()
            prog_simp["uAlpha"].value = 0.32
            vao_cracks.render(moderngl.LINES)
            prog_simp["uAlpha"].value = 0.72
            vao_snow.render(moderngl.POINTS)

            # Aurora curtains (additive)
            ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE
            ctx.disable(moderngl.DEPTH_TEST)
            prog_aur["uView"].write(view.T.tobytes())
            prog_aur["uProj"].write(proj.T.tobytes())
            prog_aur["uTime"].value = sim_t
            vao_aur.render()
            ctx.enable(moderngl.DEPTH_TEST)

            # Crystal lotus + mirror reflection below lake
            bloom = float(np.clip(sim_t / 4.2, 0.0, 1.0))
            prog_crys["uView"].write(view.T.tobytes())
            prog_crys["uProj"].write(proj.T.tobytes())
            prog_crys["uCameraPos"].write(eye.astype(np.float32).tobytes())
            prog_crys["uTime"].value = sim_t
            prog_crys["uBloom"].value = bloom

            ctx.depth_mask = False
            prog_crys["uReflect"].value = 1.0
            vao_lotus.render()
            prog_crys["uReflect"].value = 0.0
            vao_lotus.render()
            ctx.depth_mask = True

        def on_key(_w, key, _sc, act, _m):
            if act not in (glfw.PRESS, glfw.REPEAT):
                return
            if key == glfw.KEY_ESCAPE:
                glfw.set_window_should_close(window, True)
            elif key == glfw.KEY_SPACE and act == glfw.PRESS:
                self.paused = not self.paused
            elif key == glfw.KEY_R and act == glfw.PRESS:
                self.time_acc = 0.0
                self.user_orbited = False
            elif key in (glfw.KEY_UP, glfw.KEY_RIGHT):
                self.speed = min(4.0, self.speed + 0.2)
            elif key in (glfw.KEY_DOWN, glfw.KEY_LEFT):
                self.speed = max(0.1, self.speed - 0.2)
            elif key in (glfw.KEY_EQUAL, glfw.KEY_KP_ADD, glfw.KEY_W):
                self.user_orbited = True
                self.distance = float(np.clip(self.distance - 0.4, 1.5, 14.0))
            elif key in (glfw.KEY_MINUS, glfw.KEY_KP_SUBTRACT, glfw.KEY_S):
                self.user_orbited = True
                self.distance = float(np.clip(self.distance + 0.4, 1.5, 14.0))

        def on_mouse(_w, btn, act, _m):
            if btn == glfw.MOUSE_BUTTON_LEFT:
                self.dragging = act == glfw.PRESS
                self.last_mouse = glfw.get_cursor_pos(window)

        def on_cursor(_w, x, y):
            if not self.dragging:
                return
            self.user_orbited = True
            dx, dy = x - self.last_mouse[0], y - self.last_mouse[1]
            self.last_mouse = (x, y)
            self.yaw -= dx * 0.35
            self.pitch = float(np.clip(self.pitch + dy * 0.35, 5.0, 86.0))

        def on_scroll(_w, _xo, yo):
            self.user_orbited = True
            self.distance = float(np.clip(self.distance - yo * 0.6, 1.5, 14.0))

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
