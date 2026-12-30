"""Menjahit tampilan layar: kotak dialog dari kain perca, potret di ram sulam, label, kancing tombol, dan tempelan BRAK.

Jalankan: python Tools/buat_ui.py  (sekitar 20 detik, sesudah buat_tokoh.py)
Hasil: T_UI_*.png di Tools/tekstur. Ukurannya dibaca oleh RdtHUD.cpp.
"""
import math
import os
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

from buat_motif import batik

HERE = os.path.dirname(os.path.abspath(__file__))
OUT, RAW = os.path.join(HERE, "tekstur"), os.path.join(HERE, "tekstur", "mentah")
rng = np.random.default_rng(44)
Q = 2
CREAM, DENIM, MUSTARD, RED, BROWN = (240, 226, 196), (66, 108, 160), (222, 146, 44), (186, 62, 44), (74, 44, 30)


def soft(w, h, size, seed=None):
    r = np.random.default_rng(seed) if seed else rng
    small = Image.fromarray((r.random((max(2, h // size), max(2, w // size))) * 255).astype(np.uint8))
    return np.asarray(small.resize((w, h), Image.BICUBIC)).astype(float) / 255


def cloth(w, h, color, thread=5.0, contrast=0.13, pattern=None, folds=0.10):
    """Kain tenun dengan benang yang tidak rata dan lipatan lembut."""
    y, x = np.mgrid[0:h, 0:w]
    base = np.broadcast_to(np.array(color, float), (h, w, 3)).copy() if pattern is None else pattern.astype(float).copy()
    over = ((x // thread + y // thread) % 2).astype(float)
    round_x, round_y = np.abs(np.sin(np.pi * x / thread)), np.abs(np.sin(np.pi * y / thread))
    weave = np.where(over > 0, round_y ** 0.6, round_x ** 0.6)
    slub = 1 + 0.05 * rng.normal(size=(h, 1)) + 0.05 * rng.normal(size=(1, w))
    big = soft(w, h, 190) - 0.5 + 0.5 * (soft(w, h, 70) - 0.5)
    light = np.gradient(np.asarray(Image.fromarray((soft(w, h, 150) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(20))).astype(float), axis=0) * 0.35
    base *= ((1 - contrast + contrast * weave) * slub * (1 + folds * big + folds * light))[..., None]
    return np.clip(base, 0, 255)


def pinked(w, h, box, tooth, wobble=5):
    """Bentuk kain yang tepinya digunting zigzag."""
    x0, y0, x1, y1 = box
    pts = []

    def side(a, b, n):
        a, b = np.array(a, float), np.array(b, float)
        d = b - a
        out = np.array((d[1], -d[0])) / np.linalg.norm(d)
        k = max(2, round(np.linalg.norm(d) / tooth))
        for i in range(k):
            bow = math.sin(math.pi * i / k + n) * wobble
            pts.append(tuple(a + d * i / k + out * bow))
            pts.append(tuple(a + d * (i + 0.5) / k + out * (bow + tooth * 0.42)))
    side((x0, y0), (x1, y0), 0.4); side((x1, y0), (x1, y1), 1.1); side((x1, y1), (x0, y1), 2.0); side((x0, y1), (x0, y0), 0.2)
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).polygon(pts, fill=255)
    return m


def snipped(w, h, box):
    """Bentuk kain yang tepinya digunting lurus dan sedikit berserabut."""
    pts = []
    corners = [np.array(p, float) for p in ((box[0], box[1]), (box[2], box[1]), (box[2], box[3]), (box[0], box[3]))]
    for a, b in zip(corners, corners[1:] + corners[:1]):
        d = (b - a) / np.linalg.norm(b - a)
        out = np.array((d[1], -d[0]))
        n = int(np.linalg.norm(b - a) / 9)
        for i in range(1, n):
            pts.append(tuple(a + (b - a) * i / n + out * (3.0 * math.sin(i * 0.11 + a[0]) + rng.uniform(-1.3, 1.3))))
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).polygon(pts, fill=255)
    return m


def shade_edge(img, mask, depth=5, strength=0.45):
    """Tepi kain: terang di kiri atas, gelap di kanan bawah, supaya terasa tebal."""
    m = np.asarray(mask.filter(ImageFilter.GaussianBlur(depth))).astype(float) / 255
    gx, gy = np.gradient(m, axis=1), np.gradient(m, axis=0)
    img *= (1 + strength * depth * 0.55 * (gx + gy))[..., None]
    return np.clip(img, 0, 255)


def lay(art, img, mask, shadow=10, drop=7, dark=0.45):
    """Menaruh selembar kain bertopeng di atas gambar, lengkap dengan bayangannya."""
    if shadow:
        s = ImageChops.offset(mask, drop // 2, drop).filter(ImageFilter.GaussianBlur(shadow))
        art.alpha_composite(Image.merge("RGBA", [Image.new("L", art.size, v) for v in (30, 16, 10)] + [s.point(lambda v: int(v * dark))]))
    top = Image.fromarray(img.astype(np.uint8)).convert("RGBA")
    top.putalpha(mask)
    art.alpha_composite(top)


def stitch(art, pts, color, long=26, gap=15, wide=7):
    """Jelujur timbul sepanjang garis."""
    pts = np.array(pts, float)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
    n = max(1, round(s[-1] / (long + gap)))
    at = lambda q: (np.interp(q, s, pts[:, 0]), np.interp(q, s, pts[:, 1]))
    layer = Image.new("RGBA", art.size, (0, 0, 0, 0))
    low, d = Image.new("L", art.size, 0), ImageDraw.Draw(layer)
    e = ImageDraw.Draw(low)
    for i in range(n):
        a = (i + 0.5) * s[-1] / n - long / 2 + rng.uniform(-2, 2)
        p, q = np.array(at(max(a, 0))), np.array(at(min(a + long, s[-1])))
        p, q = p + rng.uniform(-1.3, 1.3, 2), q + rng.uniform(-1.3, 1.3, 2)
        e.line([tuple(p + (2, 4)), tuple(q + (2, 4))], fill=150, width=wide + 3)
        for o, c in ((0, tuple(int(v * 0.72) for v in color)), (-1, color)):
            d.line([tuple(p + (0, o)), tuple(q + (0, o))], fill=(*c, 255), width=wide - (2 if o else 0))
            for r in (p, q):
                k = (wide - (2 if o else 0)) / 2
                d.ellipse((r[0] - k, r[1] + o - k, r[0] + k, r[1] + o + k), fill=(*c, 255))
        # Puntiran benang.
        for t in np.linspace(0.2, 0.8, 4):
            m = p + (q - p) * t
            d.line([tuple(m + (-1.5, -wide * 0.3)), tuple(m + (1.5, wide * 0.3))], fill=(*[int(v * 0.8) for v in color], 255), width=1)
    art.alpha_composite(Image.merge("RGBA", [Image.new("L", art.size, v) for v in (30, 16, 10)] + [low.filter(ImageFilter.GaussianBlur(2))]))
    art.alpha_composite(layer)


def frame(x0, y0, x1, y1, r=26, n=8):
    pts = []
    for cx, cy, a in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        pts += [(cx + r * math.cos(math.radians(a + 90 * i / n)), cy + r * math.sin(math.radians(a + 90 * i / n))) for i in range(n + 1)]
    return pts + [pts[0]]


def save(art, name, size=None):
    art = art.resize(size or (art.width // Q, art.height // Q), Image.LANCZOS)
    # Warna di bawah piksel bening disamakan dengan tepinya, supaya tidak muncul garis gelap saat dikecilkan.
    px = np.asarray(art).astype(float)
    a = px[..., 3:] / 255
    wide = np.dstack([np.asarray(Image.fromarray((px[..., k] * a[..., 0]).astype(np.uint8)).filter(ImageFilter.GaussianBlur(4))).astype(float) for k in range(3)])
    cover = np.asarray(Image.fromarray((a[..., 0] * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(4))).astype(float)[..., None] / 255
    fill = np.where(cover > 0.01, wide / np.maximum(cover, 0.01), 40)
    px[..., :3] = np.where(a > 0.02, px[..., :3], fill)
    Image.fromarray(np.clip(px, 0, 255).astype(np.uint8), "RGBA").save(os.path.join(OUT, f"T_UI_{name}.png"))


def tile(pattern, w, h):
    return np.tile(pattern, (h // pattern.shape[0] + 1, w // pattern.shape[1] + 1, 1))[:h, :w]


def box(name, back, thread, flip, w=1024, h=288):
    """Kotak dialog: kain linen krem dijahit di atas kain khas tokohnya."""
    w, h = w * Q, h * Q
    art = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    m = pinked(w, h, (44, 44, w - 44, h - 52), 30)
    lay(art, shade_edge(back(w, h), m), m, 16, 12, 0.55)
    inner = snipped(w, h, (92, 88, w - 92, h - 98)).rotate(0.35 if flip else -0.35, Image.BICUBIC)
    lay(art, shade_edge(cloth(w, h, CREAM, 5, 0.10, folds=0.06), inner, 4, 0.35), inner, 7, 5, 0.5)
    stitch(art, frame(112, 108, w - 112, h - 118), thread)
    # Tambalan kecil di pojok yang jauh dari potret.
    cx, cy = (w - 116, 78) if not flip else (116, 78)
    p = pinked(w, h, (cx - 54, cy - 44, cx + 54, cy + 44), 18, 2).rotate(-9 if flip else 9, Image.BICUBIC, center=(cx, cy))
    patch = np.zeros((h, w, 3)) + np.array(RED if flip else MUSTARD)
    y, x = np.mgrid[0:h, 0:w]
    dots = (np.hypot((x + 14 * ((y // 28) % 2)) % 28 - 14, y % 28 - 14) < 5)[..., None]
    lay(art, shade_edge(cloth(w, h, (0, 0, 0), pattern=np.where(dots, np.array(CREAM), patch)), p, 3), p, 6, 4)
    for k in range(4):
        a = math.radians((-9 if flip else 9) + 90 * k)
        c, s = math.cos(a), math.sin(a)
        for t in (-26, 0, 26):
            u = 46 if k % 2 == 0 else 37
            stitch(art, [(cx + c * (u - 9) - s * t, cy - s * (u - 9) - c * t), (cx + c * (u + 11) - s * t, cy - s * (u + 11) - c * t)], thread, 20, 1, 5)
    save(art, name)


def portraits(name, source, back, thread):
    """Lembar potret di ram sulam, empat per baris. Kepala boleh keluar dari ram di sisi atas."""
    S = 320
    count = next(i for i in range(99) if not os.path.exists(os.path.join(RAW, f"potret_{source}_{i:02d}.png")))
    sheet = Image.new("RGBA", (S * 4, S * -(-count // 4)), (0, 0, 0, 0))
    k = S * Q
    cx, cy, r = k * 0.5, k * 0.565, k * 0.36
    y, x = np.mgrid[0:k, 0:k]
    d = np.hypot(x - cx, y - cy)
    aa = lambda v: np.clip(0.5 - v, 0, 1)
    hoop = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    disc = Image.fromarray((aa(d - r) * 255).astype(np.uint8))
    lay(hoop, back(k, k) * (1 - 0.30 * np.clip((d - r * 0.55) / (r * 0.45), 0, 1) ** 2)[..., None], disc, 0)
    ring = np.abs(d - r - 13) - 17
    angle = np.arctan2(y - cy, x - cx)
    grain = 1 + 0.10 * np.sin(d * 0.9 + 3 * np.sin(angle * 3)) + 0.06 * np.sin(angle * 90 + d * 0.3)
    round_ = np.sqrt(np.clip(1 - ((d - r - 13) / 17) ** 2, 0, 1))
    sun = 0.62 + 0.38 * round_ + 0.22 * round_ * (-(x - cx) - (y - cy)) / np.maximum(d, 1) * np.sign(d - r - 13) * np.abs((d - r - 13) / 17)
    groove = 1 - 0.55 * np.exp(-((d - r - 12) / 1.8) ** 2)
    wood = np.array((206, 150, 86), float) * (grain * sun * groove)[..., None]
    lay(hoop, np.clip(wood, 0, 255), Image.fromarray((aa(ring) * 255).astype(np.uint8)), 9, 8, 0.6)
    # Sekrup pengencang di sisi bawah ram.
    s = ImageDraw.Draw(hoop)
    sx, sy = cx + (r + 30) * 0.72, cy + (r + 30) * 0.72
    for w, h, c in ((34, 20, (120, 84, 34)), (30, 15, (222, 176, 88)), (8, 24, (150, 108, 46))):
        s.rounded_rectangle((sx - w, sy - h, sx + w, sy + h), 7, fill=c)
    free = Image.fromarray((np.maximum(aa(d - r + 2), (y < cy + r * 0.12) * 1.0) * 255).astype(np.uint8))
    for i in range(count):
        shot = Image.open(os.path.join(RAW, f"potret_{source}_{i:02d}.png")).convert("RGBA").resize((int(k * 0.86),) * 2, Image.LANCZOS)
        face = Image.new("RGBA", (k, k), (0, 0, 0, 0))
        face.alpha_composite(shot, (int(k * 0.07), int(k * 0.085)))
        a = ImageChops.multiply(face.getchannel("A"), free)
        # Garis tepi krem seperti stiker kain yang digunting mengelilingi tokohnya.
        rim = ImageChops.multiply(a.filter(ImageFilter.MaxFilter(13)).filter(ImageFilter.GaussianBlur(1.2)), Image.fromarray((np.maximum(aa(d - r + 1), (y < cy + r * 0.12) * 1.0) * 255).astype(np.uint8)))
        card = hoop.copy()
        lay(card, np.zeros((k, k, 3)) + np.array(CREAM), rim, 7, 6, 0.5)
        px = np.asarray(face.convert("RGB")).astype(float)
        weave = 0.965 + 0.035 * np.sin(np.pi * x / 3) * np.sin(np.pi * y / 3)
        lay(card, np.clip(px * weave[..., None] * 1.04, 0, 255), a, 0)
        sheet.alpha_composite(card.resize((S, S), Image.LANCZOS), ((i % 4) * S, (i // 4) * S))
    save(sheet, name, sheet.size)


def label():
    """Label nama putih 256 x 80, diwarnai di game. Dipotong tiga: ujung 48 piksel."""
    w, h = 256 * Q, 80 * Q
    art = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).polygon([(18, 18), (w - 18, 18), (w - 44, h / 2 - 4), (w - 18, h - 26), (18, h - 26), (44, h / 2 - 4)], fill=255)
    lay(art, shade_edge(cloth(w, h, (236, 236, 236), 4, 0.14, folds=0.0), m, 4, 0.5), m, 7, 6, 0.55)
    for y in (32, h - 40):
        stitch(art, [(56, y), (w - 56, y)], (255, 255, 255), 18, 12, 4)
    save(art, "Label")


def button():
    """Kancing tombol 128 x 128 yang bisa dipanjangkan dari tengah."""
    k = 128 * Q
    art = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    y, x = np.mgrid[0:k, 0:k]
    d = np.hypot(x - k / 2, y - k / 2 + 4)
    r = k * 0.44
    aa = lambda v: np.clip(0.5 - v, 0, 1)
    t = d / r
    slope = np.where(t > 0.80, (t - 0.90) / 0.10, np.where(t > 0.70, -(t - 0.70) / 0.10, 0.0))
    sun = 1 + 0.30 * slope * (-(x - k / 2) * 0.6 - (y - k / 2)) / np.maximum(d, 1)
    pearl = 1 + 0.05 * np.sin(x * 0.035 + 2.2 * np.sin(y * 0.02)) + 0.03 * np.sin(y * 0.05)
    img = np.array((244, 232, 206), float) * (sun * pearl * np.where(t < 0.72, 0.965, 1.0))[..., None]
    lay(art, np.clip(img, 0, 255), Image.fromarray((aa(d - r) * 255).astype(np.uint8)), 8, 9, 0.65)
    save(art, "Kancing")


def task():
    """Label petunjuk 1200 x 96: kain krem dengan peniti. Ujung kiri 96 piksel, ujung kanan 48 piksel."""
    w, h = 1200 * Q, 96 * Q
    art = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    m = pinked(w, h, (24, 26, w - 24, h - 34), 20, 0)
    lay(art, shade_edge(cloth(w, h, CREAM, 5, 0.10, folds=0.0), m, 4, 0.5), m, 9, 7, 0.55)
    stitch(art, [(150, 42), (w - 48, 42)], (205, 178, 134), 20, 14, 4)
    stitch(art, [(150, h - 50), (w - 48, h - 50)], (205, 178, 134), 20, 14, 4)
    d = ImageDraw.Draw(art)
    # Peniti.
    for o, c in (((4, 6), (60, 40, 26, 110)), ((0, 0), (150, 156, 164, 255)), ((-1, -2), (226, 230, 236, 255))):
        wide = 7 if c[3] == 255 and o == (0, 0) else 3 if o == (-1, -2) else 7
        d.line([(62 + o[0], 60 + o[1]), (140 + o[0], 60 + o[1])], fill=c, width=wide)
        d.line([(62 + o[0], 92 + o[1]), (138 + o[0], 88 + o[1])], fill=c, width=wide)
        d.arc((44 + o[0], 58 + o[1], 80 + o[0], 94 + o[1]), 80, 280, fill=c, width=wide)
        d.rounded_rectangle((128 + o[0], 50 + o[1], 152 + o[0], 100 + o[1]), 10, fill=c)
    save(art, "Tugas")


def burst():
    """Tempelan flanel berbentuk ledakan di belakang tulisan BRAK."""
    k = 512 * Q
    art = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    for grow, color in ((1.0, CREAM), (0.88, MUSTARD), (0.70, RED)):
        m = Image.new("L", (k, k), 0)
        n = 15
        pts = [(k / 2 + math.cos(math.pi * i / n) * r, k / 2 + math.sin(math.pi * i / n) * r * 0.80) for i in range(2 * n) for r in [k * 0.47 * grow * ((0.92 + 0.10 * math.sin(i * 2.4)) if i % 2 else 0.70)]]
        ImageDraw.Draw(m).polygon(pts, fill=255)
        lay(art, shade_edge(cloth(k, k, color, 4, 0.10), m, 5), m, 10, 9, 0.5)
        if grow < 1:
            inner = [(k / 2 + (p[0] - k / 2) * 0.93, k / 2 + (p[1] - k / 2) * 0.93) for p in pts]
            stitch(art, inner + [inner[0]], CREAM, 22, 14, 5)
    save(art, "Brak")


def needle():
    """Jarum dan benang: tanda bahwa kalimatnya selesai."""
    w, h = 96 * Q, 64 * Q
    art = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(art)
    curve = [(20 + 70 * t, 92 - 60 * t + 26 * math.sin(t * 7)) for t in np.linspace(0, 1, 40)]
    d.line(curve, fill=(*RED, 255), width=7, joint="curve")
    d.line([(78, 28), (176, 100)], fill=(120, 126, 136, 255), width=11)
    d.line([(78, 26), (172, 96)], fill=(236, 240, 246, 255), width=5)
    d.ellipse((66, 16, 96, 44), outline=(150, 156, 166, 255), width=6)
    save(art, "Jarum")


def sheet():
    """Lembar 1024 x 768 untuk halaman menu, sekeluarga dengan kotak dialog: linen krem dijahit di atas batik, dengan kancing di pojoknya. Tengahnya rata, supaya isinya yang dibaca."""
    w, h = 1024 * Q, 768 * Q
    art = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    m = pinked(w, h, (48, 44, w - 48, h - 60), 34, 0)
    lay(art, shade_edge(batik_cloth(w, h), m), m, 16, 14, 0.55)
    inner = snipped(w, h, (92, 88, w - 92, h - 104))
    # Tenunannya cuma terasa, tidak sampai mengganggu tulisan kecil.
    y, x = np.mgrid[0:h, 0:w]
    weave = 1 + 0.020 * np.sin(np.pi * x / 4.0) * np.sin(np.pi * y / 4.0)
    grain = weave * (1 + 0.020 * (soft(w, h, 260, 6) - 0.5) + 0.010 * np.random.default_rng(7).normal(size=(h, 1)) + 0.010 * np.random.default_rng(8).normal(size=(1, w)))
    lay(art, shade_edge(np.clip(np.array((247, 236, 212), float) * grain[..., None], 0, 255), inner, 4, 0.32), inner, 8, 6, 0.5)
    stitch(art, frame(116, 112, w - 116, h - 128), RED, 24, 16, 6)
    knob = Image.open(os.path.join(OUT, "T_UI_Kancing.png")).convert("RGBA").resize((76, 76), Image.LANCZOS)
    for cx, cy in ((116, 112), (w - 116, 112), (116, h - 128), (w - 116, h - 128)):
        art.alpha_composite(knob, (cx - 38, cy - 38))
    save(art, "Lembar")


def heart():
    """Kancing hati cardigan Nenek, 96 x 96. Kosong dan terisi dibedakan lewat warna di game."""
    k = 96 * Q
    art = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    curve = [(16 * math.sin(t) ** 3, -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t))) for t in np.linspace(0, 2 * math.pi, 120)]
    at = lambda g: [(k / 2 + x * g, k * 0.47 + y * g) for x, y in curve]
    m = Image.new("L", (k, k), 0)
    ImageDraw.Draw(m).polygon(at(5.0), fill=255)
    lay(art, shade_edge(np.full((k, k, 3), 240.0), m, 7, 0.55), m, 6, 6, 0.6)
    d = ImageDraw.Draw(art)
    d.line(at(3.9) + at(3.9)[:1], fill=(196, 196, 196, 255), width=4)
    d.line([(x - 1, y - 2) for x, y in at(3.9)], fill=(255, 255, 255, 255), width=2)
    for x, y in ((-13, -13), (13, -13), (-13, 13), (13, 13)):
        d.ellipse((k / 2 + x - 7, k * 0.47 + y - 7, k / 2 + x + 7, k * 0.47 + y + 7), fill=(70, 50, 46, 255))
    d.line([(k / 2 - 13, k * 0.47 - 13), (k / 2 + 13, k * 0.47 + 13)], fill=(250, 226, 170, 255), width=5)
    d.line([(k / 2 + 13, k * 0.47 - 13), (k / 2 - 13, k * 0.47 + 13)], fill=(232, 204, 146, 255), width=5)
    save(art, "Hati")


def scaled_batik(size):
    return np.asarray(Image.fromarray(batik()).resize((size, size), Image.LANCZOS))


def knit(w, h):
    y, x = np.mgrid[0:h, 0:w]
    u, v = x / 26, y / 20
    a = np.abs((u % 1) - 0.5) * 2
    row = (v + 0.62 * (1 - a)) % 1
    tall = np.sqrt(np.clip(1 - ((a - 0.5) / 0.52) ** 2, 0, 1)) * np.sin(np.pi * row) ** 0.55
    line = np.floor(v + 0.62 * (1 - a)) % 9
    color = np.where(((line == 2) | (line == 3))[..., None], np.array(CREAM, float), np.array(MUSTARD, float))
    return np.clip(color * (0.60 + 0.46 * tall)[..., None], 0, 255)


def denim(w, h):
    return cloth(w, h, DENIM, 5, 0.16)


def brick(w, h):
    return cloth(w, h, (206, 96, 70), 5, 0.16)


def batik_cloth(w, h):
    return cloth(w, h, (0, 0, 0), pattern=tile(scaled_batik(420), w, h))


def leaf(w, h):
    y, x = np.mgrid[0:h, 0:w]
    dots = (np.hypot((x + 24 * ((y // 48) % 2)) % 48 - 24, y % 48 - 24) < 8)[..., None]
    return cloth(w, h, (0, 0, 0), pattern=np.where(dots, np.array(CREAM, float), np.array((58, 128, 96), float)))


def kebaya(w, h):
    """Kain kebaya Bu Minah: hijau dengan bunga kecil berkelopak lima."""
    y, x = np.mgrid[0:h, 0:w]
    u, v = (x + 40 * ((y // 80) % 2)) % 80 - 40, y % 80 - 40
    r, a = np.hypot(u, v), np.arctan2(v, u)
    petal, heart_ = (r < 15 + 6 * np.cos(5 * a))[..., None], (r < 5.5)[..., None]
    return cloth(w, h, (0, 0, 0), pattern=np.where(heart_, np.array(MUSTARD, float), np.where(petal, np.array(CREAM, float), np.array((78, 128, 74), float))))


def kaus(w, h):
    """Kaus Ucup: merah bergaris kuning lebar."""
    y = np.mgrid[0:h, 0:w][0]
    return cloth(w, h, (0, 0, 0), 4, pattern=np.where(((y % 96) < 26)[..., None], np.array((238, 178, 66), float), np.array((206, 70, 48), float)))


def sarung(w, h):
    """Sarung Pak Darto: biru tua kotak-kotak."""
    y, x = np.mgrid[0:h, 0:w]
    line = lambda v: 0.5 * ((v % 120) < 30) + 0.35 * (((v + 52) % 120) < 7)
    mix = np.clip(line(x) + line(y), 0, 1)[..., None]
    return cloth(w, h, (0, 0, 0), pattern=np.array((44, 74, 128), float) * (1 - mix) + np.array((214, 204, 176), float) * mix)


def papan(w, h):
    """Papan kayu tua tempat Kakek mencoret-coret."""
    own = np.random.default_rng(9)
    y = np.mgrid[0:h, 0:w][0]
    grain = own.standard_normal((h, 1)) * 6 + own.standard_normal((h, w // 16 + 1)).repeat(16, axis=1)[:, :w] * 3
    wood = np.array((138, 92, 54), float) + grain[..., None]
    return wood * np.where((y % 116) < 6, 0.55, 1.0)[..., None]


def koran(w, h):
    """Kertas buku tulis Nenek: bergaris biru dengan garis tepi merah."""
    y, x = np.mgrid[0:h, 0:w]
    page = np.zeros((h, w, 3)) + np.array((238, 224, 186), float)
    page = np.where(((y % 40) < 4)[..., None], np.array((160, 180, 200), float), page)
    return np.where((np.abs(x - 96) < 3)[..., None], np.array((206, 96, 76), float), page)


def drawn(name):
    """Gambar kecil untuk ram catatan Nenek dan papan Kakek, supaya jelas itu tulisan yang dibaca, bukan orangnya yang datang."""
    k = 384
    art = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    d = ImageDraw.Draw(art)
    if name == "catatan":
        d.polygon([(96, 60), (282, 44), (304, 318), (112, 334)], fill=(250, 240, 210), outline=(120, 90, 60))
        d.polygon([(282, 44), (246, 47), (285, 84)], fill=(220, 204, 166))
        for i in range(6):
            y = 108 + i * 34
            d.line([(122 + i * 2 + t, y - t * 0.08 + 5 * math.sin(t * 0.33 + i)) for t in range(0, (150, 118, 142, 96, 146, 70)[i], 3)], fill=(64, 78, 132), width=6, joint="curve")
        # Pensil pendek yang sudah digigiti.
        d.line((214, 330, 322, 214), fill=(226, 170, 62), width=22)
        d.line((204, 341, 216, 328), fill=(66, 46, 40), width=12)
        d.line((318, 218, 330, 205), fill=(206, 96, 76), width=22)
    else:
        for i, tone in enumerate(((150, 102, 62), (134, 88, 52), (146, 98, 58))):
            d.rounded_rectangle((60, 84 + i * 66, 324, 146 + i * 66), 8, fill=tone, outline=(84, 54, 34), width=4)
        for x, y in ((80, 114), (304, 114), (80, 246), (304, 246)):
            d.ellipse((x - 6, y - 6, x + 6, y + 6), fill=(70, 62, 58))
        for i in range(3):
            y = 114 + i * 66
            d.line([(106 + t, y + 8 * math.sin(t * 0.24 + i * 2)) for t in range(0, (168, 130, 152)[i], 3)], fill=(244, 236, 214), width=8, joint="curve")
        d.line((196, 326, 268, 294), fill=(244, 240, 228), width=17)
    art.save(os.path.join(RAW, f"potret_{name}_00.png"))


JOBS = {
    "kotak_minah": lambda: box("KotakMinah", kebaya, (62, 112, 66), False),
    "kotak_ucup": lambda: box("KotakUcup", kaus, (40, 92, 160), False),
    "kotak_darto": lambda: box("KotakDarto", sarung, (44, 74, 128), False),
    "kotak_catatan": lambda: box("KotakCatatan", koran, (120, 132, 176), False),
    "kotak_papan": lambda: box("KotakPapan", papan, (138, 92, 54), False),
    "potret_minah": lambda: portraits("PotretMinah", "minah", kebaya, CREAM),
    "potret_ucup": lambda: portraits("PotretUcup", "ucup", kaus, CREAM),
    "potret_darto": lambda: portraits("PotretDarto", "darto", sarung, CREAM),
    "potret_catatan": lambda: (drawn("catatan"), portraits("PotretCatatan", "catatan", koran, CREAM)),
    "potret_papan": lambda: (drawn("papan"), portraits("PotretPapan", "papan", papan, CREAM)),
    "kotak_jago": lambda: box("KotakJago", leaf, (186, 62, 44), False),
    "potret_jago": lambda: portraits("PotretJago", "jago", leaf, CREAM),
    "kotak_damar": lambda: box("KotakDamar", batik_cloth, (62, 104, 158), False),
    "kotak_kirana": lambda: box("KotakKirana", knit, (206, 74, 48), True),
    "potret_damar": lambda: portraits("PotretDamar", "damar", denim, CREAM),
    "potret_kirana": lambda: portraits("PotretKirana", "kirana", brick, CREAM),
    "potret_alat": lambda: portraits("PotretKiranaAlat", "kirana_alat", brick, CREAM),
    "lembar": sheet,
    "kecil": lambda: (label(), button(), task(), burst(), needle(), heart(), sheet()),
}


def work(name):
    JOBS[name]()
    return name


if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        print("UI selesai:", ", ".join(pool.map(work, sys.argv[1:] or JOBS)))
