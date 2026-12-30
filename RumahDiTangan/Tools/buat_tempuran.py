"""Tempuran di dasar lembah: tebing berakar beringin, tepian sungai, roda besar Kakek, jembatan timbang, dan barang kecilnya.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_tempuran.py -- semua
Tanah, tebing, air, pipa, dan akarnya memakai cm dari ConfluenceOrigin: X ke timur, Y ke seberang sungai. Angkanya sama dengan RdtConfluenceRules.h.
Garis tebing dan letak tumbuhan ditulis ke Source/RumahDiTangan/RdtConfluencePlan.inl.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model, ramp
from buat_halaman import noise
from buat_model import leaf_cluster

rng = np.random.default_rng(717)
TAU = 2 * math.pi
ATAS, AIR = 1200.0, -60.0
KOLAM = (-3060.0, -1935.0, 745.0, 1755.0)
RODA, JARI = np.array((1900.0, 2480.0, 400.0)), 470.0
TIMBANG, PANJANG = np.array((3000.0, 2110.0, 0.0)), 1700.0

# Dari barat ke timur. Bagian lurus di Y=0 untuk akar, dan di X=3900 untuk tebing gagak.
GARIS = [(-9000, 2350), (-3950, 2350), (-3560, 2080), (-3480, 1100), (-3000, 330), (-1500, 120), (-700, 0), (700, 0), (2600, -60), (3500, 60), (3900, 480), (3900, 760), (3900, 1300), (3900, 1900), (4180, 2300), (9000, 2350)]


def garis():
    p = np.array(GARIS, float)
    for _ in range(2):
        q = [p[0]]
        for a, b in zip(p, p[1:]):
            q += [a * 0.75 + b * 0.25, a * 0.25 + b * 0.75]
        p = np.array(q + [p[-1]])
    return p


def rapat(p, step):
    out = [p[0]]
    for a, b in zip(p, p[1:]):
        n = max(1, int(round(math.dist(a, b) / step)))
        out += [a + (b - a) * k / n for k in range(1, n + 1)]
    return np.array(out)


def seberang(x):
    """Tepi seberang sungai. Di jembatan timbang ia maju ke 3800."""
    near = np.exp(-(((x - 3000) / 700.0) ** 4))
    return 4300 + 60 * np.sin(x * 0.0021) - (500 + 60 * np.sin(x * 0.0021)) * near


def kolam(x, y):
    """Jarak bertanda ke tepi kolam, negatif di dalam."""
    x0, x1, y0, y1 = KOLAM
    r = 150
    dx, dy = np.abs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, np.abs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
    return np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0) - r


def tanah(x, y):
    calm = 4 * noise(x, y, 420, 51)
    z = calm
    river = ramp(2195, 2380, y) * ramp(0, 240, seberang(x) - y)
    z = z * (1 - river) - 250 * river
    z = z - 210 * ramp(5, 150, -kolam(x, y))
    far = np.maximum(y - seberang(x) - 700, 0)
    return z + 1700 * (1 - np.exp(-(far / 3800) ** 1.4)) * (1 + 0.35 * noise(x, y, 3400, 52)) + 26 * noise(x, y, 600, 53) * ramp(0, 500, far)


def garis_kisi(lo, hi, step, far, grow=1.3):
    left, right, s, a, b = [], [], step, lo, hi
    while a > lo - far:
        s *= grow
        a -= s
        b += s
        left.append(a)
        right.append(b)
    return np.array(left[::-1] + list(np.arange(lo, hi + 1, step)) + right)


def medan():
    m = Model("SM_TanahTempuran")
    xs, ys = garis_kisi(-3700, 4300, 70, 9000), garis_kisi(-200, 4700, 58, 11000)
    ys = ys[ys > -330]
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    z = tanah(gx, gy)
    # Setapak pasir: dari kaki akar ke dudukan, lalu menyusuri tepian.
    trail = np.abs(gx - 60 * np.sin(gy * 0.004)) + 24 * noise(gx, gy, 240, 54)
    shore = np.abs(gy - 1980 - 40 * np.sin(gx * 0.003)) + 26 * noise(gx, gy, 260, 55)
    wet = np.minimum(np.minimum(np.where(gy < 1950, trail, 900), np.where((gx > -1900) & (gx < 3900), shore, 900)) - 105, np.minimum(z + 34, 60))
    part = {}
    for mat in ("Rumput", "Tanah_Gelap"):
        part[mat] = m.begin(kind="sheet", size=0)
        m.parts[part[mat]]["halus"] = True
    for i in range(len(xs) - 1):
        for j in range(len(ys) - 1):
            quad = [((gx[a, b], gy[a, b], z[a, b]), wet[a, b] + 1e-6) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))]
            for mat, sign in (("Rumput", 1), ("Tanah_Gelap", -1)):
                cut = []
                for (p, s), (q, t) in zip(quad, quad[1:] + quad[:1]):
                    if s * sign >= 0:
                        cut.append(p)
                    if (s >= 0) != (t >= 0):
                        k = s / (s - t)
                        cut.append(tuple(p[n] + (q[n] - p[n]) * k for n in range(3)))
                if len(cut) > 2:
                    m.poly(cut, mat, part[mat])
    m.build(0)
    w = Model("SM_AirTempuran")
    part = w.begin(grain=0, size=0)
    wx, wy = np.linspace(-11500, 11500, 24), np.array([600, 1100, 1700, 2150, 2600, 3200, 3800, 4500])
    for i in range(len(wx) - 1):
        for j in range(len(wy) - 1):
            w.poly([(wx[i], wy[j], AIR), (wx[i], wy[j + 1], AIR), (wx[i + 1], wy[j + 1], AIR), (wx[i + 1], wy[j], AIR)], "M_Air", part)
    w.build(0)


def tebing():
    """Dinding batunya, dan padang di atasnya."""
    m = Model("SM_TebingTempuran")
    p = rapat(garis(), 58)
    t = np.gradient(p, axis=0)
    t /= np.linalg.norm(t, axis=1)[:, None]
    n = np.column_stack([-t[:, 1], t[:, 0]])  # ke lembah
    # Di dua tempat memanjat, mukanya rata supaya pegangannya menempel.
    calm = np.maximum(ramp(420, 230, np.abs(p[:, 0])) * (np.abs(p[:, 1]) < 60), ramp(430, 260, np.abs(p[:, 1] - 1000)) * (np.abs(p[:, 0] - 3900) < 60))
    s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))])
    depth = np.concatenate([[-6, 8, 34], np.linspace(80, 1230, 21)])
    back = [30, 120, 330, 800, 1700, 3400, 6500]
    rows = []
    for off in back[::-1]:
        q = p - n * off
        up = ATAS + 8 * noise(q[:, 0], q[:, 1], 500, 56) * min(off / 300, 1) + 900 * (1 - math.exp(-((max(off - 900, 0)) / 3600) ** 1.3)) * (1 + 0.5 * noise(q[:, 0], q[:, 1], 3000, 57))
        rows.append(np.column_stack([q, up]))
    for d in depth:
        k = min(max(d, 0) / 90, 1) * (1 - 0.94 * calm)
        layer = 34 * noise(s, np.full_like(s, d * 2.3), 620, 58) + 24 * noise(s + d * 0.7, np.full_like(s, d * 2.0), 260, 59) + 9 * noise(s, np.full_like(s, d * 3.0), 110, 60)
        out = k * (26 + layer + 0.05 * d) + (6 if d > 0 else 0)
        rows.append(np.column_stack([p + n * out[:, None], np.full(len(p), ATAS - d)]))
    grid = np.array(rows)
    parts = {}
    for mat in ("Batu", "Rumput"):
        parts[mat] = m.begin(kind="sheet", size=0)
        m.parts[parts[mat]]["halus"] = True
    flat = len(back)
    for j in range(len(grid) - 1):
        for i in range(len(p) - 1):
            quad = [grid[j, i], grid[j, i + 1], grid[j + 1, i + 1], grid[j + 1, i]]
            c = np.cross(quad[1] - quad[0], quad[2] - quad[0])
            want = np.array((*n[i], 0.0)) if j >= flat else np.array((0, 0, 1.0))
            # Model dicerminkan di Y, jadi arah putarnya kebalikan dari biasa.
            if c @ want > 0:
                quad = quad[::-1]
            mossy = j < flat + 1 or (j == flat + 1 and noise(p[i, 0], p[i, 1], 260, 61) > 0)
            m.poly([tuple(v) for v in quad], "Rumput" if mossy else "Batu", parts["Rumput" if mossy else "Batu"])
    m.build(0)


def lonjong(a, b, bow, count=9):
    a, b, bow = np.array(a, float), np.array(b, float), np.array(bow, float)
    return [tuple(a + (b - a) * k + bow * math.sin(math.pi * k)) for k in np.linspace(0, 1, count)]


def beringin():
    """Pohon di bibir tebing: batang dari banyak akar yang menyatu, satu dahan ke luar untuk katrolnya, dan akar gantung."""
    m = Model("SM_Beringin")
    c = np.array((0.0, -520.0, ATAS))
    for i in range(16):
        a = TAU * i / 16 + rng.uniform(-0.1, 0.1)
        d = np.array((math.cos(a), math.sin(a), 0))
        r = rng.uniform(95, 135)
        m.tint = rng.random()
        m.tube([tuple(c + d * r * 1.9 - (0, 0, 20)), tuple(c + d * r * 1.15 + (0, 0, 40)), tuple(c + d * r * 0.85 + (0, 0, 190)), tuple(c + d * r * 0.7 + (10, 0, 420)), tuple(c + d * r * 0.95 + (0, 0, 640))], [34, 40, 44, 42, 26], "Kulit_Kayu", 12)
    m.tube([tuple(c), tuple(c + (0, 0, 330)), tuple(c + (0, 10, 620))], [105, 92, 80], "Kulit_Kayu", 18)
    # Dahan katrol: keluar melewati bibir tebing.
    m.tube([tuple(c + (0, 40, 470)), (0, -240, ATAS + 545), (0, 60, ATAS + 575), (0, 300, ATAS + 560), (4, 430, ATAS + 590)], [58, 44, 34, 24, 12], "Kulit_Kayu", 14)
    m.tube([(0, 330, ATAS + 566), (0, 330, ATAS + 520)], 2.2, "Rafia", 6)
    m.lathe([(0, -7), (15, -7), (17, -4), (11, -2), (11, 2), (17, 4), (15, 7), (0, 7)], "Kayu_Muda", 20, (0, 330, ATAS + 505), 0)
    m.tube([(-10, 330, ATAS + 505), (-10, 330, ATAS + 528), (10, 330, ATAS + 528), (10, 330, ATAS + 505)], 2.0, "Besi", 7)
    for i in range(9):
        a = TAU * i / 9 + 0.4
        if abs(math.atan2(math.sin(a - math.pi / 2), math.cos(a - math.pi / 2))) < 0.5:
            continue
        d = np.array((math.cos(a), math.sin(a), 0))
        far = rng.uniform(420, 640)
        m.tube(lonjong(c + d * 40 + (0, 0, 560), c + d * far + (0, 0, rng.uniform(690, 820)), (0, 0, 50)), np.linspace(46, 13, 9), "Kulit_Kayu", 11)
    # Akar gantung dari dahan-dahannya.
    for i in range(54):
        a, r = rng.uniform(0, TAU), rng.uniform(170, 560)
        x, y = c[0] + r * math.cos(a), c[1] + r * math.sin(a)
        low = ATAS + rng.uniform(40, 420) if y < -30 else ATAS + rng.uniform(260, 480)
        if y > -60 and abs(x) < 170:
            continue
        m.tube([(x, y, ATAS + 700), (x + rng.uniform(-9, 9), y, (ATAS + 700 + low) / 2), (x + rng.uniform(-14, 14), y + rng.uniform(-10, 10), low)], [3.4, 2.6, 1.2], "Kulit_Kayu", 6)
    m.build(0)


def akar_tebing():
    """Tiga akar besar yang turun di muka tebing, tempat pegangannya menempel, dan banyak akar kecil di sekitarnya."""
    m = Model("SM_AkarTebing")
    for lane in (-1, 0, 1):
        x = lane * 150.0
        m.tint = rng.random()
        z = np.linspace(ATAS + 6, -10, 26)
        bend = [(x + 17 * math.sin(v * 0.0125 + lane * 2.1), 8 + 5 * math.sin(v * 0.02 + lane), v) for v in z]
        m.tube([(x * 0.4, -330, ATAS + 14), (x * 0.8, -120, ATAS + 16)] + bend, np.linspace(17, 11, 28), "Kulit_Kayu", 11)
    for i in range(38):
        x = rng.uniform(-420, 420)
        top, low = ATAS + 5, rng.uniform(0, 800)
        if rng.random() < 0.3:
            low = -8
        z = np.linspace(top, low, 13)
        w, h = rng.uniform(8, 34), rng.uniform(0, TAU)
        m.tint = rng.random()
        m.tube([(x * 0.9, -90, ATAS + 8)] + [(x + w * math.sin(v * 0.009 + h), 4 + 2.5 * math.sin(v * 0.03 + h), v) for v in z], np.linspace(rng.uniform(4, 8), 2, 14), "Kulit_Kayu", 7)
    for i in range(46):
        leaf_cluster(m, (rng.uniform(-420, 420), 12, rng.uniform(40, 1150)), rng.uniform(12, 22), 6, "Daun_Gelap")
    m.build(0)


def pegangan():
    # Titik asalnya di permukaan batu. Keluarnya ke Y+.
    m = Model("SM_PeganganAkar")
    m.tube([(-34, -6, 16), (-25, 12, 7), (-8, 21, 0), (10, 21, 0), (26, 12, 6), (34, -6, 14)], [6, 6.6, 7, 7, 6.6, 6], "Kayu_Muda", 12)
    m.tube([(-30, 0, 10), (-12, 13, 3), (12, 13, 4), (30, 0, 12)], [3, 3.4, 3.4, 3], "Kulit_Kayu", 8)
    m.build(0)
    m = Model("SM_PeganganLicin")
    m.tube([(-34, -6, 16), (-25, 12, 7), (-8, 21, 0), (10, 21, 0), (26, 12, 6), (34, -6, 14)], [6, 6.6, 7, 7, 6.6, 6], "Daun_Gelap", 12)
    m.blob((0, 20, 5), (24, 9, 5), "Lumut", 2.4, 26, 14, 0.42)
    for x, y, r in ((-20, 16, 7), (-6, 24, 6), (11, 23, 7), (22, 15, 6)):
        m.blob((x, y, 6), (r, r * 0.8, r * 0.7), "Lumut", 2.2, 16, 10, 0.5)
    for x in (-18, -3, 14):
        m.ball((x, 25, -9 - abs(x) * 0.2), (2.0, 2.0, 3.4), "M_Air", 12, 8)
    m.tube([(-22, 20, 9), (0, 27, 9), (22, 20, 9)], 2.0, "M_Air", 8)
    m.build(0)
    m = Model("SM_PeganganBatu")
    m.blob((0, 8, -5), (32, 17, 9), "Batu_Gua", 3.2, 18, 9, 0.16)
    m.blob((19, 6, -13), (16, 12, 8), "Batu_Gua", 3.2, 14, 8, 0.16)
    m.build(0)
    m = Model("SM_PeganganBatuLicin")
    m.blob((0, 8, -5), (32, 17, 9), "Batu_Gelap", 3.2, 18, 9, 0.16)
    m.blob((-6, 12, 3), (22, 12, 4), "Lumut", 2.4, 26, 14, 0.42)
    for x, y, r in ((-22, 12, 7), (-5, 21, 6), (12, 17, 7)):
        m.blob((x, y, 3), (r, r * 0.8, r * 0.7), "Lumut", 2.2, 16, 10, 0.5)
    m.tube([(-20, 25, 1), (0, 28, 1), (22, 25, 1)], 2.2, "M_Air", 8)
    for x in (-15, 9):
        m.ball((x, 26, -11), (2.0, 2.0, 3.6), "M_Air", 12, 8)
    m.build(0)


def dudukan():
    """Tumpuan batu bikinan Kakek. Atasnya rata setinggi 205."""
    m = Model("SM_DudukanBatu")
    for z, r, h in ((14, 82, 26), (62, 68, 26), (108, 60, 24), (152, 53, 24)):
        m.tint = rng.random()
        m.blob((rng.uniform(-4, 4), rng.uniform(-4, 4), z), (r, r * 0.92, h), "Batu", 3.6, 20, 10, 0.10)
    m.lathe([(0, 172), (52, 172), (54, 178), (54, 198), (51, 204.2), (0, 204.2)], "Kayu", 28)
    for x, y in ((-38, -30), (38, -30), (-38, 30), (38, 30)):
        m.box((x - 3, y - 3, 200), (x + 3, y + 3, 212), "Besi", grain=2)
    for i in range(5):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, (84 * math.cos(a), 78 * math.sin(a), 3), 16, 6, "Daun_Semak")
    m.build(0.5)


def bambu(m, points, r=11.0):
    points = [np.array(p, float) for p in points]
    for a, b in zip(points, points[1:]):
        d = (b - a) / np.linalg.norm(b - a)
        m.tint = rng.random()
        m.tube([tuple(a - d * 6), tuple(b + d * 6)], r, "Bambu", 14)
        for k in np.arange(60, np.linalg.norm(b - a), 120):
            m.tube([tuple(a + d * (k - 2)), tuple(a + d * (k + 2))], r + 1.6, "Bambu", 14)


def pipa():
    """Pancuran bambu Kakek: satu ke dermaga, satu bercabang ke roda dan ke ember timbang. Di jalan ke roda pipanya ditanam, supaya tidak melintang di depan lampu."""
    m = Model("SM_PipaTempuran")
    ways = (
        [(-560, 40, 430), (-600, 330, 390), (-610, 440, -30), (-740, 1850, -30), (-760, 1930, 186), (-890, 2010, 178)],
        [(900, 20, 520), (1010, 900, 420), (1000, 1360, 330), (1010, 1470, -30), (1400, 1950, -30), (2380, 2080, -30), (2380, 2090, 470), (2400, 2400, 466)],
        [(2380, 2090, 470), (2880, 2060, 400), (2895, 2130, 386)],
    )
    for way in ways:
        bambu(m, way)
        for a in way[1:-1]:
            if abs(a[1]) > 300 and a[1] < 2300 and a[2] > 100 and abs(a[0]) > 200:
                for s in (-1, 1):
                    m.beam((a[0] + s * 34, a[1] - 6, -30), (a[0] - s * 7, a[1], a[2] - 6), 8, 8, "Kayu")
                m.tube([(a[0] - 13, a[1], a[2] - 14), (a[0], a[1], a[2] - 16), (a[0] + 13, a[1], a[2] - 14)], 2.4, "Rafia", 6)
    m.build(0.4)
    # Airnya: seratus cm ke bawah dari titik asal. Panjang dan tebalnya diatur di game.
    w = Model("SM_PancuranAir")
    w.tube([(0, 0, 4), (0, 3, -10), (0, 5, -40), (0, 5, -75), (0, 5, -102)], [8, 8.5, 9, 10, 12], "M_Air", 14)
    w.build(0)


def putar(a, r, y):
    """Titik di roda: sudut dari puncak ke arah X+."""
    return (r * math.sin(a), y, r * math.cos(a))


def roda():
    m = Model("SM_RodaBesar")
    m.tube([(0, -96, 0), (0, 96, 0)], 15, "Besi", 20)
    m.lathe([(0, -84), (46, -84), (50, -78), (50, 78), (46, 84), (0, 84)], "Kayu", 28, axis=1)
    n = 12
    for side in (-1, 1):
        y = side * 66
        for i in range(36):
            a0, a1 = TAU * i / 36 + 0.004, TAU * (i + 1) / 36 - 0.004
            m.tint = rng.random()
            # prism pada sumbu Y memakai (z, x).
            m.prism([(r * math.cos(a), r * math.sin(a)) for r, a in ((430, a0), (459, a0), (460.5, (a0 + a1) / 2), (459, a1), (430, a1))], 1, y - 7, y + 7, "Kayu_Muda")
        for i in range(n):
            a = TAU * i / n
            m.tint = rng.random()
            m.beam(putar(a, 46, y), putar(a, 432, y), 17, 9, "Kayu", (0, 1, 0))
            m.ball(putar(a, 444, y + side * 7.5), (3.2, 2.2, 3.2), "Besi", 10, 6)
            m.beam(putar(a, 250, y), putar(a + TAU / n, 250, y), 9, 7, "Kayu", (0, 1, 0))
    # Tapakan di sepanjang tepinya, tempat Damar berjalan.
    for i in range(48):
        a = TAU * i / 48
        m.tint = rng.random()
        up = (math.sin(a), 0, math.cos(a))
        m.beam(putar(a, 465, -77), putar(a, 465, 77), 17, 8, "Papan", up)
    for i in range(n):
        if i in (1, 5, 9):
            # Sepatu kosongnya masih ada: dua siku besi berkarat.
            for side in (-1, 1):
                m.beam(putar(TAU * i / n, 352, side * 55), putar(TAU * i / n, 440, side * 55), 7, 4, "Besi", (0, 1, 0))
            continue
        for k in range(3):
            m.tint = rng.random()
            a = TAU * i / n
            m.beam(putar(a, 366 + k * 33, -59), putar(a, 366 + k * 33, 59), 31, 5, "Kayu", (math.cos(a), 0, -math.sin(a)))
    m.build(0.8)
    m = Model("SM_BilahRoda")
    for k in range(3):
        m.tint = rng.random()
        m.beam((0, -58, -33 + k * 33), (0, 58, -33 + k * 33), 31, 5, "Kayu_Muda", (1, 0, 0))
    m.tint = 0
    for y in (-42, 42):
        m.box((-4.5, y - 4, -48), (4.5, y + 4, 48), "Logam", grain=2)
        for z in (-34, 0, 34):
            m.ball((4.8, y, z), (1.4, 2.4, 2.4), "Besi", 10, 6), m.ball((-4.8, y, z), (1.4, 2.4, 2.4), "Besi", 10, 6)
    m.build(0.6)


def tiang_roda():
    """Dua kaki penyangga porosnya, dan tangga di sisi tepian sampai ke puncak roda. Titik asal di poros."""
    m = Model("SM_TiangRoda")
    for y in (-112, 112):
        for s in (-1, 1):
            m.tint = rng.random()
            m.beam((s * 190, y, -660), (s * 12, y, 26), 30, 24, "Kayu")
        m.beam((-128, y, -400), (128, y, -400), 20, 16, "Kayu", (0, 1, 0))
        m.box((-30, y - 16, -26), (30, y + 16, 22), "Besi")
        for s in (-1, 1):
            m.blob((s * 190, y, -610), (60, 46, 34), "Batu", 3.2, 14, 8, 0.15)
    for x in (-24, 24):
        m.beam((x, -190, -402), (x, -136, 478), 8, 7, "Kayu")
    for k in range(27):
        t = k / 26
        y, z = -190 + 54 * t, -386 + 848 * t
        m.tint = rng.random()
        m.beam((-27, y, z), (27, y, z), 5, 5, "Kayu_Muda")
    m.beam((-24, -140, 410), (-24, -112, 20), 7, 7, "Kayu"), m.beam((24, -140, 410), (24, -112, 20), 7, 7, "Kayu")
    m.build(0.8)


def timbang():
    """Papan jembatannya. Titik asal di sumbu tengah, papannya di sepanjang Y."""
    m = Model("SM_JembatanTimbang")
    half = PANJANG / 2
    for i in range(43):
        y = -half + (i + 0.5) * PANJANG / 43
        m.tint = rng.random()
        m.box((-64 + rng.uniform(-3, 3), y - 18.4, -6), (64 + rng.uniform(-3, 3), y + 18.4, 0), "Papan", grain=0)
    for x in (-46, 46):
        m.beam((x, -half, -15), (x, half, -15), 15, 17, "Kayu")
    posts = np.linspace(-half + 30, half - 30, 8)
    for x in (-62, 62):
        for y in posts:
            m.box((x - 4, y - 4, -14), (x + 4, y + 4, 88), "Kayu", grain=2)
        rope = []
        for a, b in zip(posts, posts[1:]):
            rope += [(x, a + (b - a) * k, 82 - 15 * math.sin(math.pi * k)) for k in np.linspace(0, 1, 9)[:-1]]
        m.tube(rope + [(x, posts[-1], 82)], 2.4, "Rafia", 7)
    # Lengan ember di ujung dekat.
    m.beam((-46, -half + 20, -12), (-150, -half + 20, -6), 14, 14, "Kayu")
    m.build(0.6)
    m = Model("SM_TiangTimbang")
    for x in (-88, 88):
        for s in (-1, 1):
            m.beam((x, s * 120, -260), (x, s * 8, 2), 24, 20, "Kayu")
        m.blob((x, 0, -235), (70, 170, 40), "Batu", 3.2, 16, 8, 0.15)
    m.tube([(-104, 0, -18), (104, 0, -18)], 9, "Besi", 16)
    m.build(0.8)
    # Ember di ujung lengannya: titik asal di tali gantungnya.
    m = Model("SM_EmberTimbang")
    m.tube([(0, 0, 0), (0, 0, -34)], 2.2, "Rafia", 7)
    m.tube([(-40 * math.cos(a), 0, -72 + 38 * math.sin(a)) for a in np.linspace(0, math.pi, 13)], 2.0, "Besi", 8)
    m.lathe([(0, -168), (33, -168), (41, -72), (43, -70), (39, -70), (31, -164), (0, -164)], "Papan", 26)
    for z, r in ((-150, 35.6), (-90, 40.6)):
        m.lathe([(r - 1, z - 4), (r + 1.4, z - 4), (r + 1.8, z + 4), (r - 0.6, z + 4)], "Besi", 26)
    m.build(0.4)
    m = Model("SM_IsiEmber")
    m.lathe([(0, 0), (36, 0)][::-1], "M_Air", 26)
    m.build(0)


def pusaran():
    """Buih pusaran, rebah di permukaan air dan diputar di game."""
    m = Model("SM_Pusaran")
    for arm in range(5):
        rows = []
        for t in np.linspace(0, 1, 26):
            a, r = arm * TAU / 5 + t * 4.6, 240 * (1 - t) ** 0.8 + 16
            w = 9 * math.sin(math.pi * min(t * 1.2 + 0.06, 1)) + 1
            rows.append([((r - w) * math.cos(a), (r - w) * math.sin(a), 2 - 20 * t * t), ((r + w) * math.cos(a), (r + w) * math.sin(a), 2 - 20 * t * t)])
        m.sheet(rows, "Kain_Putih")
    m.lathe([(0, -34), (20, -24), (52, -9), (120, -1), (250, 0.6)], "M_Air", 40)
    m.build(0)


def gerobak():
    """Gerobak yang terbalik di teratai. Titik asal di tepi yang jadi engselnya, badannya ke X+."""
    m = Model("SM_Gerobak")
    for k in range(6):
        m.tint = rng.random()
        m.box((4, -66 + k * 22, 62), (186, -45.4 + k * 22, 67), "Papan", grain=0)
    for y in (-68, 64):
        for k in range(2):
            m.tint = rng.random()
            m.box((0, y, 8 + k * 27), (190, y + 5, 34 + k * 27), "Cat_Hijau", grain=0)
    for x in (0, 185):
        m.box((x, -66, 8), (x + 5, 66, 60), "Cat_Hijau", grain=1)
    m.tube([(95, -92, 88), (95, 92, 88)], 5, "Besi", 12)
    for s in (-1, 1):
        y = s * 86
        ring = [(95 + 46 * math.cos(a), y, 88 + 46 * math.sin(a)) for a in np.linspace(0, TAU, 33)]
        m.tube(ring, 5.4, "Kayu", 9)
        m.lathe([(0, y - 7), (10, y - 7), (10, y + 7), (0, y + 7)], "Kayu", 16, (95, 0, 88), 1)
        for i in range(8):
            a = TAU * i / 8
            m.beam((95 + 8 * math.cos(a), y, 88 + 8 * math.sin(a)), (95 + 44 * math.cos(a), y, 88 + 44 * math.sin(a)), 5, 4, "Kayu", (0, 1, 0))
    for y in (-40, 40):
        m.beam((186, y, 58), (290, y * 0.9, 20), 7, 7, "Kayu")
    m.build(0.6)


def kecil():
    # Galah berkait besi. Batangnya di sepanjang X, titik asal di genggaman.
    m = Model("SM_Gancu")
    m.tube([(-90, 0, 0), (0, 0, 0.6), (90, 0, 0), (168, 0, -1)], [2.6, 2.4, 2.1, 1.8], "Bambu", 12)
    for x in (-60, -10, 45, 100):
        m.tube([(x - 1.2, 0, 0.3), (x + 1.2, 0, 0.3)], 2.9, "Bambu", 12)
    m.tube([(160, 0, -1), (182, 0, 0), (192, 0, -7), (189, 0, -17), (178, 0, -19)], [1.6, 1.5, 1.3, 1.1, 0.5], "Besi", 9)
    for x in (161, 164, 167):
        m.tube([(x + 2.4 * 0, 2.6 * math.cos(a), 2.6 * math.sin(a) - 0.8) for a in np.linspace(0, TAU, 13)], 0.7, "Rafia", 5)
    m.build(0.2)
    # Joran bambu yang ditinggal, dengan lonceng kecil di ujungnya.
    m = Model("SM_JoranLonceng")
    m.tube([(0, 0, -10), (30, 0, 90), (80, 0, 170), (150, 0, 205), (196, 0, 196)], [3, 2.6, 2.0, 1.3, 0.8], "Bambu", 9)
    m.tube([(196, 0, 196), (210, 0, 60), (216, 0, -58)], 0.35, "Kain_Putih", 5)
    m.lathe([(1.2, 0), (4, -1.5), (5.2, -8), (7.4, -12), (6.4, -12), (4.4, -8), (0.6, -2)][::-1], "Logam", 16, (188, 0, 197))
    m.ball((188, 0, 185), (1.8, 1.8, 1.8), "Besi", 10, 6)
    m.build(0.1)
    # Sarang gagak di atas tebing.
    m = Model("SM_SarangGagak")
    for i in range(70):
        a = rng.uniform(0, TAU)
        r, z = rng.uniform(48, 66), rng.uniform(0, 26)
        d = np.array((math.cos(a), math.sin(a), 0)) * r
        s = np.array((-math.sin(a), math.cos(a), rng.uniform(-0.3, 0.3))) * rng.uniform(26, 46)
        m.tint = rng.random()
        m.tube([tuple(d - s + (0, 0, z)), tuple(d * 1.06 + (0, 0, z + 2)), tuple(d + s + (0, 0, z))], [1.0, 1.6, 0.8], "Kulit_Kayu", 5)
    m.lathe([(0, 2), (46, 6), (58, 16)], "Jerami", 22)
    m.build(0)
    # Keran di loteng: pipa besi dari dinding miringnya dan roda pemutar. Rodanya terpisah.
    m = Model("SM_KeranLoteng")
    m.tube([(0, 70, 10), (0, 40, 40), (0, 6, 60), (0, 0, 96)], [7, 7, 7, 7], "Logam", 16)
    m.tube([(0, 0, 96), (0, 0, 120)], 10, "Besi", 18)
    m.tube([(0, 0, 108), (0, -26, 108)], 3.4, "Besi", 12)
    m.tube([(0, 0, 120), (0, 14, 150), (0, 60, 176)], 7, "Logam", 16)
    m.box((-26, 52, 2), (26, 74, 8), "Papan", grain=0)
    m.build(0.3)
    m = Model("SM_KeranLotengRoda")
    m.tube([(21 * math.cos(a), 0, 21 * math.sin(a)) for a in np.linspace(0, TAU, 33)], 2.6, "Cat_Merah", 10)
    for i in range(5):
        a = TAU * i / 5
        m.tube([(4 * math.cos(a), 0, 4 * math.sin(a)), (20 * math.cos(a), 0, 20 * math.sin(a))], 1.8, "Cat_Merah", 8)
    m.lathe([(0, -5), (6, -5), (7, -2), (7, 3), (0, 3)], "Besi", 16, axis=1)
    m.build(0.2)
    # Jejak kaki kucing yang basah.
    m = Model("SM_JejakBasah")
    for step in range(9):
        x, y = step * 34, 9 * (1 if step % 2 else -1)
        for dx, dy, rx, ry in ((0, 0, 6.0, 6.6), (9, -6, 2.4, 2.4), (11.5, 0, 2.6, 2.4), (9, 6, 2.4, 2.4)):
            m.lathe([(rx, 0.5), (rx * 0.6, 1.0), (0, 1.1)], "Hitam", 14, (x + dx, y + dy, 0))
    m.build(0)


def tulis():
    """Garis tebing dan letak tumbuhan untuk RdtConfluence.cpp."""
    line = garis()
    names = ["SM_Pohon_A", "SM_Pohon_B", "SM_Semak_A", "SM_Semak_B", "SM_Batu_A", "SM_Batu_B", "SM_Rumput_A", "SM_Rumput_B", "SM_Rumput_C"]
    dense = rapat(line, 40)
    out = []

    def add(kind, x, y, z, size):
        out.append((kind, x, y, z, rng.uniform(0, 360), size))

    def jarak(x, y):
        return np.hypot(dense[:, 0] - x, dense[:, 1] - y).min()
    # Tajuk beringin.
    for i in range(40):
        a, r = TAU * i / 40 * 2.4, 90 + 560 * math.sqrt((i + 0.5) / 40)
        add(2, r * math.cos(a), -520 + r * math.sin(a), ATAS + 690 + 190 * (1 - (r / 650) ** 2) + rng.uniform(-40, 40), rng.uniform(3.4, 4.6))
    # Kaki tebing: batu dan semak, kecuali di dua tempat memanjat.
    for x, y in dense[::5]:
        if (abs(x) < 480 and abs(y) < 60) or (x > 3850 and 560 < y < 1460) or abs(x) > 5200:
            continue
        i = np.hypot(dense[:, 0] - x, dense[:, 1] - y).argmin()
        d = dense[min(i + 1, len(dense) - 1)] - dense[max(i - 1, 0)]
        d /= np.linalg.norm(d)
        off = rng.uniform(75, 120)
        px, py = x - d[1] * off, y + d[0] * off
        if kolam(px, py) < 40 or py > 2150:
            continue
        add(int(rng.choice([2, 3, 4, 5])), px, py, float(tanah(px, py)) - 6, rng.uniform(0.7, 1.25))
    # Di atas tebing dan di seberang: pepohonan.
    count = 0
    while count < 58:
        x, y = rng.uniform(-6500, 7500), rng.uniform(-2600, -160)
        if (abs(x) < 900 and y > -1500):
            continue
        base = np.interp(x, line[:, 0], line[:, 1])
        d = -y + 0.0
        if y > base - 170 or abs(x) > 3300:
            continue
        add(int(rng.random() < 0.5), x, y, ATAS - 8 + (0 if d < 900 else 0.10 * (d - 900)), rng.uniform(0.85, 1.5))
        count += 1
    count = 0
    while count < 120:
        x, y = rng.uniform(-8000, 8500), rng.uniform(4350, 9500)
        if y < seberang(x) + 170 or (abs(x - 3000) < 420 and y < 5200):
            continue
        add(int(rng.random() < 0.5) if rng.random() < 0.6 else int(rng.choice([2, 3, 4])), x, y, float(tanah(x, y)) - 8, rng.uniform(0.8, 1.6))
        count += 1
    # Rumput di tepian, jauh dari setapak.
    count = 0
    while count < 620:
        x, y = rng.uniform(-3400, 3850), rng.uniform(80, 2170)
        if kolam(x, y) < 25 or jarak(x, y) < 60 or abs(x) < 130 or abs(y - 1980) < 110 or math.hypot(x, y - 1450) < 130 or math.hypot(x - 1080, y - 1640) < 130:
            continue
        add(int(rng.integers(6, 9)), x, y, float(tanah(x, y)) - 2, rng.uniform(0.8, 1.35))
        count += 1
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "RumahDiTangan", "RdtConfluencePlan.inl")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Dibuat Tools/buat_tempuran.py. Jangan diubah tangan.\n")
        f.write("static const TCHAR* const ConfluencePlantNames[] = {" + ", ".join(f'TEXT("{n}")' for n in names) + "};\n")
        f.write("static const FVector2D ConfluenceCliff[] = {" + ", ".join(f"FVector2D({x:.0f}.0, {y:.0f}.0)" for x, y in line) + "};\n")
        f.write("struct FConfluencePlant { uint8 Kind; float X, Y, Z, Yaw, Size; };\nstatic const FConfluencePlant ConfluencePlants[] = {\n")
        for kind, x, y, z, yaw, size in out:
            f.write(f"\t{{{kind}, {x:.0f}.0f, {y:.0f}.0f, {z:.0f}.0f, {yaw:.0f}.0f, {size:.2f}f}},\n")
        f.write("};\n")
    print("TUMBUHAN", len(out))


MADE = {"medan": medan, "tebing": tebing, "beringin": beringin, "akar": akar_tebing, "pegangan": pegangan, "dudukan": dudukan, "pipa": pipa, "roda": roda, "tiang": tiang_roda, "timbang": timbang, "pusaran": pusaran, "gerobak": gerobak, "kecil": kecil, "tulis": tulis}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
