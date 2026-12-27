"""Stippled New Year 2027 landscape: stars, full moon, 3-layer snowy mountains, Hanok, pine, cranes, lake."""

import numpy as np
from numpy.typing import NDArray

Float32 = NDArray[np.float32]


def build_newyear_stippled_scene(seed: int = 2027) -> Float32:
    """Return (N, 8) float32: pos2, col3, size1, kind1, phase1."""
    rng = np.random.default_rng(seed)
    pts: list[list[float]] = []

    def add_pt(x: float, y: float, col: tuple[float, float, float], sz: float, kind: float, ph: float) -> None:
        pts.append([x, y, col[0], col[1], col[2], sz, kind, ph])

    # 1. Night sky stars (420+)
    for _ in range(440):
        add_pt(
            float(rng.uniform(-1.0, 1.0)),
            float(rng.uniform(-0.18, 0.98)),
            (0.84, 0.88, 1.00),
            float(rng.uniform(1.8, 4.2)),
            1.0,
            float(rng.uniform(0.0, 2.0 * np.pi)),
        )

    # 2. Stippled Full Moon (upper right)
    mx, my, mr = 0.62, 0.66, 0.14
    for _ in range(750):
        r = mr * np.sqrt(rng.uniform(0.0, 1.0))
        a = rng.uniform(0.0, 2.0 * np.pi)
        crater = 0.82 + 0.18 * np.sin(r * 40.0) * np.cos(a * 3.0)
        add_pt(mx + r * np.cos(a) * 0.65, my + r * np.sin(a), (0.98 * crater, 0.97 * crater, 0.92 * crater), 3.4, 1.0, float(a))

    # 3. 3-layer stippled mountain ridges with snow peaks + lake reflections
    lake_y = -0.22
    layers = [
        (0.28, 0.24, 0.0, (0.34, 0.38, 0.68), (0.86, 0.90, 1.00)),
        (0.16, 0.19, 1.7, (0.24, 0.30, 0.56), (0.76, 0.82, 0.96)),
        (0.04, 0.14, 3.4, (0.16, 0.22, 0.44), (0.62, 0.72, 0.88)),
    ]
    for base, amp, ph, col_dark, col_snow in layers:
        for _ in range(4200):
            x = float(rng.uniform(-1.0, 1.0))
            ridge = max(lake_y + 0.02, lake_y + base + amp * np.sin(x * 3.1 + ph) + 0.08 * np.sin(x * 7.2 + ph))
            y = float(rng.uniform(lake_y, ridge))
            h_frac = (y - lake_y) / max(ridge - lake_y, 1e-4)
            is_snow = h_frac > 0.74
            c = col_snow if is_snow else col_dark
            add_pt(x, y, c, float(rng.uniform(2.2, 3.8)), 0.0, 0.0)
            # Mirrored reflection in the lake
            ry = lake_y - (y - lake_y) * 0.82
            if ry > -0.98:
                add_pt(x, ry, (c[0] * 0.65, c[1] * 0.72, c[2] * 0.85), 2.8, 2.0, float(x * 10.0))

    # 4. Traditional Hanok pavilion on the right shore
    hx, hy = 0.28, lake_y + 0.02
    for _ in range(900):
        px = float(rng.uniform(hx - 0.26, hx + 0.26))
        py = float(rng.uniform(hy, hy + 0.13))
        in_win = (abs(px - hx) < 0.15) and (py < hy + 0.08)
        col = (1.00, 0.78, 0.38) if in_win else (0.16, 0.22, 0.30)
        add_pt(px, py, col, 3.2, 0.0, 0.0)
        add_pt(px, lake_y - (py - lake_y) * 0.85, (col[0] * 0.6, col[1] * 0.6, col[2] * 0.6), 2.8, 2.0, px * 8.0)
    # Curved Dancheong roof
    for _ in range(700):
        u = float(rng.uniform(-1.0, 1.0))
        px = hx + u * 0.34
        roof_y = hy + 0.13 + 0.09 * (1.0 - abs(u)) + 0.03 * (u**2)
        py = float(rng.uniform(hy + 0.12, roof_y))
        col = (0.78, 0.22, 0.24) if py < hy + 0.145 else (0.14, 0.36, 0.38)
        add_pt(px, py, col, 3.4, 0.0, 0.0)

    # 5. Wind-swaying Red Pine on the left shore
    for _ in range(850):
        u = float(rng.uniform(0.0, 1.0))
        tx = -0.68 + 0.14 * np.sin(u * 3.0) + rng.normal(0.0, 0.02)
        ty = lake_y + u * 0.34
        add_pt(float(tx), float(ty), (0.38, 0.22, 0.16), 3.2, 3.0, float(u * 3.0))
        if u > 0.45:
            cx = tx + rng.normal(0.0, 0.11)
            cy = ty + rng.normal(0.0, 0.05)
            add_pt(float(cx), float(cy), (0.12, 0.44, 0.26), 3.8, 3.0, float(cx * 4.0))

    # 6. Flying cranes near the moon
    for c_idx, (cx, cy) in enumerate(((0.18, 0.56), (0.32, 0.64))):
        for k in range(18):
            u = (k / 17.0) - 0.5
            wx = cx + u * 0.07
            wy = cy + abs(u) * 0.03
            add_pt(wx, wy, (0.94, 0.96, 1.00), 3.0, 4.0, float(c_idx * 1.5))

    # 7. Luminous particle-stippled "2027" centerpiece
    glyphs = {
        "2": ["11111", "00001", "00001", "11111", "10000", "10000", "11111"],
        "0": ["11111", "10001", "10001", "10001", "10001", "10001", "11111"],
        "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    }
    text = "2027"
    char_w, char_h, gap = 0.14, 0.24, 0.05
    total_w = len(text) * char_w + (len(text) - 1) * gap
    start_x = -total_w * 0.5 - 0.08
    base_y = 0.28
    for ci, ch in enumerate(text):
        gx0 = start_x + ci * (char_w + gap)
        mat = glyphs[ch]
        for row in range(7):
            for col in range(5):
                if mat[row][col] == "1":
                    cx = gx0 + (col / 4.0) * char_w
                    cy = base_y + ((6 - row) / 6.0) * char_h
                    for _ in range(14):
                        px = cx + float(rng.normal(0.0, 0.008))
                        py = cy + float(rng.normal(0.0, 0.008))
                        gold_mix = float(rng.uniform(0.0, 1.0))
                        c_txt = (1.0, 0.92 + 0.08 * gold_mix, 0.65 + 0.35 * gold_mix)
                        add_pt(px, py, c_txt, float(rng.uniform(3.2, 5.2)), 5.0, float(rng.uniform(0.0, 6.28)))

    return np.asarray(pts, dtype=np.float32)
