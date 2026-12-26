"""Melukis karpet, foto keluarga, gambar anak, kalender, dan papan tinggi badan untuk isi rumah.

Jalankan: python Tools/buat_gambar.py  (perlu numpy dan Pillow, sekitar 5 detik)
Hasil: T_Karpet_D.png dan T_Isi_D.png (petak 4 x 4, lihat CELLS di buat_isi.py).
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tekstur")
rng = np.random.default_rng(21)
FONT = os.environ.get("UE", "E:/UE_5.9") + "/Engine/Content/Slate/Fonts/Roboto-Bold.ttf"
RED, NAVY, CREAM, OCHRE, TEAL = (132, 38, 32), (36, 46, 82), (224, 200, 156), (200, 134, 56), (58, 112, 104)


def karpet():
    w, h, k = 2048, 816, 2
    art = Image.new("RGB", (w, h), RED)
    d = ImageDraw.Draw(art)
    for inset, color in ((0, NAVY), (26, CREAM), (36, NAVY), (120, OCHRE), (130, CREAM), (142, RED)):
        d.rectangle((inset, inset, w - 1 - inset, h - 1 - inset), fill=color)

    def diamond(x, y, r, color, squash=1.0):
        d.polygon([(x - r * squash, y), (x, y - r), (x + r * squash, y), (x, y + r)], fill=color)

    # Tepi: belah ketupat dan bunga berselang.
    for y in (78, h - 78):
        for i in range(24):
            x = 78 + i * (w - 156) / 23
            for r, c in ((34, OCHRE if i % 2 else TEAL), (22, CREAM), (12, RED)):
                diamond(x, y, r, c)
    for x in (78, w - 78):
        for i in range(1, 8):
            y = 78 + i * (h - 156) / 8
            for r, c in ((34, OCHRE if i % 2 else TEAL), (22, CREAM), (12, RED)):
                diamond(x, y, r, c)
    # Bidang tengah: tiga medali.
    for x, big in ((w * 0.24, 0.72), (w * 0.5, 1.0), (w * 0.76, 0.72)):
        for r, c in ((250, NAVY), (222, OCHRE), (206, NAVY), (150, CREAM), (134, TEAL), (84, OCHRE), (62, RED), (28, CREAM)):
            r = r * big
            pts = [(x + r * (1 + 0.10 * math.cos(8 * a)) * math.cos(a) * 1.15, h / 2 + r * (1 + 0.10 * math.cos(8 * a)) * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 120)]
            d.polygon(pts, fill=c)
        for i in range(12):
            a = i * math.pi / 6
            diamond(x + 178 * big * 1.15 * math.cos(a), h / 2 + 178 * big * math.sin(a), 17 * big, CREAM)
    for x in (0.12, 0.375, 0.625, 0.88):
        for y in (0.27, 0.73):
            for r, c in ((44, OCHRE), (30, NAVY), (15, CREAM)):
                diamond(w * x, h * y, r, c, 0.8)
    art = art.filter(ImageFilter.GaussianBlur(1.6))
    px = np.asarray(art).astype(float)
    yy, xx = np.mgrid[0:h, 0:w]
    weave = 0.90 + 0.10 * np.sin(xx * math.pi / 3) * np.sin(yy * math.pi / 3)
    small = Image.fromarray((rng.random((14, 34)) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    worn = np.asarray(small).astype(float) / 255
    streak = rng.normal(1, 0.045, (h, 1)) * rng.normal(1, 0.03, (h, w))
    px *= (weave * streak * (0.86 + 0.24 * worn))[..., None]
    px = px * (1 - 0.14 * worn[..., None]) + np.array((176, 150, 122)) * 0.14 * worn[..., None]
    Image.fromarray(np.clip(px, 0, 255).astype(np.uint8)).resize((1024, 512), Image.LANCZOS).save(os.path.join(OUT, "T_Karpet_D.png"))


S = 256
Q = 4  # gambar digambar 4 kali lebih besar lalu dikecilkan


def cell(paint, back, grain=0.03):
    art = Image.new("RGB", (S * Q, S * Q), back)
    d = ImageDraw.Draw(art)
    f = lambda *a: [v * S * Q for v in a]
    paint(d, f)
    px = np.asarray(art.resize((S, S), Image.LANCZOS)).astype(float)
    return np.clip(px * rng.normal(1, grain, (S, S, 1)), 0, 255)


def child(d, f, x, foot, tall, shirt, hair, skin=(206, 156, 116), cap=None, bun=False, arms=0.0):
    r = tall * 0.17
    top = foot - tall
    for s in (-1, 1):
        d.line(f(x + s * r * 0.4, foot - tall * 0.3, x + s * r * 0.45, foot), fill=(70, 62, 60), width=int(r * 0.45 * S * Q))
        d.line(f(x + s * r * 0.7, top + r * 2.3, x + s * r * 1.7, top + r * (3.4 - 2.6 * arms)), fill=skin, width=int(r * 0.34 * S * Q))
    d.rounded_rectangle(f(x - r * 0.85, top + r * 1.9, x + r * 0.85, foot - tall * 0.26), int(r * 0.4 * S * Q), fill=shirt)
    if bun:
        d.ellipse(f(x + r * 0.7, top + r * 0.2, x + r * 1.5, top + r * 1.6), fill=hair)
    d.ellipse(f(x - r * 1.08, top - r * 0.08, x + r * 1.08, top + r * 2.0), fill=hair)
    d.ellipse(f(x - r * 0.88, top + r * 0.36, x + r * 0.88, top + r * 2.02), fill=skin)
    if cap:
        d.pieslice(f(x - r * 1.12, top - r * 0.2, x + r * 1.12, top + r * 1.5), 180, 360, fill=cap)
    for s in (-1, 1):
        d.ellipse(f(x + s * r * 0.36 - r * 0.1, top + r * 1.08, x + s * r * 0.36 + r * 0.1, top + r * 1.34), fill=(40, 28, 24))
    d.arc(f(x - r * 0.4, top + r * 1.1, x + r * 0.4, top + r * 1.7), 20, 160, fill=(140, 60, 50), width=int(r * 0.1 * S * Q) + 1)


HAIR, BLUE, YELLOW = (44, 30, 26), (78, 116, 168), (222, 164, 66)


def pantai(d, f):
    d.rectangle(f(0, 0.42, 1, 0.66), fill=(110, 160, 160))
    d.rectangle(f(0, 0.64, 1, 1), fill=(222, 192, 140))
    d.ellipse(f(0.70, 0.08, 0.86, 0.24), fill=(250, 228, 168))
    child(d, f, 0.36, 0.92, 0.50, BLUE, HAIR, cap=(52, 90, 150), arms=0.9)
    child(d, f, 0.62, 0.94, 0.40, YELLOW, HAIR, bun=True, arms=0.9)


def nenek(d, f):
    d.rectangle(f(0, 0.7, 1, 1), fill=(140, 108, 78))
    d.rounded_rectangle(f(0.24, 0.24, 0.80, 0.94), 90, fill=(120, 70, 46))
    child(d, f, 0.50, 0.98, 0.76, (150, 78, 92), (206, 200, 194), (214, 168, 132))
    d.ellipse(f(0.40, 0.66, 0.66, 0.86), fill=(214, 128, 50))
    d.ellipse(f(0.58, 0.60, 0.72, 0.74), fill=(224, 138, 58))


def layangan(d, f):
    d.polygon(f(0, 0.70, 0.3, 0.60, 0.7, 0.68, 1, 0.58, 1, 1, 0, 1), fill=(118, 142, 84))
    d.line(f(0.33, 0.62, 0.72, 0.22), fill=(90, 70, 60), width=6)
    d.polygon(f(0.72, 0.08, 0.84, 0.20, 0.74, 0.34, 0.62, 0.20), fill=(196, 62, 48))
    d.line(f(0.74, 0.34, 0.70, 0.42, 0.76, 0.48, 0.72, 0.56), fill=(196, 62, 48), width=10)
    child(d, f, 0.26, 0.94, 0.44, YELLOW, HAIR, bun=True, arms=1.0)
    child(d, f, 0.54, 0.96, 0.52, BLUE, HAIR, cap=(52, 90, 150), arms=0.4)


def rumah(d, f):
    d.polygon(f(0, 0.74, 1, 0.68, 1, 1, 0, 1), fill=(126, 140, 86))
    d.polygon(f(0.18, 0.44, 0.50, 0.20, 0.82, 0.44), fill=(170, 74, 50))
    d.rectangle(f(0.23, 0.44, 0.77, 0.78), fill=(232, 214, 176))
    d.rectangle(f(0.45, 0.56, 0.57, 0.78), fill=(160, 50, 40))
    for x in (0.30, 0.64):
        d.rectangle(f(x, 0.52, x + 0.09, 0.62), fill=(240, 196, 110))


def crayon(d, f, pts, color, width=0.02):
    pts = [(x + rng.normal(0, 0.004), y + rng.normal(0, 0.004)) for x, y in pts]
    d.line([(x * S * Q, y * S * Q) for x, y in pts], fill=color, width=int(width * S * Q), joint="curve")


def anak_rumah(d, f):
    crayon(d, f, [(0.2, 0.8), (0.2, 0.5), (0.5, 0.26), (0.8, 0.5), (0.8, 0.8), (0.2, 0.8)], (190, 50, 40), 0.03)
    crayon(d, f, [(0.44, 0.8), (0.44, 0.6), (0.57, 0.6), (0.57, 0.8)], (60, 90, 170), 0.025)
    for i in range(9):
        a = i * 0.7
        crayon(d, f, [(0.84 + 0.06 * math.cos(a), 0.16 + 0.06 * math.sin(a)), (0.84 + 0.13 * math.cos(a), 0.16 + 0.13 * math.sin(a))], (236, 170, 30))
    for i in range(16):
        crayon(d, f, [(0.04 + i * 0.06, 0.9), (0.06 + i * 0.06, 0.82)], (70, 150, 70))


def anak_oyen(d, f):
    O = (226, 122, 34)
    crayon(d, f, [(0.5 + 0.22 * math.cos(a), 0.42 + 0.20 * math.sin(a)) for a in np.linspace(0, 6.4, 40)], O, 0.035)
    for s in (-1, 1):
        crayon(d, f, [(0.5 + s * 0.20, 0.32), (0.5 + s * 0.20, 0.12), (0.5 + s * 0.06, 0.23)], O, 0.035)
        crayon(d, f, [(0.5 + s * 0.08, 0.38), (0.5 + s * 0.08, 0.43)], (30, 30, 30), 0.035)
        for k in range(3):
            crayon(d, f, [(0.5 + s * 0.14, 0.50 + k * 0.02), (0.5 + s * 0.36, 0.46 + k * 0.05)], (40, 40, 40), 0.012)
    crayon(d, f, [(0.44, 0.50), (0.5, 0.54), (0.56, 0.50)], (30, 30, 30), 0.018)
    d.text(f(0.5, 0.82), "OYEN", (60, 90, 170), ImageFont.truetype(FONT, 180), anchor="mm")


def anak_berdua(d, f):
    for x, tall, c in ((0.34, 0.5, (60, 90, 170)), (0.66, 0.38, (232, 160, 30))):
        top = 0.84 - tall
        crayon(d, f, [(x + 0.08 * math.cos(a), top + 0.08 * math.sin(a)) for a in np.linspace(0, 6.4, 30)], c, 0.025)
        crayon(d, f, [(x, top + 0.08), (x, 0.70)], c, 0.03)
        crayon(d, f, [(x - 0.07, 0.86), (x, 0.70), (x + 0.07, 0.86)], c, 0.03)
        crayon(d, f, [(x - 0.13, top + 0.2), (x, top + 0.14), (x + 0.15, top + 0.24)], c, 0.03)
    d.polygon(f(0.5, 0.22, 0.44, 0.15, 0.47, 0.11, 0.5, 0.14, 0.53, 0.11, 0.56, 0.15), fill=(210, 50, 50))


def anak_robot(d, f):
    C = (80, 120, 130)
    for box in ((0.36, 0.16, 0.64, 0.38), (0.30, 0.42, 0.70, 0.72)):
        a, b, c, e = box
        crayon(d, f, [(a, b), (c, b), (c, e), (a, e), (a, b)], C, 0.03)
    for x in (0.44, 0.56):
        crayon(d, f, [(x, 0.25), (x + 0.01, 0.28)], (200, 50, 40), 0.05)
    crayon(d, f, [(0.5, 0.16), (0.5, 0.07)], C, 0.02)
    for s in (-1, 1):
        crayon(d, f, [(0.5 + s * 0.2, 0.48), (0.5 + s * 0.34, 0.60)], C, 0.03)
        crayon(d, f, [(0.5 + s * 0.1, 0.72), (0.5 + s * 0.1, 0.9)], C, 0.04)


def anak_ayunan(d, f):
    # Tangan yang mendorong hanya kelihatan ujungnya di pinggir kertas.
    crayon(d, f, [(0.18, 0.92), (0.30, 0.10), (0.84, 0.10), (0.94, 0.92)], (120, 78, 40), 0.03)
    for x in (0.44, 0.52):
        crayon(d, f, [(x, 0.10), (x + 0.20, 0.52)], (110, 100, 90), 0.014)
    crayon(d, f, [(0.60, 0.55), (0.76, 0.49)], (190, 50, 40), 0.035)
    O = (232, 160, 30)
    crayon(d, f, [(0.69 + 0.075 * math.cos(a), 0.30 + 0.075 * math.sin(a)) for a in np.linspace(0, 6.4, 30)], O, 0.025)
    for s in (-1, 1):
        crayon(d, f, [(0.69 + s * 0.09 + 0.035 * math.cos(a), 0.24 + 0.035 * math.sin(a)) for a in np.linspace(0, 6.4, 20)], (60, 44, 36), 0.03)
    crayon(d, f, [(0.655, 0.32), (0.69, 0.345), (0.725, 0.32)], (30, 30, 30), 0.014)
    crayon(d, f, [(0.68, 0.38), (0.67, 0.50), (0.80, 0.54), (0.86, 0.62)], O, 0.035)
    crayon(d, f, [(0.0, 0.50), (0.14, 0.48), (0.24, 0.45)], (60, 90, 170), 0.05)
    for k in range(3):
        crayon(d, f, [(0.23, 0.45 + (k - 1) * 0.02), (0.30, 0.42 + k * 0.03)], (206, 156, 116), 0.022)
    for i in range(16):
        crayon(d, f, [(0.04 + i * 0.06, 0.97), (0.06 + i * 0.06, 0.90)], (70, 150, 70))
    crayon(d, f, [(0.04, 0.20), (0.10, 0.15), (0.16, 0.20), (0.22, 0.16)], (120, 170, 210), 0.025)


def kalender(d, f):
    d.rectangle(f(0, 0, 1, 0.22), fill=(168, 48, 40))
    d.text(f(0.5, 0.115), "AGUSTUS", (246, 236, 214), ImageFont.truetype(FONT, 130), anchor="mm")
    small = ImageFont.truetype(FONT, 62)
    for i in range(31):
        x, y = 0.12 + (i % 7) * 0.127, 0.33 + (i // 7) * 0.135
        d.text(f(x, y), str(i + 1), (176, 50, 42) if i % 7 == 0 else (70, 58, 52), small, anchor="mm")
        if i < 23:
            d.line(f(x - 0.035, y - 0.035, x + 0.035, y + 0.035), fill=(120, 110, 104), width=7)
        if i == 23:
            d.ellipse(f(x - 0.07, y - 0.065, x + 0.07, y + 0.065), outline=(200, 40, 40), width=16)


def tinggi(d, f):
    # Papan tinggi badan: hanya seperempat kiri petak yang dipakai.
    d.rectangle(f(0, 0, 0.25, 1), fill=(206, 164, 108))
    tiny = ImageFont.truetype(FONT, 40)
    for i in range(41):
        y = 1 - i / 40
        d.line(f(0, y, 0.05 if i % 5 else 0.09, y), fill=(110, 76, 46), width=5)
    for y, name, color in ((0.78, "Kir 3", (206, 120, 30)), (0.64, "Dam 5", (56, 92, 160)), (0.56, "Kir 6", (206, 120, 30)), (0.40, "Dam 8", (56, 92, 160)),
                           (0.33, "Kir 10", (206, 120, 30)), (0.17, "Dam 12", (56, 92, 160))):
        d.line(f(0.02, y, 0.24, y), fill=color, width=9)
        d.text(f(0.165, y - 0.028), name, color, tiny, anchor="mm")


def resep(d, f):
    d.text(f(0.5, 0.13), "Kue Nenek", (150, 50, 44), ImageFont.truetype(FONT, 110), anchor="mm")
    for i in range(8):
        y = 0.28 + i * 0.085
        d.line(f(0.1, y, 0.1 + rng.uniform(0.5, 0.8), y), fill=(110, 100, 120), width=11)
    d.ellipse(f(0.70, 0.74, 0.92, 0.94), fill=(196, 136, 70))


def isi():
    paper, sky, sepia = (240, 232, 214), (190, 206, 204), (206, 186, 150)
    order = ((pantai, sky), (nenek, sepia), (layangan, (186, 208, 214)), (rumah, (208, 212, 196)),
             (anak_rumah, paper), (anak_oyen, paper), (anak_berdua, paper), (anak_robot, paper),
             (kalender, paper), (tinggi, paper), (resep, (244, 226, 180)), (pantai, sepia), (anak_ayunan, paper))
    sheet = np.full((S * 4, S * 4, 3), 200.0)
    for i, (paint, back) in enumerate(order):
        y, x = divmod(i, 4)
        sheet[y * S:(y + 1) * S, x * S:(x + 1) * S] = cell(paint, back)
    Image.fromarray(sheet.astype(np.uint8)).save(os.path.join(OUT, "T_Isi_D.png"))


karpet()
isi()
print("GAMBAR karpet dan isi rumah")
