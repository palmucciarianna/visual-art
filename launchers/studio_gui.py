#!/usr/bin/env python3
"""Desktop GUI mini-app launcher for Visual Art Studio (macOS / Linux / Windows)."""

from pathlib import Path
import platform
import subprocess
import threading
import tkinter as tk
from tkinter import messagebox

REPO_ROOT = Path(__file__).resolve().parent.parent
HOME = Path.home()
IS_MAC = platform.system() == "Darwin"
IS_WIN = platform.system() == "Windows"


def _uv_env(name: str) -> Path:
    if IS_WIN:
        import os
        return Path(os.environ.get("LOCALAPPDATA", str(HOME))) / "uv-envs" / name
    return HOME / ".cache" / "uv-envs" / name


def _cpp_bin(name: str, exe: str) -> Path:
    if IS_WIN:
        import os
        return Path(os.environ.get("LOCALAPPDATA", str(HOME))) / "cpp-builds" / name / "Release" / f"{exe}.exe"
    return HOME / ".cache" / "cpp-builds" / name / exe


PROJECTS = [
    {
        "id": "bouquet_py",
        "icon": "🌸🐍",
        "title": "Digital Bouquet — Python",
        "subtitle": "Procedural Voxel Cloud & Streaming MP4/GIF",
        "accent": "#ff7eb6",
        "check": lambda: _uv_env("digital-bouquet").is_dir(),
        "ready_text": "● Ready",
        "setup_text": "○ Setup",
    },
    {
        "id": "bouquet_cpp",
        "icon": "🌸⚡",
        "title": "Digital Bouquet — C++ / OpenGL 4.1",
        "subtitle": "GPU Instanced Voxel Cubes & GLSL 4.10",
        "accent": "#f472b6",
        "check": lambda: _cpp_bin("digital-bouquet", "digital_bouquet").is_file(),
        "ready_text": "● Built",
        "setup_text": "○ Build",
    },
    {
        "id": "tree_py",
        "icon": "🎄🐍",
        "title": "Christmas Tree — Python",
        "subtitle": "ModernGL Real-Time 3D & Instanced Foliage",
        "accent": "#2dd4bf",
        "check": lambda: _uv_env("christmas-tree").is_dir(),
        "ready_text": "● Ready",
        "setup_text": "○ Setup",
    },
    {
        "id": "tree_cpp",
        "icon": "🎄⚡",
        "title": "Christmas Tree — C++ / OpenGL 4.1",
        "subtitle": "GPU Instanced Pine Needles, Ornaments & Snow",
        "accent": "#34d399",
        "check": lambda: _cpp_bin("christmas-tree", "christmas_tree").is_file(),
        "ready_text": "● Built",
        "setup_text": "○ Build",
    },
]


class VisualArtStudioApp(tk.Tk):
    """Compact dark-mode launcher window for all 4 visual-art projects."""

    def __init__(self) -> None:
        super().__init__()
        self.title("Visual Art Studio")
        self.geometry("620x520")
        self.resizable(False, False)
        self.configure(bg="#0b0f17")

        self.status_var = tk.StringVar(value=f"Root: {REPO_ROOT}")
        self.badge_labels: dict[str, tk.Label] = {}
        self._build_ui()
        self.refresh_badges()

    def _build_ui(self) -> None:
        header = tk.Frame(self, bg="#0b0f17", pady=16, padx=22)
        header.pack(fill="x")

        tk.Label(
            header,
            text="✨ VISUAL ART STUDIO",
            font=("Helvetica Neue", 20, "bold"),
            fg="#f8fafc",
            bg="#0b0f17",
            anchor="w",
        ).pack(fill="x")

        tk.Label(
            header,
            text="Procedural 3D Graphics  •  Python (🐍) & C++17 / OpenGL 4.1 (⚡)",
            font=("Helvetica Neue", 11),
            fg="#94a3b8",
            bg="#0b0f17",
            anchor="w",
        ).pack(fill="x", pady=(2, 0))

        cards_frame = tk.Frame(self, bg="#0b0f17", padx=22)
        cards_frame.pack(fill="both", expand=True)

        for proj in PROJECTS:
            card = tk.Frame(
                cards_frame,
                bg="#151b26",
                highlightbackground="#263042",
                highlightthickness=1,
                padx=14,
                pady=11,
            )
            card.pack(fill="x", pady=6)

            left = tk.Frame(card, bg="#151b26")
            left.pack(side="left", fill="both", expand=True)

            tk.Label(
                left,
                text=f"{proj['icon']}  {proj['title']}",
                font=("Helvetica Neue", 13, "bold"),
                fg="#f1f5f9",
                bg="#151b26",
                anchor="w",
            ).pack(fill="x")

            tk.Label(
                left,
                text=proj["subtitle"],
                font=("Helvetica Neue", 10),
                fg="#94a3b8",
                bg="#151b26",
                anchor="w",
            ).pack(fill="x", pady=(2, 0))

            right = tk.Frame(card, bg="#151b26")
            right.pack(side="right")

            badge = tk.Label(
                right,
                text="...",
                font=("Helvetica Neue", 10, "bold"),
                fg="#fbbf24",
                bg="#151b26",
                width=9,
            )
            badge.pack(side="left", padx=(0, 8))
            self.badge_labels[proj["id"]] = badge

            btn = tk.Button(
                right,
                text="Launch",
                font=("Helvetica Neue", 11, "bold"),
                fg="#0b0f17",
                bg=proj["accent"],
                activebackground="#e2e8f0",
                relief="flat",
                padx=14,
                pady=5,
                cursor="hand2",
                command=lambda p=proj: self.launch_project(p),
            )
            btn.pack(side="left")

        footer = tk.Frame(self, bg="#0b0f17", padx=22, pady=14)
        footer.pack(fill="x")

        tk.Button(
            footer,
            text="📂 Open visual-art Folder",
            font=("Helvetica Neue", 10, "bold"),
            fg="#e2e8f0",
            bg="#1e293b",
            relief="flat",
            padx=12,
            pady=6,
            cursor="hand2",
            command=self.open_parent_folder,
        ).pack(side="left")

        tk.Button(
            footer,
            text="Exit",
            font=("Helvetica Neue", 10),
            fg="#cbd5e1",
            bg="#1e293b",
            relief="flat",
            padx=14,
            pady=6,
            cursor="hand2",
            command=self.destroy,
        ).pack(side="right")

        tk.Label(
            self,
            textvariable=self.status_var,
            font=("Helvetica Neue", 10),
            fg="#64748b",
            bg="#0b0f17",
            anchor="w",
            padx=22,
            pady=6,
        ).pack(fill="x")

    def refresh_badges(self) -> None:
        for proj in PROJECTS:
            ok = proj["check"]()
            lbl = self.badge_labels[proj["id"]]
            lbl.configure(
                text=proj["ready_text"] if ok else proj["setup_text"],
                fg="#4ade80" if ok else "#fbbf24",
            )

    def open_parent_folder(self) -> None:
        if IS_MAC:
            subprocess.Popen(["open", str(REPO_ROOT)])
        elif IS_WIN:
            subprocess.Popen(["explorer", str(REPO_ROOT)])
        else:
            subprocess.Popen(["xdg-open", str(REPO_ROOT)])
        self.status_var.set(f"Opened parent folder: {REPO_ROOT}")

    def launch_project(self, proj: dict) -> None:
        pid = proj["id"]
        self.status_var.set(f"Launching {proj['title']}...")

        def worker() -> None:
            try:
                if pid == "bouquet_py":
                    venv = _uv_env("digital-bouquet")
                    pdir = REPO_ROOT / "digital-bouquet" / "python"
                    if not venv.is_dir() and IS_MAC:
                        subprocess.run(["bash", str(pdir / "setup_mac.sh")], check=True)
                    env_arg = f'UV_PROJECT_ENVIRONMENT="{venv}"'
                    cmd = ["uv", "run", "python", "main.py", "--quality", "preview"]
                    if not IS_WIN:
                        subprocess.run(["bash", "-lc", f"{env_arg} uv run python main.py --quality preview"], cwd=pdir, check=True)
                    else:
                        subprocess.run(cmd, cwd=pdir, check=True)

                elif pid == "bouquet_cpp":
                    bexe = _cpp_bin("digital-bouquet", "digital_bouquet")
                    pdir = REPO_ROOT / "digital-bouquet" / "cpp-opengl"
                    if not bexe.is_file() and IS_MAC:
                        subprocess.run(["bash", str(pdir / "setup_mac.sh")], check=True)
                    subprocess.run([str(bexe)], cwd=bexe.parent, check=True)

                elif pid == "tree_py":
                    venv = _uv_env("christmas-tree")
                    pdir = REPO_ROOT / "christmas-tree" / "python"
                    if not venv.is_dir() and IS_MAC:
                        subprocess.run(["bash", str(pdir / "setup_mac.sh")], check=True)
                    if not IS_WIN:
                        subprocess.run(["bash", "-lc", f'UV_PROJECT_ENVIRONMENT="{venv}" uv run python main.py'], cwd=pdir, check=True)
                    else:
                        subprocess.run(["uv", "run", "python", "main.py"], cwd=pdir, check=True)

                elif pid == "tree_cpp":
                    bexe = _cpp_bin("christmas-tree", "christmas_tree")
                    pdir = REPO_ROOT / "christmas-tree" / "cpp-opengl"
                    if not bexe.is_file() and IS_MAC:
                        subprocess.run(["bash", str(pdir / "setup_mac.sh")], check=True)
                    subprocess.run([str(bexe)], cwd=bexe.parent, check=True)

                self.after(0, lambda: self._on_done(f"✓ Finished {proj['title']} — back in visual-art/"))
            except Exception as exc:
                self.after(0, lambda e=exc: self._on_error(str(e)))

        threading.Thread(target=worker, daemon=True).start()

    def _on_done(self, msg: str) -> None:
        self.refresh_badges()
        self.status_var.set(msg)

    def _on_error(self, err: str) -> None:
        self.refresh_badges()
        self.status_var.set("Error launching project.")
        messagebox.showerror("Launch Error", err)


if __name__ == "__main__":
    VisualArtStudioApp().mainloop()
