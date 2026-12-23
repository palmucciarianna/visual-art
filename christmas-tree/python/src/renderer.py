"""ModernGL + GLFW real-time renderer and streaming FFmpeg MP4 exporter."""

from pathlib import Path
import shutil
import subprocess

import glfw
import moderngl
import numpy as np

from src.animation import TreeTimeline
from src.config import AppConfig
from src.decorations import (
    build_fairy_lights,
    build_garland_instances,
    build_ornaments,
    build_sky_and_snow_particles,
    build_snow_ground,
    build_star_mesh,
)
from src.geometry import look_at, make_needle_prism, make_unit_sphere, perspective
from src.tree import build_foliage_instances, build_trunk_mesh


class ChristmasTreeRenderer:
    """Manages ModernGL VAOs, shaders, interactive GLFW loop, and MP4 export."""

    def __init__(self, config: AppConfig, shader_dir: Path) -> None:
        self.config = config
        self.shader_dir = shader_dir
        self.timeline = TreeTimeline(config.animation)
        self.paused = False
        self.speed = 1.0
        self.time_acc = 0.0
        self.azimuth_offset = 0.0
        self.elevation_offset = 0.0
        self.distance = config.animation.camera_distance
        self.dragging = False
        self.last_mouse = (0.0, 0.0)

    def _load_program(self, ctx: moderngl.Context, vert_name: str, frag_name: str) -> moderngl.Program:
        vert_src = (self.shader_dir / vert_name).read_text(encoding="utf-8")
        frag_src = (self.shader_dir / frag_name).read_text(encoding="utf-8")
        return ctx.program(vertex_shader=vert_src, fragment_shader=frag_src)

    def run(self) -> int:
        if not glfw.init():
            raise RuntimeError("Failed to initialize GLFW.")

        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 4)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)
        glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE)
        glfw.window_hint(glfw.OPENGL_FORWARD_COMPAT, True)
        glfw.window_hint(glfw.SAMPLES, 4)
        if self.config.render.export_mp4:
            glfw.window_hint(glfw.VISIBLE, False)

        r_cfg = self.config.render
        window = glfw.create_window(r_cfg.width, r_cfg.height, "Procedural Christmas Tree — ModernGL", None, None)
        if not window:
            glfw.terminate()
            raise RuntimeError("Failed to create OpenGL 4.1 window.")

        glfw.make_context_current(window)
        glfw.swap_interval(1)
        ctx = moderngl.create_context()
        ctx.enable(moderngl.DEPTH_TEST | moderngl.BLEND)
        ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE_MINUS_SRC_ALPHA

        prog_tree = self._load_program(ctx, "tree.vert", "tree.frag")
        prog_foliage = self._load_program(ctx, "foliage.vert", "foliage.frag")
        prog_particle = self._load_program(ctx, "particle.vert", "particle.frag")

        rng = np.random.default_rng(self.config.seed)
        t_cfg = self.config.tree
        pal = self.config.palette

        # Static meshes: ground, trunk, star
        g_v, g_i = build_snow_ground(pal)
        vao_ground = ctx.vertex_array(
            prog_tree,
            [(ctx.buffer(g_v.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aBirth")],
            ctx.buffer(g_i.tobytes()),
        )

        tr_v, tr_i = build_trunk_mesh(t_cfg, pal)
        vao_trunk = ctx.vertex_array(
            prog_tree,
            [(ctx.buffer(tr_v.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aBirth")],
            ctx.buffer(tr_i.tobytes()),
        )

        st_v, st_i = build_star_mesh(t_cfg, pal)
        vao_star = ctx.vertex_array(
            prog_tree,
            [(ctx.buffer(st_v.tobytes()), "3f 3f 3f 1f", "aPos", "aNormal", "aColor", "aBirth")],
            ctx.buffer(st_i.tobytes()),
        )

        # Instanced foliage
        nd_v, nd_i = make_needle_prism()
        fol_inst = build_foliage_instances(t_cfg, pal, rng)
        vao_foliage = ctx.vertex_array(
            prog_foliage,
            [
                (ctx.buffer(nd_v.tobytes()), "3f 3f", "aLocalPos", "aLocalNormal"),
                (ctx.buffer(fol_inst.tobytes()), "3f 3f 3f 3f 1f/i", "aInstPos", "aInstDir", "aInstScale", "aInstColor", "aInstBirth"),
            ],
            ctx.buffer(nd_i.tobytes()),
        )

        # Instanced spheres (ornaments, garland, fairy lights, snow, stars)
        sp_v, sp_i = make_unit_sphere(10, 14)
        sp_vbo = ctx.buffer(sp_v.tobytes())
        sp_ibo = ctx.buffer(sp_i.tobytes())

        def make_sphere_vao(inst_arr: np.ndarray) -> tuple[moderngl.VertexArray, int]:
            vao = ctx.vertex_array(
                prog_particle,
                [
                    (sp_vbo, "3f 3f", "aSpherePos", "aSphereNormal"),
                    (ctx.buffer(inst_arr.tobytes()), "3f 1f 3f 1f/i", "aInstPos", "aInstRadius", "aInstColor", "aInstBirth"),
                ],
                sp_ibo,
            )
            return vao, len(inst_arr)

        orn_inst = build_ornaments(t_cfg, pal, rng)
        gar_inst = build_garland_instances(t_cfg, pal)
        lgt_inst = build_fairy_lights(t_cfg, pal)
        stars_raw, snow_raw = build_sky_and_snow_particles(t_cfg, rng)
        stars_inst = np.column_stack([stars_raw, np.zeros(len(stars_raw), dtype=np.float32)]).astype(np.float32)
        snow_inst = np.column_stack([snow_raw, np.zeros(len(snow_raw), dtype=np.float32)]).astype(np.float32)

        vao_orn, n_orn = make_sphere_vao(orn_inst)
        vao_gar, n_gar = make_sphere_vao(gar_inst)
        vao_lgt, n_lgt = make_sphere_vao(lgt_inst)
        vao_sky, n_sky = make_sphere_vao(stars_inst)
        vao_snow, n_snow = make_sphere_vao(snow_inst)

        def draw_frame(sim_time: float, fb_w: int, fb_h: int) -> None:
            ctx.viewport = (0, 0, fb_w, fb_h)
            bg = pal.background
            ctx.clear(bg[0], bg[1], bg[2], 1.0)

            state = self.timeline.evaluate(sim_time)
            az = np.radians(state.azimuth + self.azimuth_offset)
            el = np.radians(np.clip(state.elevation + self.elevation_offset, -20.0, 75.0))
            target = np.array([0.0, 0.0, t_cfg.height * 0.46], dtype=np.float64)
            eye = target + np.array([
                self.distance * np.cos(el) * np.cos(az),
                self.distance * np.cos(el) * np.sin(az),
                self.distance * np.sin(el),
            ])
            view = look_at(eye, target, np.array([0.0, 0.0, 1.0]))
            proj = perspective(45.0, fb_w / max(fb_h, 1), 0.1, 60.0)
            light_dir = np.array([0.45, -0.35, 0.85], dtype=np.float32)
            cam_pos = eye.astype(np.float32)

            for prog in (prog_tree, prog_foliage, prog_particle):
                prog["uView"].write(view.T.tobytes())
                prog["uProj"].write(proj.T.tobytes())
                prog["uCameraPos"].write(cam_pos.tobytes())
                prog["uLightDir"].write(light_dir.tobytes())

            prog_tree["uProgress"].value = state.progress
            prog_tree["uEmissive"].value = 0.0
            vao_ground.render()
            vao_trunk.render()
            prog_tree["uEmissive"].value = 0.55
            vao_star.render()

            prog_foliage["uProgress"].value = state.progress
            vao_foliage.render(instances=len(fol_inst))

            prog_particle["uProgress"].value = state.progress
            prog_particle["uTime"].value = sim_time
            prog_particle["uIsSnow"].value = 0.0
            prog_particle["uEmissive"].value = 0.08
            vao_orn.render(instances=n_orn)

            prog_particle["uEmissive"].value = 0.45
            vao_gar.render(instances=n_gar)
            prog_particle["uEmissive"].value = 0.85
            vao_lgt.render(instances=n_lgt)

            prog_particle["uProgress"].value = 1.0
            prog_particle["uEmissive"].value = 0.90
            vao_sky.render(instances=n_sky)

            prog_particle["uIsSnow"].value = 1.0
            prog_particle["uEmissive"].value = 0.50
            vao_snow.render(instances=n_snow)

        if r_cfg.export_mp4:
            if not shutil.which("ffmpeg"):
                glfw.terminate()
                raise RuntimeError("ffmpeg not found on PATH; cannot export MP4.")
            r_cfg.output_dir.mkdir(parents=True, exist_ok=True)
            out_path = r_cfg.output_dir / f"{r_cfg.output_name}_{r_cfg.quality}.mp4"
            fb_w, fb_h = glfw.get_framebuffer_size(window)
            cmd = [
                "ffmpeg", "-y", "-f", "rawvideo", "-vcodec", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{fb_w}x{fb_h}", "-r", str(self.config.animation.fps), "-i", "-",
                "-vf", "vflip", "-an", "-vcodec", "libx264", "-pix_fmt", "yuv420p", "-b:v", "5000k",
                str(out_path),
            ]
            proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            total = self.timeline.total_frames
            for f_idx in range(total):
                sim_t = f_idx / self.config.animation.fps
                draw_frame(sim_t, fb_w, fb_h)
                raw = ctx.screen.read(components=3)
                if proc.stdin:
                    proc.stdin.write(raw)
            if proc.stdin:
                proc.stdin.close()
            if proc.wait() != 0:
                raise RuntimeError("ffmpeg export failed.")
            print(f"Exported MP4 to: {out_path}")
            glfw.terminate()
            return 0

        # Interactive controls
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
                self.distance = float(np.clip(self.distance - 0.6, 2.5, 18.0))
            elif key in (glfw.KEY_MINUS, glfw.KEY_KP_SUBTRACT, glfw.KEY_S):
                self.distance = float(np.clip(self.distance + 0.6, 2.5, 18.0))

        def on_mouse_btn(_w, button, action, _mods):
            if button == glfw.MOUSE_BUTTON_LEFT:
                self.dragging = action == glfw.PRESS
                self.last_mouse = glfw.get_cursor_pos(window)

        def on_cursor(_w, xpos, ypos):
            if not self.dragging:
                return
            dx = xpos - self.last_mouse[0]
            dy = ypos - self.last_mouse[1]
            self.last_mouse = (xpos, ypos)
            self.azimuth_offset -= dx * 0.35
            self.elevation_offset += dy * 0.35

        def on_scroll(_w, _xo, yo):
            self.distance = float(np.clip(self.distance - yo * 0.85, 2.5, 18.0))

        glfw.set_key_callback(window, on_key)
        glfw.set_mouse_button_callback(window, on_mouse_btn)
        glfw.set_cursor_pos_callback(window, on_cursor)
        glfw.set_scroll_callback(window, on_scroll)

        last_t = glfw.get_time()
        while not glfw.window_should_close(window):
            now = glfw.get_time()
            dt = now - last_t
            last_t = now
            if not self.paused:
                self.time_acc += dt * self.speed

            fb_w, fb_h = glfw.get_framebuffer_size(window)
            draw_frame(self.time_acc, fb_w, fb_h)
            glfw.swap_buffers(window)
            glfw.poll_events()

        glfw.terminate()
        return 0
