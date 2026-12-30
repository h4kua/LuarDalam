"""Membuat benda untuk bagian Kincir: lembah tempat Damar menjelajah, dan rak panjat di loteng untuk Kirana.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_lembah.py -- semua
Letak tiap benda ada di denah.py dan Source/RumahDiTangan/RdtMend.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model
from buat_halaman import flower_head
from buat_model import kincir, leaf_cluster, moving_box

rng = np.random.default_rng(131)
TAU = 2 * math.pi


def kincir_ompong():
    # Nomor bilah yang hilang dipakai juga oleh WaterGate.cpp.
    return kincir("SM_KincirOmpong", (1, 4, 8))


def bilah_kincir():
    """Bilah kincir yang hilang. Tengahnya di titik asal, berdiri di sumbu Z, lebarnya di sumbu X."""
    m = Model("SM_BilahKincir")
    for i in range(3):
        m.tint = rng.random()
        m.box((-20.5 + i * 13.8, -1.8, -17), (-20.5 + i * 13.8 + 13.2, 1.8, 17), "Kayu_Muda")
    m.tint = 0
    for z in (-11, 11):
        m.box((-21.5, -2.7, z - 2.2), (21.5, 2.7, z + 2.2), "Meteran")
        for x in (-15, 0, 15):
            m.ball((x, 2.8, z), (1.2, 0.8, 1.2), "Besi", 8, 5)
            m.ball((x, -2.8, z), (1.2, 0.8, 1.2), "Besi", 8, 5)
    return m.build(0.5)


def tunggul():
    m = Model("SM_Tunggul")
    m.lathe([(58, -6), (50, 6), (45, 30), (43, 62), (45, 86)], "Kulit_Kayu", 26)
    m.lathe([(45, 86), (42, 89), (0, 89)], "Kayu_Muda", 26, soft=False)
    for r in (10, 20, 30, 38):
        m.tube([(r * math.cos(a), r * math.sin(a), 89.2) for a in np.linspace(0, TAU, 30)], 0.7, "Kayu", 5)
    for i in range(7):
        a = TAU * i / 7 + 0.3
        d = np.array((math.cos(a), math.sin(a), 0))
        m.tube([d * 40 + (0, 0, 26), d * 60 + (0, 0, 8), d * 86 + (0, 0, -6)], [13, 10, 4], "Kulit_Kayu", 10)
    for i in range(5):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, (58 * math.cos(a), 58 * math.sin(a), 2), 15, 6, "Daun_Semak")
    m.hull((-43, -43, 0), (43, 43, 89))
    return m.build(0.5)


def pohon_gagak():
    """Pohon mati tempat gagak bersarang. Tali bilahnya menjuntai di (-150, 40)."""
    m = Model("SM_PohonGagak")
    trunk = [(0, 0, -12), (6, 2, 60), (-4, 6, 130), (8, 2, 200), (2, -4, 265), (0, 0, 322)]
    m.tube(trunk, [30, 22, 18, 16, 14, 12], "Kulit_Kayu", 18)
    for k in range(6):
        a = TAU * k / 6
        d = np.array((math.cos(a), math.sin(a), 0))
        m.tube([d * 14 + (0, 0, 26), d * 36 + (0, 0, 6), d * 62 + (0, 0, -8)], [11, 8, 3], "Kulit_Kayu", 9)
    for path, thick in (([(6, 2, 205), (-60, 16, 246), (-112, 30, 262), (-158, 42, 256)], [11, 8, 6, 3]),
                        ([(0, 0, 240), (56, -30, 280), (92, -52, 330)], [9, 6, 2.5]), ([(-2, 5, 150), (52, 40, 190), (70, 60, 236)], [9, 6, 2.5]),
                        ([(4, 0, 280), (-30, -46, 322), (-38, -78, 372)], [7, 5, 2])):
        m.tube(path, thick, "Kulit_Kayu", 10)
    for i in range(60):
        a, h = rng.uniform(0, TAU), rng.uniform(-6, 10)
        r = 30 + 3 * h * 0.3
        b = a + rng.uniform(0.5, 1.1)
        m.tube([(r * math.cos(a), r * math.sin(a), 328 + h), (r * 1.04 * math.cos((a + b) / 2), r * 1.04 * math.sin((a + b) / 2), 331 + h), (r * math.cos(b), r * math.sin(b), 328 + h)], 1.4, "Rotan", 5)
    m.lathe([(8, 318), (30, 326), (30, 330), (0, 326)], "Tanah_Gelap", 20)
    for x, y in ((12, 8), (-9, 12)):
        m.ball((x, y, 332), (5, 5, 6.5), "Keramik", 14, 9)
    m.lathe([(3, 0), (3, 5), (1.4, 6)], "Logam", 12, (4, -13, 330))
    m.tube([(-150, 40, 256), (-151, 41, 232), (-150, 40, 206)], 0.9, "Rafia", 7)
    m.hull((-20, -20, 0), (20, 20, 320))
    return m.build(0.3)


def gagak():
    """Gagak gendut pencinta benda mengilap. Menghadap X+, titik asal di telapak kaki."""
    m = Model("SM_Gagak")
    m.ball((-3, 0, 24), (22, 16, 17), "Hitam", 28, 18)
    m.ball((14, 0, 42), (13.5, 12.5, 12.5), "Hitam", 24, 16)
    m.lathe([(5.2, 24), (4.2, 32), (0.6, 44)], "Meteran", 14, (0, 0, 40), 0)
    for s in (-1, 1):
        m.ball((21.5, s * 6.8, 46), (4.4, 3.6, 5.2), "Mata", 16, 10)
        m.ball((25.2, s * 7.4, 46), (1.6, 1.7, 2.3), "Hitam", 10, 7)
        m.box((17, s * 3, 51.5), (26, s * 11.5, 53.5), "Hitam", turn=(0, s * -22))
        m.tube([(0, s * 6, 10), (2, s * 6.5, 1.5)], 1.5, "Meteran", 7)
        for t in (-1, 0, 1):
            m.tube([(2, s * 6.5, 1.4), (10, s * 6.5 + t * 4, 1.0)], 1.2, "Meteran", 6)
    for t in (-1, 0, 1):
        m.blob((-29, t * 5, 23), (13, 3.2, 1.8), "Hitam", 2.4, 12, 6)
    for t, up in ((-0.5, 9), (0.0, 12), (0.5, 8)):
        m.tube([(10, t * 6, 52), (6 - up * 0.3, t * 9, 54 + up)], [2.4, 0.4], "Hitam", 7)
    m.tube([(4 + 0, -11, 34), (9, 0, 29.5), (4, 11, 34)], 1.5, "Kain_Merah", 8)
    return m.build(0.2)


def gagak_sayap():
    """Sayap kanan gagak, membentang ke Y+ dari bahunya."""
    m = Model("SM_GagakSayap")
    m.ball((-2, 9, 0), (10, 13, 3.4), "Hitam", 18, 10)
    for i in range(5):
        a = math.radians(-8 - i * 13)
        far = 44 - i * 4.5
        m.blob((-6 * i * 0.5 + math.sin(a) * far * 0.55, 6 + math.cos(a) * far * 0.6, -0.4 * i), (3.6 + 0.8 * i, far * 0.5, 1.0), "Hitam", 2.2, 12, 6)
    return m.build(0.2)


def jamur():
    m = Model("SM_JamurPantul")
    m.lathe([(24, -6), (20, 8), (16, 26), (19, 48)], "Kain_Putih", 24)
    m.lathe([(19, 47), (56, 42), (62, 46), (62, 52), (54, 66), (34, 76), (0, 80)], "Jepit", 36)
    for i in range(24):
        a = TAU * i / 24
        m.beam((20 * math.cos(a), 20 * math.sin(a), 46.4), (56 * math.cos(a), 56 * math.sin(a), 42.6), 1.2, 2.4, "Kain_Putih")
    for r, count, size in ((0, 1, 11), (30, 5, 8), (48, 8, 6)):
        for i in range(count):
            a = TAU * i / count + r
            z = 79 if r == 0 else 76 if r == 30 else 68
            m.ball((r * math.cos(a), r * math.sin(a), z), (size, size, 2.6), "Kain_Putih", 14, 8)
    for i in range(4):
        a = TAU * i / 4 + 0.6
        leaf_cluster(m, (30 * math.cos(a), 30 * math.sin(a), 0), 16, 5, "Daun_Semak")
    m.hull((-44, -44, 0), (44, 44, 72))
    return m.build(0.2)


def teratai():
    """Teratai yang sedang mekar: cukup kuat untuk satu Damar."""
    m = Model("SM_Teratai")
    m.lathe([(0, -3), (54, -2), (60, 3), (56, 5), (0, 3.2)], "Sandal_Hijau", 40)
    for i in range(12):
        a = TAU * i / 12
        m.beam((6 * math.cos(a), 6 * math.sin(a), 3.9), (54 * math.cos(a), 54 * math.sin(a), 5.0), 1.0, 1.0, "Daun_Gelap")
    for ring, (count, far, up, long, mat) in enumerate(((11, 52, 6, 30, "Bunga_Ungu"), (9, 48, 4, 22, "Bunga_Putih"))):
        for i in range(count):
            a = TAU * (i + ring * 0.5) / count
            d, s = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
            root = d * far + (0, 0, up - 3)
            rows = [[tuple(root + d * long * v * 0.8 + s * w * math.sin(math.pi * min(v * 0.9 + 0.12, 1)) * 10 + np.array((0, 0, long * (0.35 * v + 0.35 * v * v) + 2.2 * abs(w)))) for w in (-1, -0.5, 0, 0.5, 1)] for v in np.linspace(0, 1, 6)]
            m.sheet(rows, mat)
    return m.build(0.2)


def kuncup():
    """Teratai yang masih menguncup. Hanya mekar kalau kena cahaya."""
    m = Model("SM_Kuncup")
    m.lathe([(6, -14), (13, -3), (17, 8), (14, 24), (6, 38), (0, 45)], "Bunga_Ungu", 18)
    for i in range(6):
        a = TAU * i / 6
        m.tube([(14 * math.cos(a), 14 * math.sin(a), -4), (18 * math.cos(a + 0.2), 18 * math.sin(a + 0.2), 9), (14 * math.cos(a + 0.5), 14 * math.sin(a + 0.5), 25), (4 * math.cos(a + 0.8), 4 * math.sin(a + 0.8), 41)], [2.4, 2.8, 2.2, 0.8], "Bunga_Putih", 8)
    for i in range(5):
        a = TAU * i / 5 + 0.3
        m.lathe([(0, 0), (15, 0.4), (17, 1.6), (0, 1.2)], "Sandal_Hijau", 18, (27 * math.cos(a), 27 * math.sin(a), -1.5))
    return m.build(0.2)


def batang():
    m = Model("SM_BatangHanyut")
    m.tube([(-105, 0, 0), (-60, 1, 1), (0, -1, 0), (60, 1, 1), (105, 0, 0)], [27, 29, 30, 29, 27], "Kulit_Kayu", 20)
    for s in (-1, 1):
        m.lathe([(0, s * 105.4), (25, s * 105.4), (26, s * 105)][::-s], "Kayu_Muda", 20, axis=0)
        for r in (8, 16):
            m.tube([(s * 105.8, r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, TAU, 20)], 0.6, "Kayu", 5)
    m.tube([(40, 18, 18), (52, 30, 36), (50, 34, 48)], [7, 5, 3], "Kulit_Kayu", 9)
    leaf_cluster(m, (50, 34, 48), 15, 7, "Daun")
    for i in range(16):
        x = rng.uniform(-90, 90)
        leaf_cluster(m, (x, rng.uniform(-15, 15), 26), 6, 3, "Daun_Semak")
    m.hull((-106, -24, -24), (106, 24, 27))
    return m.build(0.3)


def tebing_batu(m, x0, x1, y0, y1, high, mat="Batu"):
    """Satu bongkah tebing yang utuh dan tertutup: retakannya digoreskan ke permukaannya, jadi dari sudut mana pun tidak ada sela yang tembus pandang."""
    round_, step, low = 26.0, 6.5, -40.0
    # Keliling persegi bersudut tumpul, berlawanan arah jarum jam dilihat dari atas.
    ring = []
    for cx, cy, a0 in ((x1 - round_, y1 - round_, 0.0), (x0 + round_, y1 - round_, 90.0), (x0 + round_, y0 + round_, 180.0), (x1 - round_, y0 + round_, 270.0)):
        for a in np.radians(a0 + np.linspace(0, 90, 5)):
            ring.append((cx + round_ * math.cos(a), cy + round_ * math.sin(a), math.cos(a), math.sin(a)))
    ring.append(ring[0])
    walk = []
    for p, q in zip(ring, ring[1:]):
        n = max(1, round(math.dist(p[:2], q[:2]) / step))
        walk += [tuple(np.array(p) + (np.array(q) - np.array(p)) * k / n) for k in range(n)]
    # Batu besar kecil: tiap titik milik benih terdekat. Benihnya gepeng supaya lapisannya mendatar seperti tebing sungguhan.
    seeds = np.array([(rng.uniform(x0 - 20, x1 + 20), rng.uniform(y0 - 20, y1 + 20), z + rng.uniform(-26, 26)) for z in np.arange(low, high + 60, 62) for _ in range(max(3, round((x1 - x0) * (y1 - y0) / 9000)))])
    push, squash = rng.uniform(-7, 5, len(seeds)), np.array((1.0, 1.0, 1.5))
    wave = rng.uniform(0, TAU, 6)

    def carve(x, y, z):
        d = np.linalg.norm((seeds - (x, y, z)) * squash, axis=1)
        i, j = np.argpartition(d, 1)[:2]
        if d[i] > d[j]:
            i, j = j, i
        gap = d[j] - d[i]
        swell = 5.0 * (1 - math.exp(-gap / 26.0))
        crack = -11.0 * math.exp(-(gap / 13.0) ** 2)
        # Tepat di retakan kedua batu sama tinggi, supaya permukaannya menyambung.
        own = 1 - 0.5 * math.exp(-gap / 16.0)
        grain = 1.6 * math.sin(x * 0.11 + wave[0]) * math.sin(z * 0.13 + wave[1]) + 1.1 * math.sin(y * 0.19 + z * 0.17 + wave[2])
        return push[i] * own + push[j] * (1 - own) + swell + crack + grain

    part = m.begin(grain=0, size=0)
    m.parts[part]["size"] = 0.01
    # Pahatannya mengikuti kisi. Rusuk tajam di kisi itu akan tampak bergerigi, jadi semuanya dihaluskan.
    m.parts[part]["halus"] = True
    rows = []
    lines = np.linspace(low, high - 5, round((high - low) / step))
    for n, z in enumerate(lines):
        # Dekat bibirnya pahatannya menghilang, supaya lantai pijakannya pas dengan bentuk tabrakannya.
        calm = min(1.0, (high - 5 - z) / 34.0)
        rows.append([(x + nx * carve(x, y, z) * calm, y + ny * carve(x, y, z) * calm, z) for x, y, nx, ny in walk])
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    for k in (0.97, 0.86, 0.6, 0.3, 0.02):
        rows.append([(cx + (x - cx) * k, cy + (y - cy) * k, high + (0 if k > 0.95 else 1.2 * math.sin(x * 0.05 + wave[3]) * math.sin(y * 0.06 + wave[4]))) for x, y, _, _ in walk])
    count = len(walk)
    for low_row, up_row in zip(rows, rows[1:]):
        for i in range(count):
            j = (i + 1) % count
            m.poly([up_row[i], up_row[j], low_row[j], low_row[i]], mat, part)


def tebing():
    """Tebing sulur. x relatif terhadap tengahnya, muka tebing di y = 0 menghadap Y+, dasar lembah di z = 0."""
    m = Model("SM_Tebing")
    x0, x1, _, high = denah.TEBING
    mid = (x0 + x1) / 2
    for a, b, h in ((1000, 1270, high), (1270, 1390, 70), (1390, 1510, high), (1510, 1630, 70), (1630, 2050, high)):
        m.tint = rng.random()
        tebing_batu(m, a - mid + 1, b - mid - 1, -238, -8, h)
        m.hull((a - mid, -240, 0), (b - mid, -4, h - 3))
    # Rumput dan bunga di atas tebing, dan semak di kakinya.
    for i in range(70):
        x = rng.uniform(1010, 2040)
        if 1260 < x < 1400 or 1500 < x < 1640:
            continue
        leaf_cluster(m, (x - mid, rng.uniform(-225, -190) if i % 3 else rng.uniform(-26, -14), high - 4), rng.uniform(12, 24), 5, "Daun_Semak")
    for i in range(34):
        x = rng.uniform(1010, 2040)
        if abs(x - denah.SULUR_X) > 90:
            leaf_cluster(m, (x - mid, rng.uniform(2, 14), rng.uniform(-4, 6)), rng.uniform(18, 34), 6, "Daun_Semak")
    # Tanaman menjuntai dari bibirnya, dan bongkahan yang dulu runtuh di kakinya.
    for i in range(26):
        x = rng.uniform(1012, 2038)
        if 1258 < x < 1402 or 1498 < x < 1642 or abs(x - denah.SULUR_X) < 70:
            continue
        long, sway = rng.uniform(40, 170), rng.uniform(-14, 14)
        line = [(x - mid + sway * t * t, 1 + 9 * math.sin(min(1.0, t * 3) * math.pi / 2), high + 3 - long * t) for t in np.linspace(0, 1, 8)]
        m.tube(line, [1.5 - 0.9 * t for t in np.linspace(0, 1, 8)], "Daun_Gelap", 6)
        for p in line[1:]:
            leaf_cluster(m, p, rng.uniform(8, 13), 3, "Daun")
    for i in range(16):
        x = rng.uniform(1010, 2040)
        if abs(x - denah.SULUR_X) > 110:
            m.tint = rng.random()
            r = rng.uniform(9, 24)
            m.blob((x - mid, rng.uniform(4, 26), r * 0.35), (r * rng.uniform(0.9, 1.4), r, r * 0.75), "Batu", 2.6, 14, 9, 0.2)
    m.tint = 0
    # Sulur untuk dipanjat, dari setinggi kepala sampai bibir tebing.
    sx = denah.SULUR_X - mid
    for k in range(5):
        x = sx - 30 + k * 15
        m.tube([(x + 5 * math.sin(z * 0.03 + k), 4 + 2.5 * math.sin(z * 0.05 + k * 2), z) for z in np.linspace(142 + rng.uniform(0, 14), high + 8, 16)], 2.6, "Daun_Gelap", 8)
    for i in range(80):
        z = rng.uniform(140, high + 4)
        leaf_cluster(m, (sx + rng.uniform(-38, 38), 6, z), rng.uniform(9, 15), 3, "Daun")
        if i % 9 == 0:
            flower_head(m, np.array((sx + rng.uniform(-36, 36), 12.0, z)), (0, 1, 0.2), 6, "Bunga_Kuning", 7)
    # Tiang tempat tali luncur.
    m.box((1130 - mid - 6, -112, high - 6), (1130 - mid + 6, -100, high + 212), "Kayu")
    m.box((1130 - mid - 26, -110, high + 196), (1130 - mid + 26, -102, high + 206), "Kayu")
    return m.build(0.4)


def pulau():
    """Batu karang di tengah kolam, bertangga di sisi X+."""
    m = Model("SM_PulauBatu")
    high = denah.PULAU[2]
    for h, r in ((high * 0.5, 104), (high, 86)):
        m.blob((0, 0, h * 0.5 - 40), (r, r * 0.95, h * 0.5 + 40), "Batu", 4.6, 26, 14, 0.07)
    for lo, hi in (((70, -52, -60), (158, 48, 62)), ((44, 30, -60), (122, 112, 128))):
        m.tint = rng.random()
        m.blob(tuple((a + b) / 2 for a, b in zip(lo, hi)), tuple((b - a) / 2 for a, b in zip(lo, hi)), "Batu", 5.2, 20, 12, 0.05)
        m.hull(lo, (hi[0], hi[1], hi[2] - 2))
    m.tint = 0
    m.hull((-78, -76, -60), (78, 76, high - 2))
    for i in range(26):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, (76 * math.cos(a), 74 * math.sin(a), high - 6), rng.uniform(11, 22), 5, "Daun_Semak")
    return m.build(0.3)


def tiang_luncur():
    """Tiang ujung tali luncur di tepi utara."""
    m = Model("SM_TiangLuncur")
    m.tube([(0, 0, -14), (1, 1, 150), (0, 0, 262)], [9, 8, 7], "Kulit_Kayu", 12)
    m.box((-26, -5, 244), (26, 5, 254), "Kayu")
    for s in (-1, 1):
        m.tube([(s * 44, 0, -6), (s * 4, 0, 120)], 4.5, "Kulit_Kayu", 9)
    m.hull((-9, -9, 0), (9, 9, 262))
    return m.build(0.3)


def ketapel():
    m = Model("SM_Ketapel")
    m.tube([(0, 0, -16), (0, 0.5, -4), (0, 0, 5)], [2.6, 2.4, 2.8], "Kulit_Kayu", 12)
    for s in (-1, 1):
        m.tube([(0, 0, 4), (s * 5, 0, 9), (s * 8, 0, 19)], [2.4, 2.1, 1.8], "Kulit_Kayu", 11)
        # Alur pengikat karetnya. Karetnya sendiri model terpisah, supaya bisa melar.
        m.tube([(s * 8 - 2.1, 0, 17), (s * 8, -2.1, 17), (s * 8 + 2.1, 0, 17), (s * 8, 2.1, 17), (s * 8 - 2.1, 0, 17)], 0.6, "Jepit", 7)
        m.tube([(s * 8 + 2.2 * math.cos(a), 2.2 * math.sin(a), 16.6 + a * 0.12) for a in np.linspace(0, TAU * 2, 22)], 0.5, "Kain_Merah", 6)
    m.blob((0, -11.6, 15), (3.0, 1.2, 2.2), "Kulit_Kayu", 3, 12, 7)
    for i in range(5):
        m.tube([(2.9 * math.cos(a), 2.9 * math.sin(a), -13 + i * 1.9) for a in np.linspace(0, TAU, 16)], 0.8, "Batik" if i % 2 else "Kain_Merah", 6)
    return m.build(0.2)


def lensa():
    """Kaca pembesar Kakek di atas kaki tiga. Menghadap X+, titik asal di lantai."""
    m = Model("SM_LensaKakek")
    top = 116
    m.lathe([(27, -3), (32, -3), (33, 0), (32, 3), (27, 3), (27, -3)], "Logam", 40, (0, 0, top), 0)
    m.lathe([(27, 1), (14, 3.2), (0, 3.8)], "Kaca_Toples", 40, (0, 0, top), 0)
    m.lathe([(27, -1), (14, -3.2), (0, -3.8)][::-1], "Kaca_Toples", 40, (0, 0, top), 0)
    m.tube([(0, 0, 58), (0, 0, top - 33)], 2.2, "Logam", 12)
    for s in (-1, 1):
        m.ball((0, s * 34, top), (3.6, 3.6, 3.6), "Logam", 14, 9)
    for i in range(3):
        a = TAU * i / 3 + math.pi
        m.tube([(0, 0, 62), (20 * math.cos(a), 20 * math.sin(a), 30), (34 * math.cos(a), 34 * math.sin(a), 0)], [2.6, 2.2, 1.8], "Kayu", 10)
        m.ball((34 * math.cos(a), 34 * math.sin(a), 1.8), (2.8, 2.8, 2.0), "Logam", 10, 6)
    m.lathe([(4.5, 54), (5.5, 58), (5.5, 64), (3, 67)], "Logam", 16)
    return m.build(0.2)


def kotak_lensa():
    """Peti kecil berisi kaca pembesar, menggantung dari balok loteng sebelum ditembak."""
    m = Model("SM_PetiLensa")
    m.box((-27, -20, 0), (27, 20, 26), "Kayu")
    m.box((-28, -21, 26), (28, 21, 34), "Kayu_Muda")
    for x in (-18, 18):
        m.box((x - 3, -21.4, -0.4), (x + 3, 21.4, 34.6), "Logam")
    m.box((-5, 20.5, 20), (5, 22.6, 30), "Logam")
    m.hull((-28, -21, 0), (28, 21, 34))
    return m.build(0.5)


def pasak():
    """Pasak kincir: pasak kayu berkepala kuningan, sedikit dibesarkan supaya mudah terlihat."""
    m = Model("SM_Pasak")
    m.lathe([(1.5, -17), (3.6, -13), (4.6, 8)], "Kayu_Muda", 16)
    m.lathe([(4.6, 7), (8, 8), (9, 12), (7, 16), (0, 17.5)], "Logam", 20)
    m.tube([(5.2 * math.cos(a), 5.2 * math.sin(a), 3 + a * 0.1) for a in np.linspace(0, TAU * 2, 26)], 0.8, "Kain_Merah", 6)
    return m.build(0.2)


def loteng_rak():
    """Jalur panjat di loteng: tumpukan barang pindahan, lemari tua, lalu titian papan di bawah balok."""
    m = Model("SM_LotengRak")

    def solid(lo, hi):
        m.hull(lo, hi)
    moving_box(m, (300, -12, 0), (398, 82, 45), 1)
    solid((300, -12, 0), (398, 82, 45))
    moving_box(m, (424, -44, 0), (522, 58, 47), 0)
    moving_box(m, (428, -38, 47.6), (518, 52, 90), None)
    solid((424, -44, 0), (522, 58, 90))
    # Lemari rebah, lalu lemari berdiri.
    m.box((546, -72, 0), (668, 52, 128), "Bufet")
    m.box((542, -76, 128), (672, 56, 135), "Kayu")
    for x in (578, 636):
        m.box((x - 24, 52, 14), (x + 24, 54, 116), "Bufet_Pintu")
        m.ball((x + 16, 55.5, 64), (2.6, 2.6, 2.6), "Logam", 12, 8)
    solid((542, -76, 0), (672, 56, 135))
    m.box((694, -108, 0), (806, 22, 172), "Cat_Merah")
    m.box((690, -112, 172), (810, 26, 180), "Kayu")
    for x in (722, 778):
        m.box((x - 25, 22, 12), (x + 25, 24.4, 160), "Kayu")
        m.box((x - 19, 24, 20), (x + 19, 25.4, 92), "Cat_Merah")
        m.box((x - 19, 24, 100), (x + 19, 25.4, 152), "Cat_Merah")
    m.ball((744, 27, 88), (2.6, 2.6, 2.6), "Logam", 12, 8)
    m.ball((756, 27, 88), (2.6, 2.6, 2.6), "Logam", 12, 8)
    solid((690, -112, 0), (810, 26, 180))
    # Titian papan dengan kaki silang.
    for x0, x1 in ((430, 662), (80, 320), (-476, -160)):
        for k in range(3):
            m.tint = rng.random()
            m.box((x0 + rng.uniform(-5, 5), -105 + k * 20.4, 173), (x1 + rng.uniform(-5, 5), -105 + k * 20.4 + 19.6, 180), "Papan")
        m.tint = 0
        for x in (x0 + 18, x1 - 18):
            for y in (-100, -52):
                m.box((x - 4, y - 4, 0), (x + 4, y + 4, 173), "Kayu")
                solid((x - 4, y - 4, 0), (x + 4, y + 4, 172))
            m.beam((x, -100, 30), (x, -52, 140), 5, 4, "Kayu", (1, 0, 0))
        solid((x0, -106, 172), (x1, -44, 180))
    # Bekal kecil di ujung titian: bantal, buku, dan lampu badai.
    m.blob((-452, -76, 187), (17, 24, 8), "Kain_Merah", 3.2, 20, 10)
    for i in range(4):
        m.tint = rng.random()
        m.box((-404 + i, -100, 180 + i * 4.4), (-376 + i, -80, 184 + i * 4.4), ("Cat_Biru", "Cat_Hijau", "Kain_Merah", "Cat_Putih")[i])
    return m.build(0.5)


def papan_ayun():
    """Papan yang menggantung dengan dua pasang tali. Titik asal di gantungannya, 280 cm di atas papan."""
    m = Model("SM_PapanAyun")
    m.box((-52, -31, -288), (52, 31, -280), "Papan")
    for x in (-46, 46):
        for y in (-27, 27):
            m.tube([(x, y, -278), (x * 0.5, y * 0.4, -130), (x * 0.12, 0, 0)], 1.4, "Rotan", 8)
            m.ball((x, y, -278), (3, 3, 3), "Rotan", 10, 7)
    m.hull((-52, -31, -288), (52, 31, -280))
    return m.build(0.4)


def kerikil():
    m = Model("SM_Kerikil")
    m.blob((0, 0, 0), (3.4, 2.8, 2.5), "Batu", 2.4, 16, 10)
    return m.build(0)


def karet_ketapel():
    """Karet 10 cm di sumbu X. Dilar oleh RdtValley."""
    m = Model("SM_KaretKetapel")
    m.tube([(0, 0, 0), (10, 0, 0)], 0.75, "Jepit", 8)
    return m.build(0)


def kantong_ketapel():
    """Kulit tempat kerikil, membuka ke Y+."""
    m = Model("SM_KantongKetapel")
    m.sheet([[(x, 0.10 * x * x - 1.2, z * (1 - 0.03 * x * x)) for z in (-1.8, 0, 1.8)] for x in np.linspace(-3.4, 3.4, 9)], "Kulit_Kayu")
    m.sheet([[(x, 0.10 * x * x - 1.0, z * (1 - 0.03 * x * x)) for z in (1.8, 0, -1.8)] for x in np.linspace(-3.4, 3.4, 9)], "Kulit_Kayu")
    return m.build(0)


def gagang_luncur():
    """Katrol jemuran dengan batang kayu untuk bergantung. Titik asal di tali, jalannya ke X+, batangnya sepanjang Y di z -24."""
    m = Model("SM_GagangLuncur")
    m.lathe([(0, -1.7), (5.4, -1.7), (5.4, -1.3), (3.6, 0), (5.4, 1.3), (5.4, 1.7), (0, 1.7)], "Logam", 24, (0, 0, 5.2), 1)
    m.tube([(0, -3.4, 5.2), (0, 3.4, 5.2)], 1.0, "Besi", 10)
    for s in (-1, 1):
        m.tube([(0, s * 2.7, 7.4), (0, s * 2.7, -4), (0, s * 1.2, -11), (0, 0.4 * s, -20.5)], 0.75, "Besi", 8)
    m.tube([(0, 0, -19.5), (0, 0, -24)], 1.6, "Besi", 10)
    m.tube([(0, -25, -24), (0, 0, -24), (0, 25, -24)], [1.7, 1.8, 1.7], "Kayu", 12)
    for s in (-1, 1):
        # Lilitan kain di tempat tangannya.
        m.lathe([(1.8, -5.2), (2.25, -4.6), (2.25, 4.6), (1.8, 5.2)], "Kain_Merah", 14, (0, s * 14, -24), 1)
        m.ball((0, s * 25.4, -24), (2.3, 1.6, 2.3), "Kayu_Muda", 12, 8)
    return m.build(0.15)


def tali_luncur():
    """Tali 100 cm di sumbu X."""
    m = Model("SM_TaliLuncur")
    m.tube([(0, 0, 0), (100, 0, 0)], 1.7, "Rotan", 8)
    return m.build(0)


def sinar():
    """Kerucut cahaya dari titik asal ke X+: panjang 100, jari-jari ujungnya 50."""
    m = Model("SM_Sinar")
    n = 48
    # Satu bagian yang titiknya disatukan, supaya normalnya halus dan tidak ada celah antarcincin.
    part = m.begin(grain=0, size=0)
    for i in range(n):
        a, b = TAU * i / n, TAU * (i + 1) / n
        for k in range(8):
            u, v = max(k, 0.05) / 8, (k + 1) / 8
            m.poly([(100 * u, 50 * u * math.cos(a), 50 * u * math.sin(a)), (100 * v, 50 * v * math.cos(a), 50 * v * math.sin(a)),
                    (100 * v, 50 * v * math.cos(b), 50 * v * math.sin(b)), (100 * u, 50 * u * math.cos(b), 50 * u * math.sin(b))], "Sinar", part)
    return m.build(0)


def sinar_alas():
    """Lingkaran cahaya di tanah, jari-jari 50."""
    m = Model("SM_SinarAlas")
    m.quad((0, 0, 0), (50, 0, 0), (0, 50, 0), (0, 0, 1), "SinarAlas")
    return m.build(0)


def air_sungai():
    """Permukaan sungai dan kolam, dalam cm dunia. Titik asal di asal dunia."""
    m = Model("SM_AirSungai")
    z, (kx, ky, kr) = denah.MUKA_AIR, denah.KOLAM
    sides, edge, far = 48, kr + 26, denah.LEMBAH[1] + 10
    m.lathe([(edge, 0), (kr * 0.66, 0), (kr * 0.33, 0), (0, 0)], "M_Air", sides, (kx, ky, z), 2)
    # Sungainya mulai tepat di tepi kolam, titik ke titik. Kalau bertumpuk, airnya tembus pandang dua kali dan muncul lengkungan terang.
    part = m.begin(grain=0, size=0)
    rim = [(kx + edge * math.cos(2 * math.pi * k / sides), ky + edge * math.sin(2 * math.pi * k / sides)) for k in range(-5, 6)]
    steps = round((far - kx - edge) / 60)
    for (xa, ya), (xb, yb) in zip(rim, rim[1:]):
        for i in range(steps):
            at = lambda x, k: x + (far - x) * k / steps
            m.poly([(at(xa, i), ya, z), (at(xb, i), yb, z), (at(xb, i + 1), yb, z), (at(xa, i + 1), ya, z)], "M_Air", part)
    return m.build(0)


def ikan_mas():
    """Ikan mas penunggu sungai, tanpa ekor. Menghadap X+, titik asal di tengah badannya."""
    m = Model("SM_IkanMas")
    m.ball((6, 0, 0), (56, 16, 23), "Daun_Jingga", 40, 24)
    m.ball((-22, 0, 1), (32, 11, 16), "Daun_Jingga", 28, 16)
    m.ball((10, 0, -5), (48, 14.2, 20), "Kain_Putih", 34, 18)
    # Belang putih di punggung dan kepala.
    m.ball((-6, 0, 10), (17, 13.2, 13.6), "Kain_Putih", 26, 14)
    m.ball((40, 0, 7), (13, 10.4, 11.5), "Kain_Putih", 24, 14)
    m.ball((59, 0, -3), (5.5, 6.5, 5), "Kain_Merah", 18, 10)
    m.ball((62.5, 0, -3), (3.4, 4.2, 2.6), "Hitam", 14, 8)
    for s in (-1, 1):
        m.ball((45, s * 11.3, 5), (5.4, 3.4, 5.8), "Mata", 18, 11)
        m.ball((46.4, s * 13.7, 5.2), (2.9, 1.5, 3.5), "Hitam", 12, 8)
        m.tube([(57, s * 5, -5), (62, s * 10, -9), (60, s * 14, -13)], [1.3, 1.0, 0.4], "Meteran", 7)
        # Sirip dada dan sirip perut.
        for root, long, wide in ((np.array((26.0, s * 12.5, -9.0)), 27, 12), (np.array((-8.0, s * 8.0, -17.0)), 18, 9)):
            rows = [[tuple(root + np.array((-0.72 * long * v + w * wide * (0.35 + 0.65 * v), s * 0.74 * long * v, -0.36 * long * v + 1.6 * math.sin(3 * w) * v))) for w in np.linspace(-1, 1, 7)] for v in np.linspace(0, 1, 6)]
            m.sheet(rows, "Daun_Jingga")
    # Sirip punggung berombak.
    rows = [[(28 - 58 * u + 3 - 9 * v, 1.2 * math.sin(u * 9) * v, 21 - 7 * (2 * u - 1) ** 2 + v * (15 * math.sin(math.pi * min(1, u * 0.8 + 0.2)) + 2 * math.sin(u * 25))) for u in np.linspace(0, 1, 15)] for v in np.linspace(0, 1, 4)]
    m.sheet(rows, "Kain_Merah")
    return m.build(0.1)


def ikan_mas_ekor():
    """Ekor ikan mas. Titik asal di pangkalnya, membentang ke X-."""
    m = Model("SM_IkanMasEkor")
    m.ball((-3, 0, 0), (14, 5.2, 8), "Daun_Jingga", 22, 12)
    for s in (-1, 1):
        rows = [[(-8 - 38 * v + 7 * v * (1 - w), 1.5 * math.sin(v * 4 + w * 3) * v, s * (1 + w * (5 + 25 * v))) for w in np.linspace(0, 1, 7)] for v in np.linspace(0, 1, 7)]
        m.sheet(rows, "Kain_Merah")
        rows = [[(x, y * 1.5 + 0.6, z * 0.72) for x, y, z in row] for row in rows]
        m.sheet(rows, "Daun_Jingga")
    return m.build(0.1)


MADE = (kerikil, tali_luncur, karet_ketapel, kantong_ketapel, gagang_luncur, sinar, sinar_alas, air_sungai, kincir_ompong, bilah_kincir, tunggul, pohon_gagak, gagak, gagak_sayap, jamur, teratai, kuncup, batang, tebing, pulau, tiang_luncur, ketapel, lensa,
        kotak_lensa, pasak, loteng_rak, papan_ayun, ikan_mas, ikan_mas_ekor)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    x, made = 0, []
    for f in MADE:
        if which != "semua" and f.__name__ not in which.split(","):
            continue
        obj = f()
        made.append(obj)
        wide = max(obj.dimensions.x, 0.5)
        lift = {"SM_PapanAyun": 3.0, "SM_KincirOmpong": 0.7, "SM_BilahKincir": 0.3, "SM_Ketapel": 0.3, "SM_Pasak": 0.3, "SM_BatangHanyut": 0.3}.get(obj.name, 0)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        obj.location = (x + wide / 2 - off, 0, lift)
        x += wide + 0.4
    bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_lembah.png"), [], (x * 50, x * 75, x * 22 + 60), (x * 50, 0, 200 if which == "tebing" else 90), 40, (2000, 800))
    print("SELESAI")
