"""Membuat gua Mata Air Kakek: guanya, isinya, dan semua yang bergerak di dalamnya, serta dua lubangnya di halaman.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_sumber.py -- semua   (atau nama fungsinya, dipisah koma)
Letaknya ada di denah.py dan RdtSpringRules.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model
from buat_lembah import tebing_batu
from buat_model import leaf_cluster

rng = np.random.default_rng(1945)
TAU = 2 * math.pi
X0, X1, Y0, Y1, HIGH = denah.SUMBER
S0, S1, RISE = denah.SUMBER_SUMUR
RAIL_Y, RAIL_Z = denah.SUMBER_REL
LOW, CAP = -170.0, RISE + 120.0


def mushroom(m, at, r, tall, mat):
    x, y, z = at
    m.lathe([(r * 0.34, 0), (r * 0.24, tall * 0.6), (r * 0.3, tall)], "Kain_Putih", 10, at)
    m.lathe([(r * 0.3, tall * 0.92), (r, tall * 0.9), (r * 1.02, tall * 0.98), (r * 0.8, tall + r * 0.42), (r * 0.4, tall + r * 0.66), (0, tall + r * 0.72)], mat, 18, at)


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3 - 2 * t)


class Rock:
    """Tonjolan dinding batu sebagai fungsi letak saja. Dua bidang yang bertemu di satu rusuk selalu mendapat titik yang sama, jadi tidak ada celah."""

    def __init__(self):
        low, high = np.array((X0 - 80, Y0 - 80, LOW - 60)), np.array((X1 + 80, Y1 + 80, CAP + 80))
        cell = 128.0
        grid = np.stack(np.meshgrid(*[np.arange(a, b, cell) for a, b in zip(low, high)], indexing="ij"), -1).reshape(-1, 3)
        self.seeds = grid + rng.uniform(-0.46, 0.46, grid.shape) * cell
        self.out = rng.uniform(4, 34, len(grid))
        self.wave = rng.uniform(0, TAU, 9)

    def __call__(self, p):
        p = np.array(p, float)
        near = np.nonzero((np.abs(self.seeds - p) < 230).all(1))[0]
        d = np.linalg.norm((self.seeds[near] - p) * (1.0, 1.0, 1.35), axis=1)
        i, j = np.argpartition(d, 1)[:2]
        if d[i] > d[j]:
            i, j = j, i
        gap = d[j] - d[i]
        own = 1 - 0.5 * math.exp(-gap / 26.0)
        push = self.out[near[i]] * own + self.out[near[j]] * (1 - own) + 12 * (1 - math.exp(-gap / 40.0)) - 17 * math.exp(-(gap / 15.0) ** 2)
        x, y, z = p
        w = self.wave
        push += 9 * math.sin(x * 0.011 + w[0]) * math.sin(z * 0.013 + y * 0.009 + w[1]) + 2.2 * math.sin(x * 0.07 + w[2]) * math.sin(y * 0.063 + z * 0.081 + w[3])
        # Ke arah poros guanya. Di atas, ke arah poros sumurnya.
        up = smooth(HIGH - 40, HIGH + 90, z)
        axis = np.array((min(max(x, X0 + 150), X1 - 150), 160.0, 240.0)) * (1 - up) + np.array(((S0 + S1) / 2, 160.0, min(z, CAP - 160.0))) * up
        way = axis - p
        return p + way / max(np.linalg.norm(way), 1.0) * push


def skin(m, rock, corner, u, v, normal, mat, part, step=42.0):
    """Bidang yang dipecah kecil dan ditonjolkan seperti batu."""
    corner, u, v = (np.array(a, float) for a in (corner, u, v))
    nu, nv = (max(1, round(np.linalg.norm(a) / step)) for a in (u, v))
    pts = [[rock(corner + u * i / nu + v * j / nv) for j in range(nv + 1)] for i in range(nu + 1)]
    for i in range(nu):
        for j in range(nv):
            face = [pts[i][j], pts[i + 1][j], pts[i + 1][j + 1], pts[i][j + 1]]
            if np.dot(np.cross(u, v), normal) > 0:
                face.reverse()
            for tri in ((face[0], face[1], face[2]), (face[0], face[2], face[3])):
                m.poly([tuple(p) for p in tri], mat, part)


def gua():
    m = Model("SM_Gua")
    rock = Rock()
    part = m.begin(grain=0, size=0)
    m.parts[part]["size"] = 0.01
    m.parts[part]["halus"] = True
    long, wide, tall = X1 - X0, Y1 - Y0, HIGH - LOW
    mat = "Batu_Gua"
    skin(m, rock, (X0, Y0, LOW), (long, 0, 0), (0, 0, tall), (0, 1, 0), mat, part)
    skin(m, rock, (X0, Y1, LOW), (long, 0, 0), (0, 0, tall), (0, -1, 0), mat, part)
    skin(m, rock, (X0, Y0, LOW), (0, wide, 0), (0, 0, tall), (1, 0, 0), mat, part)
    skin(m, rock, (X1, Y0, LOW), (0, wide, 0), (0, 0, tall), (-1, 0, 0), mat, part)
    skin(m, rock, (X0, Y0, LOW), (long, 0, 0), (0, wide, 0), (0, 0, 1), mat, part, 120)
    # Langit-langitnya berlubang di mulut sumur. Titik pecahannya harus sama di kedua sisi rusuknya.
    skin(m, rock, (X0, Y0, HIGH), (S0 - X0, 0, 0), (0, wide, 0), (0, 0, -1), mat, part)
    skin(m, rock, (S1, Y0, HIGH), (X1 - S1, 0, 0), (0, wide, 0), (0, 0, -1), mat, part)
    up = CAP - HIGH
    skin(m, rock, (S0, Y0, HIGH), (S1 - S0, 0, 0), (0, 0, up), (0, 1, 0), mat, part)
    skin(m, rock, (S0, Y1, HIGH), (S1 - S0, 0, 0), (0, 0, up), (0, -1, 0), mat, part)
    skin(m, rock, (S0, Y0, HIGH), (0, wide, 0), (0, 0, up), (1, 0, 0), mat, part)
    skin(m, rock, (S1, Y0, HIGH), (0, wide, 0), (0, 0, up), (-1, 0, 0), mat, part)
    skin(m, rock, (S0, Y0, CAP), (S1 - S0, 0, 0), (0, wide, 0), (0, 0, -1), mat, part)
    # Dinding samping dan langit-langit memakai jumlah pecahan yang berbeda di sepanjang X, jadi sambungannya ditutup bibir batu.
    for y, s in ((Y0, 1), (Y1, -1)):
        for x in np.arange(X0 + 20, X1, 74):
            if S0 - 30 < x < S1 + 30:
                continue
            m.tint = rng.random()
            m.blob((x, y + s * 22, HIGH - 16), (56, 44, 34), mat, 2.6, 12, 7, 0.2)
        for x in np.arange(S0, S1 + 40, 74):
            m.tint = rng.random()
            m.blob((x, y + s * 20, HIGH + 4), (54, 40, 32), mat, 2.6, 12, 7, 0.2)
    m.tint = 0
    t = 60
    for lo, hi in (((X0 - t, Y0 - t, LOW), (X1 + t, Y0 + 6, CAP)), ((X0 - t, Y1 - 6, LOW), (X1 + t, Y1 + t, CAP)), ((X0 - t, Y0, LOW), (X0 + 6, Y1, HIGH)), ((X1 - 6, Y0, LOW), (X1 + t, Y1, HIGH)),
                   ((X0, Y0, HIGH - 6), (S0 + 6, Y1, CAP)), ((S1 - 6, Y0, HIGH - 6), (X1 + t, Y1, CAP)), ((S0, Y0, CAP - 6), (S1, Y1, CAP + t)), ((X0, Y0, LOW - t), (X1, Y1, LOW + 6))):
        m.hull(lo, hi)
    return m.build(0)


def spike(m, at, long, r, mat="Batu_Gua", down=True):
    """Batu runcing dari langit-langit atau dari dasar air."""
    n = 7
    bend = rng.normal(0, 0.05, 2)
    pts, rad = [], []
    for k in range(n):
        t = k / (n - 1)
        z = at[2] + (-1 if down else 1) * long * t
        pts.append((at[0] + bend[0] * long * t * t, at[1] + bend[1] * long * t * t, z))
        rad.append(max(0.8, r * (1 - t) ** 0.8 * (1 + 0.13 * math.sin(k * 2.3 + at[0])) + (r * 0.55 if k == 0 else 0)))
    m.tint = rng.random()
    m.tube(pts, rad, mat, 11)
    m.tint = 0


def crystal(m, at, way, long, r, mat):
    a, d = np.array(at, float), np.array(way, float)
    d /= np.linalg.norm(d)
    m.tube([tuple(a - d * 6), tuple(a + d * long * 0.78), tuple(a + d * long)], [r, r * 0.92, 0.3], mat, 6)


def lantern(m, x, y, z):
    """Lampu minyak Kakek. z = gantungannya."""
    m.tube([(x - 6, y, z - 12), (x - 5, y, z - 4), (x, y, z), (x + 5, y, z - 4), (x + 6, y, z - 12)], 0.6, "Besi", 6)
    m.lathe([(0, z - 9), (3, z - 10), (7, z - 13), (7.4, z - 14)][::-1], "Besi", 16, (x, y, 0))
    m.lathe([(4.8, z - 32), (6.4, z - 24), (5.0, z - 14)], "Lampu_Kecil", 16, (x, y, 0))
    m.lathe([(0, z - 38), (7.4, z - 38), (7.6, z - 34), (5.6, z - 32), (0, z - 31.8)], "Besi", 16, (x, y, 0))


def post(m, x, y, z, tall, arm=(0, 0)):
    """Tiang kayu dengan lampu di lengannya."""
    m.box((x - 5, y - 5, z - 14), (x + 5, y + 5, z + tall), "Kulit_Kayu")
    ax, ay = arm
    m.beam((x, y, z + tall - 10), (x + ax, y + ay, z + tall - 4), 5, 5, "Kulit_Kayu")
    m.beam((x, y, z + tall - 42), (x + ax * 0.7, y + ay * 0.7, z + tall - 8), 4, 4, "Kulit_Kayu")
    lantern(m, x + ax, y + ay, z + tall - 7)


def peti(m, x, y, z, a, b, tall, turn):
    """Peti papan tempat duduk: empat sisi berbilah dan tutupnya."""
    c, d = math.cos(turn), math.sin(turn)
    at = lambda u, v, h: (x + u * c - v * d, y + u * d + v * c, z + h)
    for v in (-1, 1):
        for k in range(3):
            m.tint = rng.random()
            m.beam(at(-a / 2, v * b / 2, tall * (k + 0.5) / 3.2), at(a / 2, v * b / 2, tall * (k + 0.5) / 3.2), 1.8, tall / 3.5, "Papan", (0, 0, 1))
            m.beam(at(v * a / 2, -b / 2, tall * (k + 0.5) / 3.2), at(v * a / 2, b / 2, tall * (k + 0.5) / 3.2), 1.8, tall / 3.5, "Papan", (0, 0, 1))
    for k in range(3):
        m.tint = rng.random()
        v = (k - 1) * b / 3
        m.beam(at(-a / 2 - 2, v, tall - 1.2), at(a / 2 + 2, v, tall - 1.2), b / 3.15, 2.4, "Kayu", (0, 0, 1))
    m.tint = 0


def cangkir(m, x, y, z, turn):
    """Cangkir seng bergagang."""
    m.lathe([(0, z + 0.4), (3.6, z + 0.4), (4.0, z + 1.0), (4.3, z + 8.0), (4.7, z + 8.5), (3.9, z + 8.4), (3.5, z + 1.6), (0, z + 1.4)], "Blirik", 20, (x, y, 0))
    c, d = math.cos(turn), math.sin(turn)
    m.tube([(x + c * r, y + d * r, z + h) for r, h in ((4.2, 7.0), (7.4, 6.6), (7.8, 4.2), (6.4, 2.4), (4.0, 2.2))], 0.6, "Besi", 8)


def cangkul(m, foot, top, kain=False):
    """Cangkul yang diletakkan: mata besinya bertumpu di tanah, ujung gagangnya di atas peti. kain membalut gagangnya dengan kain Nenek."""
    foot, top = np.array(foot, float), np.array(top, float)
    way = (top - foot) / np.linalg.norm(top - foot)
    m.tube([tuple(foot), tuple(top)], 1.9, "Kayu_Muda", 10)
    out = np.array((0.0, 0.0, -1.0))
    out -= way * np.dot(out, way)
    out /= np.linalg.norm(out)
    m.tube([tuple(foot - way * 3), tuple(foot + way * 5)], 3.0, "Besi", 12)
    m.beam(tuple(foot), tuple(foot + out * 20 + way * 7), 17, 1.4, "Besi", tuple(way))
    if kain:
        a, b = foot + way * 34, foot + way * 60
        m.tube([tuple(a + (b - a) * t) for t in np.linspace(0, 1, 9)], [2.6 + 0.35 * (k % 2) for k in range(9)], "Kain_Merah", 12)
        m.tube([tuple(b), tuple(b + (2, 3, -5)), tuple(b + (3, 4, -14))], [1.5, 1.2, 0.5], "Kain_Merah", 8)


def isi_gua():
    m = Model("SM_IsiGua")
    for i, (x, y, a, b, top) in enumerate(denah.SUMBER_PIJAKAN):
        m.tint = 0.25 + 0.1 * (i % 3)
        if top < 0:
            # Batu loncatan yang sudah ambruk: tinggal bongkahan yang menyembul dari air.
            for k in range(4):
                m.blob((x + rng.uniform(-46, 46), y + rng.uniform(-44, 44), rng.uniform(-26, -4)), (rng.uniform(20, 34), rng.uniform(18, 30), rng.uniform(16, 26)), "Batu", 2.4, 12, 8, 0.24)
            continue
        tebing_batu(m, x - a, x + a, y - b, y + b, top, "Batu")
        m.hull((x - a, y - b, -60), (x + a, y + b, top))
    m.tint = 0
    # Tangga dari pintu tanah di halaman, dan barang Kakek di kakinya.
    lx, ly = -236, 196
    for s in (-1, 1):
        m.tube([(lx, ly + s * 21, 56), (lx - 14, ly + s * 21, HIGH + 10)], 3.2, "Kulit_Kayu", 9)
    for k in range(19):
        z = 84 + k * 28.5
        m.tint = rng.random()
        m.tube([(lx - 14 * (z - 56) / 574, ly - 25, z), (lx - 14 * (z - 56) / 574, ly + 25, z + rng.uniform(-1.5, 1.5))], 2.3, "Kayu_Muda", 8)
    m.tint = 0
    m.box((-214, 150, 60), (-150, 204, 96), "Papan")
    m.box((-210, 154, 96), (-154, 200, 99), "Kayu")
    lantern(m, -182, 178, 137)
    # Sekop dan beliung bersandar di peti.
    m.tube([(-146, 190, 61), (-176, 206, 168)], 1.7, "Kayu_Muda", 9)
    m.blob((-143, 188, 66), (2.4, 9, 12), "Besi", 3.0, 12, 7)
    m.tube([(-130, 206, 61), (-166, 214, 150)], 1.8, "Kayu_Muda", 9)
    m.tube([(-172, 192, 143), (-166, 214, 151), (-164, 236, 143)], [0.6, 2.4, 0.6], "Besi", 8)

    # Rel kerekan: balok kayu berlapis besi, disangga lengan dari dinding.
    for x in np.arange(-150, 2700, 190):
        m.tint = rng.random()
        m.box((x, RAIL_Y - 7, RAIL_Z - 16), (min(x + 189.4, 2726), RAIL_Y + 7, RAIL_Z - 2), "Kayu")
    m.tint = 0
    m.box((-150, RAIL_Y - 2.2, RAIL_Z - 2), (2726, RAIL_Y + 2.2, RAIL_Z), "Besi")
    m.box((2716, RAIL_Y - 9, RAIL_Z - 2), (2730, RAIL_Y + 9, RAIL_Z + 20), "Kulit_Kayu")
    for x in np.arange(-110, 2720, 283):
        m.tint = rng.random()
        m.beam((x, Y0 + 4, RAIL_Z - 23), (x, RAIL_Y + 12, RAIL_Z - 21), 12, 12, "Kulit_Kayu")
        m.beam((x, Y0 + 4, RAIL_Z - 140), (x, RAIL_Y - 26, RAIL_Z - 26), 9, 9, "Kulit_Kayu")
        m.blob((x, Y0 + 30, RAIL_Z - 144), (26, 24, 22), "Batu", 2.4, 12, 7, 0.2)
        for z in (RAIL_Z - 12, RAIL_Z - 3):
            m.tube([(x - 7, RAIL_Y - 9, z), (x + 7, RAIL_Y - 9, z)], 1.3, "Rotan", 6)
    m.tint = 0

    # Yang tertinggal di tiga tempat Kakek menggali: alat, cangkir, dan balsem. Ceritanya dibaca dari barangnya.
    x, y, z = denah.SUMBER_GALIAN[0]
    peti(m, x, y - 8, z, 46, 34, 30, 0.25)
    lantern(m, x - 12, y - 12, z + 68)
    cangkir(m, x + 13, y - 15, z + 30, 0.6)
    cangkul(m, (x - 96, y + 18, z + 18), (x + 16, y + 1, z + 33))
    x, y, z = denah.SUMBER_GALIAN[1]
    peti(m, x, y - 8, z, 58, 34, 28, -0.2)
    lantern(m, x - 20, y - 14, z + 66)
    for k, (dx, dy, up) in enumerate(((-4, -12, 0), (6, -13, 0), (16, -12, 0), (1, -12.5, 1), (11, -12.5, 1), (6, -12.5, 2), (18, 3, 0))):
        m.tint = 0.2 * (k % 4)
        cx, cy, cz = x + dx, y + dy, z + 28 + up * 5.2
        m.lathe([(0, cz), (4.4, cz), (4.4, cz + 3.4), (0, cz + 3.4)], "Cat_Hijau", 18, (cx, cy, 0))
        m.lathe([(0, cz + 3.4), (4.7, cz + 3.4), (4.7, cz + 5.0), (4.2, cz + 5.2), (0, cz + 5.2)], "Kaleng", 18, (cx, cy, 0))
    m.tint = 0
    cangkir(m, x + 23, y - 14, z + 28, 2.4)
    cangkul(m, (x - 116, y + 16, z + 18), (x - 6, y + 2, z + 31))
    x, y, z = denah.SUMBER_GALIAN[2]
    peti(m, x - 26, y - 10, z, 42, 34, 30, 0.12)
    peti(m, x + 30, y - 6, z, 40, 32, 26, -0.3)
    lantern(m, x - 34, y - 16, z + 68)
    cangkir(m, x - 14, y - 19, z + 30, 0.4)
    cangkir(m, x + 24, y - 6, z + 26, 2.8)
    cangkul(m, (x - 124, y + 6, z + 18), (x - 12, y - 4, z + 33))
    cangkul(m, (x - 106, y + 38, z + 18), (x - 16, y + 4, z + 33), kain=True)

    # Tiang lampu di teras-teras Kakek.
    post(m, 1400, 218, 60, 150, (-22, 0))
    post(m, 1610, 226, 230, 142, (22, 0))
    post(m, 2985, 214, 60, 150, (-22, 0))

    # Penyangga gua: dua tiang dan satu palang, diikat.
    for x in (1180, 2232):
        top = 470
        for y in (-232, 290):
            m.tube([(x, y, -40), (x + 3, y, top)], [12, 10.5], "Kulit_Kayu", 11)
            m.beam((x, y, top - 90), (x, y + (70 if y < 0 else -70), top - 8), 10, 10, "Kulit_Kayu", (1, 0, 0))
        m.tube([(x + 2, -272, top + 4), (x + 2, 330, top + 8)], 12, "Kulit_Kayu", 11)
        for y in (-232, 290):
            for k in range(4):
                m.lathe([(13.5, -1.7), (14.6, 0), (13.5, 1.7)], "Rotan", 14, (x + 2, y, top - 14 - k * 4))

    # Batu runcing. Jalur rumah dan jalur Damar dibiarkan kosong.
    for _ in range(170):
        x, y = rng.uniform(X0 + 40, X1 - 40), rng.uniform(Y0 + 30, Y1 - 30)
        if S0 - 60 < x < S1 + 60 or (abs(x + 236) < 90 and abs(y - 196) < 90):
            continue
        near = -220 < y < 290
        spike(m, (x, y, HIGH - 6), rng.uniform(40, 120) if near else rng.uniform(70, 330), rng.uniform(9, 17) if near else rng.uniform(14, 30))
    for _ in range(46):
        x, y = rng.uniform(X0 + 60, X1 - 60), rng.uniform(330, Y1 - 40)
        spike(m, (x, y, -60), rng.uniform(80, 250), rng.uniform(16, 38), down=False)
    for _ in range(26):
        x = rng.uniform(X0 + 60, 2400)
        spike(m, (x, rng.uniform(-285, -245), -60), rng.uniform(70, 170), rng.uniform(12, 24), down=False)

    # Yang menyala sendiri: jamur di pijakan dan dinding, kristal di seberang air.
    for x, y, a, b, top in denah.SUMBER_PIJAKAN[:8]:
        if top < 0:
            continue
        for _ in range(3):
            t = rng.uniform(0.15, 0.9) * math.pi if rng.random() < 0.5 else rng.uniform(1.1, 1.9) * math.pi
            px, py = x + (a - 12) * math.cos(t), y + (b - 12) * math.copysign(1, math.sin(t))
            mushroom(m, (px, py, top - 1), rng.uniform(5, 9), rng.uniform(8, 16), "Nyala_Toska")
    for _ in range(64):
        x, z = rng.uniform(X0 + 60, 2420), rng.uniform(20, 300)
        y, out = (Y0 + 26, 1) if rng.random() < 0.55 else (Y1 - 26, -1)
        r = rng.uniform(8, 20)
        m.blob((x, y, z), (r, r * 0.85, r * 0.26), "Nyala_Toska", 2.2, 16, 7)
        m.blob((x + r * 1.3, y - out * 4, z + r * 0.8), (r * 0.6, r * 0.5, r * 0.17), "Nyala_Toska", 2.2, 14, 7)
    for cx, cy, cz, n, mat in ((480, 520, 6, 9, "Nyala_Ungu"), (1040, 470, 0, 8, "Nyala_Toska"), (1560, 545, 10, 10, "Nyala_Ungu"), (2050, 500, 0, 8, "Nyala_Toska"), (760, -262, 40, 7, "Nyala_Ungu"), (1500, -268, 60, 7, "Nyala_Toska"),
                               (2600, 560, 0, 8, "Nyala_Ungu"), (30, 540, 0, 8, "Nyala_Toska")):
        m.blob((cx, cy, cz - 14), (58, 46, 26), "Batu", 2.6, 14, 8, 0.2)
        for _ in range(n):
            a = rng.uniform(0, TAU)
            crystal(m, (cx + 26 * math.cos(a) * rng.random(), cy + 20 * math.sin(a) * rng.random(), cz), (0.75 * math.cos(a), 0.6 * math.sin(a), rng.uniform(0.7, 1.4)), rng.uniform(30, 92), rng.uniform(5, 11), mat)

    # Kristal kecil di dinding sumur, makin jarang ke atas, dan tangga besi tua yang sudah putus.
    for k in range(64):
        z = HIGH + 40 + (RISE - HIGH - 60) * (k / 64) ** 1.2
        y, s = (Y0 + 30, 1) if k % 3 else (Y1 - 30, -1)
        x = rng.uniform(S0 + 60, S1 - 60)
        for _ in range(3):
            crystal(m, (x + rng.uniform(-16, 16), y, z + rng.uniform(-10, 10)), (rng.uniform(-0.6, 0.6), s, rng.uniform(-0.1, 0.9)), rng.uniform(18, 46), rng.uniform(4, 8), "Nyala_Toska" if k % 2 else "Nyala_Ungu")
    for k in range(int((RISE - 740) / 56)):
        z = 760 + k * 56
        if k % 11 not in (3, 4, 8):
            m.tube([(2726, Y0 + 14, z), (2726, Y0 + 44, z), (2774, Y0 + 44, z + rng.uniform(-3, 3)), (2774, Y0 + 14, z)], 1.8, "Besi", 7)

    # Mulut sumurnya dari bawah: tutup papan dengan cahaya sore di selanya.
    cx, cy, z = (S0 + S1) / 2, 100, CAP - 52
    m.lathe([(150, z - 26), (150, z + 60), (118, z + 60), (118, z - 26), (150, z - 26)], "Batu", 40, (cx, cy, 0))
    m.lathe([(118, z + 52), (0, z + 52)][::-1], "Jendela_Senja", 40, (cx, cy, 0))
    for k in range(8):
        w = -112 + k * 28.6
        half = math.sqrt(max(118 ** 2 - max(abs(w), abs(w + 25)) ** 2, 400))
        m.tint = rng.random()
        m.box((cx + w, cy - half, z + 38), (cx + w + 25, cy + half, z + 44), "Papan")
    m.tint = 0
    # Akar-akar halus di sekitar mulut gua.
    for _ in range(40):
        x, y = (rng.uniform(S0 + 10, S1 - 10), rng.choice((Y0 + 24, Y1 - 24))) if rng.random() < 0.6 else (rng.uniform(X0 + 40, 2400), rng.uniform(300, 590))
        z = rng.uniform(HIGH + 120, CAP - 60) if S0 < x < S1 else HIGH - 10
        long = rng.uniform(50, 190)
        m.tube([(x + 7 * math.sin(k * 1.4 + x), y + 6 * math.cos(k * 1.7 + x), z - long * k / 6) for k in range(7)], [2.6, 2.4, 2.1, 1.7, 1.3, 0.9, 0.4], "Kulit_Kayu", 6)
    return m.build(0.6)


def air_gua():
    """Permukaan air, setinggi nol. Naik bersama banjirnya."""
    m = Model("SM_AirGua")
    m.grid(((X0 + X1) / 2, (Y0 + Y1) / 2, 0), ((X1 - X0) / 2 + 30, 0, 0), (0, (Y1 - Y0) / 2 + 30, 0), (0, 0, 1), "M_Air", 90)
    return m.build(0)


# ---- Kerekan Kakek ----

def lori():
    """Dua roda di atas rel dan garpunya. Titik nol di atas rel."""
    m = Model("SM_LoriKakek")
    for x in (-15, 15):
        m.lathe([(0, -3), (8.5, -3), (9.2, -2.4), (7.4, -0.9), (7.4, 0.9), (9.2, 2.4), (8.5, 3), (0, 3)], "Besi", 26, (x, 0, 7.6), 1)
        m.lathe([(0, -10), (2.0, -10), (2.0, 10), (0, 10)], "Logam", 12, (x, 0, 7.6), 1)
    for y in (-9.5, 9.5):
        m.box((-22, y - 1.3, 3), (22, y + 1.3, 12), "Kayu")
        m.box((-3.4, y - 1.6, -30), (3.4, y + 1.6, 10), "Besi")
    m.box((-6, -11, -36), (6, 11, -29), "Besi")
    return m.build(0.4)


def gantungan():
    """Alas rumah dan empat talinya. Titik nol di poros gantungannya, setinggi rel."""
    m = Model("SM_GantunganRumah")
    floor = 258.0 - 15.0 - RAIL_Z
    for k in range(3):
        m.tint = rng.random()
        m.box((-37, -17 + k * 11.5, floor - 3.6), (37, -6 + k * 11.5, floor), "Papan")
    m.tint = 0
    for x in (-30, 30):
        m.box((x - 3, -19, floor - 7), (x + 3, 19, floor - 3.6), "Kayu")
    for x in (-35, 35):
        for y in (-17.5, 17.5):
            m.tube([(x * 0.12, y * 0.3, -33), (x * 1.04, y, -62), (x * 1.04, y, floor - 6)], 0.9, "Rotan", 7)
            m.ball((x * 1.04, y, floor - 8), (2.4, 2.4, 2.4), "Rotan", 10, 7)
    m.lathe([(0, -38), (3, -37), (3.4, -33), (2.6, -29), (0, -28)], "Logam", 14)
    return m.build(0.3)


def papan_angkat():
    """Papan angkat. Titik nol di tengah permukaannya."""
    m = Model("SM_PapanAngkat")
    h = 62
    for k in range(5):
        m.tint = rng.random()
        m.box((-h, -h + k * 25, -5), (h, -h + k * 25 + 24, 0), "Papan")
    m.tint = 0
    for x in (-h + 12, h - 12):
        m.box((x - 6, -h - 3, -13), (x + 6, h + 3, -5), "Kayu")
    for x in (-h + 12, h - 12):
        for y in (-h - 1, h + 1):
            m.lathe([(3.6, -1.2), (4.8, 0), (3.6, 1.2)], "Besi", 12, (x, y, -2), 1)
    m.hull((-h, -h, -12), (h, h, 0))
    return m.build(0.6)


def papan_gantung():
    """Papan gantung di samping lori. Titik nol di tengah permukaannya, memanjang ke Y."""
    m = Model("SM_PapanGantung")
    a, b = 60, 75
    for k in range(6):
        m.tint = rng.random()
        x0 = -a + k * 20
        m.box((x0, -b + rng.uniform(-3, 2), -5), (x0 + 18.6, b + rng.uniform(-2, 3), rng.uniform(-0.6, 0)), "Papan", grain=1)
        for y in (-b + 12, b - 12):
            m.ball((x0 + 9.3 + rng.uniform(-2, 2), y, 0), (1.3, 1.3, 0.7), "Besi", 8, 4)
    m.tint = 0
    for y in (-b + 12, b - 12):
        m.beam((-a - 2, y, -9), (a + 2, y, -9), 8, 7, "Kayu")
    # Tali melilit di keempat sudutnya, dan bibir depannya dicat merah buatan Kakek.
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * (a - 6), sy * (b - 4)
            m.lathe([(3.0, -14), (4.6, -11), (4.6, 2), (3.0, 5)], "Rotan", 12, (x, y, 0))
            m.ball((x, y, 6), (3.4, 3.4, 3.0), "Rotan", 10, 6)
    m.box((a - 1.4, -b + 4, -4.4), (a + 0.4, b - 4, 0.3), "Cat_Merah")
    m.hull((-a, -b, -12), (a, b, 0))
    return m.build(0.6)


def batu_juntai():
    """Batu runcing yang menjuntai dari langit-langit sampai setinggi kepala, menutup setengah papan gantung. Lebarnya ke arah Y."""
    for name, seed in (("A", 0), ("B", 1)):
        m = Model(f"SM_BatuJuntai_{name}")
        for k, (x, y, low, r) in enumerate(((0, 2, 168, 27), (-13, -21, 214, 19), (10, 22, 196, 18), (16, -9, 252, 15), (-16, 13, 268, 16))):
            y = y if seed == 0 else -y * 0.9
            spike(m, (x, y, 612), 612 - low - 9 * seed * (k % 2), r, "Batu_Gua")
        for k in range(5):
            m.blob((rng.uniform(-26, 26), rng.uniform(-34, 34), rng.uniform(566, 606)), (rng.uniform(24, 36), rng.uniform(22, 34), rng.uniform(20, 32)), "Batu_Gua", 2.4, 12, 8, 0.24)
        m.build(0.5)


def tali_gua():
    """Seutas tali satu meter ke atas, untuk ditarik sepanjang yang perlu."""
    m = Model("SM_TaliGua")
    m.tube([(0, 0, 0), (0, 0, 50), (0, 0, 100)], 1.3, "Rotan", 7)
    return m.build(0)


def tuas():
    m = Model("SM_TuasAlas")
    m.box((-24, -15, 0), (24, 15, 9), "Kayu")
    for y in (-8, 8):
        m.prism([(0 if False else 9, -9), (9, 9), (46, 4), (46, -4)], 1, y - 2, y + 2, "Besi")
    m.lathe([(0, -12), (3, -12), (3, 12), (0, 12)], "Logam", 14, (0, 0, 40), 1)
    m.build(0.5)
    m = Model("SM_TuasGagang")
    m.tube([(0, 0, -14), (0, 0, 74)], 2.6, "Kayu_Muda", 12)
    m.lathe([(0, 70), (4.4, 71), (5, 78), (4, 85), (0, 87)], "Kain_Merah", 16)
    m.box((-4, -4.5, -10), (4, 4.5, 10), "Besi")
    return m.build(0.4)


def baji():
    """Pasak penahan rel: jatuh di belakang rodanya. Titik nol di atas rel."""
    m = Model("SM_BajiRel")
    m.prism([(0, -13), (0, 13), (17, 13), (3, -13)], 1, -8, 8, "Kayu_Muda")
    m.box((-15, -9, 10), (-11, 9, 15), "Besi")
    m.tube([(13, 0, 16), (13, 0, 24)], 1.4, "Rotan", 7)
    return m.build(0.5)


def twist(points, r, m, mat="Kulit_Kayu", sides=9):
    n = len(points)
    m.tube(points, [r * (1 - 0.72 * (k / (n - 1)) ** 1.4) for k in range(n)], mat, sides)


def akar():
    """Tiga akar besar yang melilit rel. Titik nol di langit-langit, tepat di atas rel."""
    drop = HIGH - RAIL_Z
    for i, name in enumerate("ABC"):
        m = Model(f"SM_AkarGua_{name}")
        own = np.random.default_rng(70 + i)
        side = (-1, 1, 0)[i]
        for strand in range(4):
            a0 = own.uniform(0, TAU)
            pts = []
            for k in range(17):
                t = k / 16
                z = 14 - t * (drop + 74)
                hug = math.exp(-((z + drop) / 62) ** 2)
                a = a0 + t * 9.0
                pts.append((side * 26 + 13 * math.cos(a) * (1 + 0.9 * hug), 12 * math.sin(a) * (1 + 1.2 * hug) + 6 * math.sin(t * 7 + i), z))
            m.tint = own.random()
            twist(pts, 7.5 - strand, m)
        for _ in range(7):
            z = -own.uniform(40, drop + 40)
            a = own.uniform(0, TAU)
            pts = [(side * 26 + (12 + 9 * k) * math.cos(a), (12 + 7 * k) * math.sin(a), z - 6 * k + 3 * math.sin(k * 2 + a)) for k in range(6)]
            twist(pts, 2.6, m, sides=6)
        m.tint = 0
        m.build(0)
    # Ujung yang menjuntai ke teras: seutas sulur sepanjang satu meter ke atas, dan simpul untuk dipegang.
    m = Model("SM_AkarUjung")
    pts = [(2.2 * math.sin(k * 1.3), 2.2 * math.cos(k * 1.1), k * 10.0) for k in range(11)]
    m.tube(pts, [4.6, 4.9, 4.2, 4.6, 4.0, 4.4, 4.0, 4.5, 4.1, 4.6, 4.4], "Kulit_Kayu", 9)
    m.build(0)
    m = Model("SM_AkarSimpul")
    m.lathe([(9, -3.6), (13, 0), (9, 3.6), (6, 0), (9, -3.6)], "Kulit_Kayu", 16, (0, 0, 0), 0)
    for k in range(6):
        a = TAU * k / 6
        twist([(0, 9 * math.cos(a), 9 * math.sin(a) - 4), (3, 13 * math.cos(a), 12 * math.sin(a) - 10), (4, 16 * math.cos(a), 12 * math.sin(a) - 19)], 2.4, m, sides=6)
    return m.build(0)


def rantai():
    m = Model("SM_MataRantai")
    pts = [(5.4 * math.cos(a) * 1.0, 0, 3.0 * math.sin(a)) for a in np.linspace(0, TAU, 17)]
    m.tube(pts, 1.05, "Besi", 7)
    return m.build(0)


def pintu_air():
    """Daun pintu air dari papan tebal berpalang besi, dan rangkanya. Titik nol di ambang bawah."""
    m = Model("SM_PintuAir")
    for k in range(6):
        m.tint = rng.random()
        m.box((-5, -62 + k * 20.8, 0), (5, -62 + k * 20.8 + 20, 150), "Kayu")
    m.tint = 0
    for z in (22, 74, 128):
        m.box((-9, -64, z - 6), (-5, 64, z + 6), "Besi")
        for y in (-52, -18, 18, 52):
            m.ball((-9.5, y, z), (2.4, 3, 3), "Logam", 10, 7)
    m.lathe([(7, -2), (9.6, 0), (7, 2)], "Besi", 16, (-11, 0, 140), 0)
    m.build(0.6)
    m = Model("SM_RangkaPintuAir")
    for s in (-1, 1):
        for row in range(9):
            m.tint = rng.random()
            m.blob((4, s * 84, 10 + row * 26), (24, 21 + 4 * (row % 2), 13.5), "Batu", 3.4, 14, 8, 0.12)
    for k in range(6):
        m.tint = rng.random()
        m.blob((4, -72 + k * 29, 242 - 0.012 * (-72 + k * 29) ** 2 * 0.3), (24, 15.5, 17), "Batu", 3.4, 14, 8, 0.12)
    m.tint = 0
    m.box((6, -66, -30), (34, 66, 232), "Hitam")
    return m.build(0.6)


def roda_keran():
    m = Model("SM_KeranAlas")
    m.lathe([(0, 0), (22, 0), (22, 5), (9, 9), (7, 16), (7, 84), (10, 90), (0, 91)], "Besi", 24)
    m.tube([(0, 0, 74), (34, -12, 74), (62, -34, 60), (66, -58, 20)], 6.5, "Besi", 12)
    m.lathe([(0, -4), (11, -4), (12, 0), (11, 9), (6, 13), (0, 13)], "Logam", 20, (0, 0, 78), 1)
    m.build(0.4)
    m = Model("SM_KeranRoda")
    m.tube([(0 + 27 * math.cos(a), 0, 27 * math.sin(a)) for a in np.linspace(0, TAU, 33)], 2.6, "Kain_Merah", 10)
    for k in range(5):
        a = TAU * k / 5
        m.beam((4 * math.cos(a), 0, 4 * math.sin(a)), (26 * math.cos(a), 0, 26 * math.sin(a)), 3.2, 2.6, "Besi", (0, 1, 0))
    m.lathe([(0, -5), (6, -5), (6.6, 0), (6, 5), (0, 6)], "Logam", 18, (0, 0, 0), 1)
    m.ball((0, 0, 0), (0.5, 0.5, 0.5), "Logam", 6, 4)
    return m.build(0.3)


def rakit():
    """Rakit drum. Titik nol di permukaan air, geladaknya setinggi 38."""
    m = Model("SM_RakitDrum")
    h = 88
    for x in (-52, 0, 52):
        m.lathe([(0, -82), (21, -82), (22.5, -80), (22.5, -28), (24, -26), (22.5, -24), (22.5, 24), (24, 26), (22.5, 28), (22.5, 80), (21, 82), (0, 82)], ("Baju_Damar", "Kain_Merah", "Kain_Emas")[(x + 52) // 52], 26, (x, 0, 4), 1)
    for k in range(9):
        m.tint = rng.random()
        y = -h + k * 19.6
        m.box((-h + rng.uniform(-3, 3), y, 31), (h + rng.uniform(-3, 3), y + 18.8, 38), "Papan")
    m.tint = 0
    for x in (-70, 70):
        m.box((x - 6, -h, 25), (x + 6, h, 31), "Kayu")
    for x in (-70, 0, 70):
        for y in (-60, 58):
            m.lathe([(7.6, -1.5), (9, 0), (7.6, 1.5)], "Rotan", 12, (x, y, 34), 0)
    # Alas rendah tempat rumahnya diikat, dan tiang bendera kecil.
    m.box((-40, -76, 38), (40, -34, 41), "Kayu_Muda")
    m.tube([(80, -80, 30), (80, -80, 104)], 1.6, "Bambu", 8)
    m.sheet([[(80, -80, 102), (66, -78, 100), (54, -81, 97)], [(80, -80, 84), (66, -78, 86), (54, -81, 91)]], "Kain_Emas")
    m.hull((-h, -h, -10), (h, h, 38))
    return m.build(0.6)


def balok_sumur():
    """Balok penahan sumur. Titik nol di ujungnya, dasarnya di nol, menjulur ke X negatif."""
    m = Model("SM_BalokSumur")
    long = 360
    for y in (-36, 86):
        m.tint = rng.random()
        m.box((-long, y - 15, 0), (0, y + 15, 28), "Kayu")
        m.box((-26, y - 16.2, -1.2), (-18, y + 16.2, 29.2), "Besi")
    m.tint = 0
    for k in range(5):
        x = -34 - k * 58 + rng.uniform(-6, 6)
        m.tint = rng.random()
        m.box((x - 12, -58 + rng.uniform(-6, 6), 28), (x + 12, 108 + rng.uniform(-6, 6), 33), "Papan")
    m.tint = 0
    m.tube([(-10, -20, 4), (-12, -8, -22), (-11, -4, -48)], [1.2, 1.1, 0.8], "Rotan", 7)
    for y in (-36, 86):
        leaf_cluster(m, (-70, y, 30), 13, 6, "Daun_Gelap")
    return m.build(0.8)


def kelelawar():
    """Bulat, berbulu, dan lebih takut daripada menakutkan. Menghadap Y+."""
    m = Model("SM_Kelelawar")
    m.blob((0, 0, 0), (7.5, 7, 8.2), "Rambut", 2.2, 18, 11, 0.1)
    m.blob((0, 5.6, -0.6), (4.6, 3, 4.2), "Kulit_Kayu", 2.2, 14, 9)
    for s in (-1, 1):
        m.ball((s * 2.9, 7.0, 2.6), (2.1, 1.5, 2.4), "Nyala_Kuning", 14, 9)
        m.ball((s * 2.7, 8.2, 2.6), (0.9, 0.6, 1.2), "Hitam", 10, 7)
        m.prism([(s * 2.0 - 2.6, 5.5), (s * 2.0 + 2.6, 5.5), (s * 4.6, 14.5)] if s > 0 else [(-4.6, 5.5), (0.6, 5.5), (-4.6, 14.5)], 1, -1.4, 1.0, "Rambut")
        m.tube([(s * 1.3, 8.6, -1.6), (s * 1.2, 8.9, -3.6)], [0.6, 0.1], "Gigi" if False else "Putih", 6)
    m.ball((0, 8.6, 0.4), (1.2, 0.9, 0.9), "Hidung", 10, 7)
    m.build(0)
    m = Model("SM_KelelawarSayap")
    tips = [(0, 0), (9, 7), (20, 5), (30, -2)]
    rows = [[(x, 2.5 - 0.04 * x * (1 if k == 0 else 0.4), 2 + y * 0.35 - k * (7 + 2.2 * math.sin(x * 0.6)) * (1 - x / 46)) for x, y in [(t * 30 / 9, 7 * math.sin(math.pi * min(1, t / 6))) for t in range(10)]] for k in (0, 0.5, 1)]
    m.sheet(rows, "Kulit_Kayu")
    m.tube([rows[0][k] for k in range(10)], [1.3, 1.2, 1.1, 1.0, 0.9, 0.8, 0.7, 0.6, 0.5, 0.3], "Rambut", 6)
    return m.build(0)


# ---- Dua lubangnya di halaman ----

def pintu_tanah():
    """Pintu tanah Kakek: bingkai batu miring dengan dua daun pintu. Terbuka ke arah Y+."""
    m = Model("SM_PintuTanah")
    w, d, low, high = 74, 92, 16, 52
    for s in (-1, 1):
        for k in range(8):
            y = -d + 12 + k * (2 * d - 24) / 7
            top = high - (high - low) * (y + d) / (2 * d)
            for z in np.arange(4, top, 13):
                m.tint = rng.random()
                m.blob((s * (w + 9), y, z), (13, 14.5, 7.6), "Batu", 3.0, 12, 7, 0.16)
    for k in range(7):
        for z in np.arange(4, high, 13):
            m.tint = rng.random()
            m.blob((-w - 2 + k * 25.4, -d - 6, z), (15, 13, 7.6), "Batu", 3.0, 12, 7, 0.16)
        m.tint = rng.random()
        m.blob((-w - 2 + k * 25.4, d + 6, 6), (15, 12, 8), "Batu", 3.0, 12, 7, 0.16)
    m.tint = 0
    # Lubang gelap dengan beberapa anak tangga yang masih kelihatan.
    m.box((-w, -d, -0.5), (w, d, 1.2), "Hitam")
    for k in range(3):
        y = d - 26 - k * 34
        m.box((-w + 2, y - 15, 1), (w - 2, y + 15, 9 - k * 2.6), "Batu_Gelap")
    for _ in range(9):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, ((w + 26) * math.cos(a), (d + 22) * math.sin(a), 4), rng.uniform(9, 15), 6)
    m.hull((-w - 20, -d - 18, 0), (w + 20, d + 2, 34))
    m.build(0.5)
    m = Model("SM_DaunPintuTanah")
    # Titik nol di engselnya, daunnya menjulur ke X+ dan miring mengikuti bingkainya.
    long = math.hypot(2 * d, high - low) / 2
    for k in range(4):
        m.tint = rng.random()
        m.box((1 + k * 18.2, -long + 1, 0), (1 + k * 18.2 + 17.6, long - 1, 4.4), "Papan")
    m.tint = 0
    for y in (-long * 0.6, long * 0.6):
        m.box((0, y - 4, 4.4), (70, y + 4, 7), "Kayu")
        m.box((-3, y - 3, 6.6), (30, y + 3, 8), "Besi")
    m.tube([(62 + 0 * k, 10 * math.cos(a), 5 + 9 * math.sin(a)) for k, a in enumerate(np.linspace(0, math.pi, 11))], 1.4, "Besi", 9)
    return m.build(0.5)


def sumur_tua():
    """Bibir sumur tua di sebelah kincir, dan tutupnya."""
    m = Model("SM_SumurTua")
    r = 92
    for row in range(4):
        for i in range(22):
            a = TAU * (i + 0.5 * (row % 2)) / 22
            m.tint = rng.random()
            m.blob((r * math.cos(a), r * math.sin(a), 5 + row * 12.4), (14 * abs(math.sin(a)) + 6, 14 * abs(math.cos(a)) + 6, 7.4), "Batu", 2.8, 12, 7, 0.18)
    m.tint = 0
    m.lathe([(84, 0), (84, 47), (90, 51), (99, 48), (100, 0)][::-1], "Batu", 40)
    m.lathe([(84, 6), (0, 6.2)], "Hitam", 32)
    for _ in range(16):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, (106 * math.cos(a), 106 * math.sin(a), rng.uniform(0, 22)), rng.uniform(9, 16), 6)
    m.hull((-98, -40, 0), (98, 40, 54))
    m.hull((-40, -98, 0), (40, 98, 54))
    m.hull((-70, -70, 0), (70, 70, 54))
    m.build(0)
    m = Model("SM_TutupSumur")
    for k in range(8):
        w = -92 + k * 23.2
        half = math.sqrt(max(94 ** 2 - max(abs(w), abs(w + 22)) ** 2, 300))
        m.tint = rng.random()
        m.box((w, -half, 0), (w + 22.4, half, 5), "Papan")
    m.tint = 0
    for y in (-42, 36):
        m.box((-80, y, 5), (80, y + 9, 9.5), "Kayu")
    m.tube([(0, 14 * math.cos(a), 8 + 12 * math.sin(a)) for a in np.linspace(0, math.pi, 11)], 1.8, "Besi", 9)
    return m.build(0.5)


def air_sumur():
    """Permukaan air di sumur tua halaman, setelah mata airnya hidup lagi."""
    m = Model("SM_AirSumur")
    m.lathe([(84, 0), (56, 0), (28, 0), (0, 0)], "M_Air", 40, (0, 0, 0), 2)
    return m.build(0)


def tali_lampu():
    """Tali sentak lampu dapur. Titik nol di kaitnya di atas, ujungnya manik kayu setinggi tangan Kirana."""
    m = Model("SM_TaliLampu")
    m.lathe([(0, -2.8), (2.2, -2.4), (3.6, 0), (3.2, 1.6), (0, 2)], "Besi", 16, (0, 0, 0), 2)
    m.tube([(0, 0, -2), (0.5, 0.2, -50), (-0.3, -0.2, -100), (0, 0, -150)], 0.75, "Rotan", 8)
    m.lathe([(0, -162.5), (3.0, -161), (4.4, -157), (4.2, -153), (2.2, -149), (0, -148)], "Kain_Merah", 18, (0, 0, 0), 2)
    for k in range(7):
        a = 2 * math.pi * k / 7
        m.tube([(1.2 * math.cos(a), 1.2 * math.sin(a), -161), (2.6 * math.cos(a), 2.6 * math.sin(a), -170)], [0.5, 0.35], "Rotan", 5)
    return m.build(0)


MADE = (gua, isi_gua, air_gua, lori, gantungan, papan_angkat, papan_gantung, batu_juntai, tali_gua, tuas, baji, akar, rantai, pintu_air, roda_keran, rakit, balok_sumur, kelelawar, pintu_tanah, sumur_tua, air_sumur, tali_lampu)
ROOM = ("SM_Gua", "SM_IsiGua", "SM_AirGua")
if __name__ == "__main__":
    import bpy
    which = sys.argv[-1]
    bentuk.reset()
    for f in MADE:
        if which == "semua" or f.__name__ in which.split(","):
            f()
    made = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    small = [o for o in made if o.name not in ROOM]
    x = 0
    for obj in small:
        wide = max(obj.dimensions.x, 0.3)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        obj.location = (x + wide / 2 - off + 400, 0, -min(c[2] for c in obj.bound_box))
        x += wide + 0.25
    if small:
        for o in made:
            o.hide_render = o not in small
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_sumber.png"), [], (40000 + x * 50, x * 62, x * 24), (40000 + x * 50, 0, 90), 40, (2600, 800))
    if any(o.name == "SM_IsiGua" for o in made):
        for o in made:
            o.hide_render = o in small or o.name == "SM_AirGua"
        for i, (eye, to) in enumerate((((-250, 420, 260), (900, 0, 200)), ((1150, 330, 330), (1900, 0, 260)), ((2350, 520, 200), (2800, 40, 330)), ((2750, 560, 500), (2750, 60, 1000)))):
            bentuk.preview(os.path.join(bentuk.OUT, f"pratinjau_gua{i}.png"), [], eye, to, 20, (1100, 900))
    print("SELESAI")
