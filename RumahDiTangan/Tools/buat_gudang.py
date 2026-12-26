"""Membuat benda bagian Sup Wangi dan Balon Kompor: gudang bawah, payung, jamur, kentongan, pohon jeruk, tungku, dan balon perca.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_gudang.py -- semua   (atau nama fungsinya, dipisah koma)
Ukuran gudang ada di denah.py dan RdtSoup.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model
from buat_halaman import foliage
from buat_model import leaf_cluster, moving_box

rng = np.random.default_rng(404)
TAU = 2 * math.pi
LX, LY, HIGH = denah.GUDANG


def stones(m, axis, at, lo, hi, z0, z1, face, holes=()):
    """Dinding batu kali bersusun. axis = sumbu yang tegak lurus dinding, face = arah hadapnya."""
    z = z0
    while z < z1 - 4:
        tall = min(rng.uniform(34, 50), z1 - z)
        p = lo - rng.uniform(0, 40)
        while p < hi:
            wide = rng.uniform(52, 104)
            a, b = max(p, lo), min(p + wide, hi)
            if b - a > 6 and not any(a < h1 - 2 and b > h0 + 2 and z < h3 - 2 and z + tall > h2 + 2 for h0, h1, h2, h3 in holes):
                deep = rng.uniform(5, 13)
                m.tint = rng.random()
                q0, q1 = (at, at + face * deep)
                if axis == 1:
                    m.box((a + 1.4, q0, z + 1.4), (b - 1.4, q1, z + tall - 1.4), "Batu")
                else:
                    m.box((q0, a + 1.4, z + 1.4), (q1, b - 1.4, z + tall - 1.4), "Batu")
            p += wide
        z += tall
    m.tint = 0


def gudang():
    m = Model("SM_Gudang")
    # Lantai batu lebar.
    m.grid((0, 0, 0), (LX, 0, 0), (0, LY, 0), (0, 0, 1), "Tanah_Gelap", 110)
    m.hull((-LX, -LY, -20), (LX, LY, 0))
    for i in range(20):
        for j in range(8):
            x, y = -LX + 60 + i * 120 + rng.uniform(-5, 5), -LY + 65 + j * 130 + rng.uniform(-5, 5)
            m.tint = rng.random()
            m.box((x - rng.uniform(50, 57), y - rng.uniform(54, 62), -4), (x + rng.uniform(50, 57), y + rng.uniform(54, 62), rng.uniform(1.0, 2.6)), "Batu_Gelap")
    m.tint = 0
    wx, _, wz = denah.GUDANG_JENDELA
    hole = (wx - 78, wx + 78, wz - 62, wz + 62)
    m.quad((0, -LY - 1, HIGH / 2), (LX, 0, 0), (0, 0, HIGH / 2), (0, 1, 0), "Tanah_Gelap")
    stones(m, 1, -LY, -LX, LX, 0, HIGH, 1, (hole,))
    for x, s in ((-LX, 1), (LX, -1)):
        m.quad((x - s, 0, HIGH / 2), (0, LY, 0), (0, 0, HIGH / 2), (s, 0, 0), "Tanah_Gelap")
        stones(m, 0, x, -LY, LY, 0, HIGH, s)
        m.hull((min(x, x - s * 20), -LY, 0), (max(x, x - s * 20), LY, HIGH))
    # Jendela kecil setinggi tanah, terang oleh sore.
    m.quad((wx, -LY + 0.5, wz), (74, 0, 0), (0, 0, 58), (0, 1, 0), "Jendela_Senja")
    for lo, hi in (((-84, -66), (84, -56)), ((-84, 56), (84, 66)), ((-84, -56), (-72, 56)), ((72, -56), (84, 56)), ((-4, -56), (4, 56)), ((-72, -4), (72, 4))):
        m.box((wx + lo[0], -LY, wz + lo[1]), (wx + hi[0], -LY + 17, wz + hi[1]), "Kayu")
    # Dinding depan. Tanpa ini halaman terlihat dari dalam gudang begitu kameranya diputar.
    m.quad((0, LY + 1, HIGH / 2), (LX, 0, 0), (0, 0, HIGH / 2), (0, -1, 0), "Tanah_Gelap")
    stones(m, 1, LY, -LX, LX, 0, HIGH, -1)
    m.hull((-LX, -LY - 20, 0), (LX, -LY, HIGH))
    m.hull((-LX, LY, 0), (LX, LY + 20, HIGH))
    # Langit-langit: papan lantai dapur dan balok besarnya.
    m.grid((0, 0, HIGH), (LX, 0, 0), (0, LY, 0), (0, 0, -1), "Papan", 110)
    for x in range(-1100, 1101, 220):
        m.tint = rng.random() * 0.4
        m.box((x - 13, -LY, HIGH - 34), (x + 13, LY, HIGH), "Kayu")
    m.tint = 0
    m.box((-LX, -30, HIGH - 60), (LX, 6, HIGH - 32), "Kayu")
    for x in (-660, 0, 660):
        m.box((x - 17, LY - 40, 0), (x + 17, LY - 6, HIGH - 32), "Kayu")

    # Ambang tempat Kirana masuk, dengan tangga batu ke lantai.
    x0, x1, y0, y1, z = denah.GUDANG_AMBANG
    m.hull((x0, y0, 0), (x1, y1, z))
    m.box((x0, y0, 0), (x1 - 12, y1 - 12, z - 16), "Batu_Gelap")
    stones(m, 0, x1 - 13, y0, y1, 0, z - 14, 1)
    stones(m, 1, y1 - 13, x0, x1, 0, z - 14, 1)
    for i in range(6):
        m.tint = rng.random()
        m.box((x0 + i * 50 + 1, y0, z - 16), (x0 + i * 50 + 49, y1 + 6, z), "Papan")
    m.tint = 0
    steps, run, w0, w1 = 15, 32.0, -LY, y0
    for i in range(steps):
        high = z * (steps - i) / steps
        a = x1 + (i - 1) * run
        m.tint = rng.random()
        m.box((a, w0, 0), (a + run + 2, w1 - 4, high - 5), "Batu_Gelap")
        m.box((a - 3, w0, high - 7), (a + run, w1, high), "Batu")
        m.hull((a, w0, 0), (a + run, w1, high))
    m.box((x0, w0, 0), (x1 - 30, w1 + 2, z - 1), "Batu")
    m.hull((x0, w0, 0), (x1 - run, w1, z))
    m.tint = 0

    # Lantai batu tinggi di ujung timur: tempat garam.
    x0, x1, y0, y1, z = denah.GUDANG_RAK
    m.hull((x0, y0, 0), (x1, y1, z))
    m.box((x0 + 12, y0, 0), (x1, y1 - 12, z - 12), "Batu_Gelap")
    stones(m, 0, x0 + 13, y0, y1, 0, z - 10, -1)
    stones(m, 1, y1 - 13, x0, x1, 0, z - 10, 1)
    for i in range(4):
        for j in range(7):
            m.tint = rng.random()
            m.box((x0 - 4 + i * 103 + 1, y0 + j * 108 + 1, z - 14), (x0 - 4 + i * 103 + 101, y0 + j * 108 + 107, z - rng.uniform(0, 1.6)), "Batu")
    m.tint = 0
    # Rak gantung sereh, digantung dua rantai dari balok.
    x0, x1, y0, y1, z = denah.GUDANG_SEREH
    m.hull((x0, y0, z - 12), (x1, y1, z))
    for i in range(4):
        m.tint = rng.random()
        m.box((x0, y0 + i * 45 + 1, z - 9), (x1, y0 + i * 45 + 44, z), "Kayu_Muda")
    m.tint = 0
    for x in (x0 + 12, x1 - 12):
        m.box((x - 6, y0, z - 20), (x + 6, y1, z - 9), "Kayu")
        m.tube([(x, y1 - 8, z - 12), (x, y1 - 8, HIGH - 30)], 2.2, "Besi", 8)
        m.beam((x, y0 + 4, z - 90), (x, y1 - 30, z - 16), 9, 9, "Kayu", (1, 0, 0))
    return m.build(1.2)


def kulit_gudang():
    """Selubung tak terlihat yang menahan matahari."""
    m = Model("SM_Kulit_Gudang")
    t = 18
    m.box((-LX - t, -LY - t, -40), (LX + t, LY + t, -22), "Papan")
    m.box((-LX - t, -LY - t, HIGH + 2), (LX + t, LY + t, HIGH + t), "Papan")
    for y in (-LY - t, LY + 2):
        m.box((-LX - t, y, -40), (LX + t, y + t - 2, HIGH + t), "Papan")
    for x in (-LX - t, LX + 2):
        m.box((x, -LY - t, -40), (x + t - 2, LY + t, HIGH + t), "Papan")
    return m.build(0)


def jar(m, x, y, z, size, fill, lid="Kain_Merah"):
    m.lathe([(size * 0.8, 0), (size, size * 0.2), (size, size * 1.5), (size * 0.72, size * 1.8), (size * 0.72, size * 1.95)], "Keramik" if rng.random() < 0.4 else fill, 18, (x, y, z))
    m.lathe([(size * 0.95, size * 1.9), (size * 0.8, size * 2.06), (0, size * 2.12)], lid, 18, (x, y, z))
    m.tube([(x + size * 0.76 * math.cos(a), y + size * 0.76 * math.sin(a), z + size * 1.86) for a in np.linspace(0, TAU, 17)], size * 0.06, "Rafia", 6)


def gudang_isi():
    m = Model("SM_GudangIsi")
    solid = lambda lo, hi: m.hull(lo, hi)
    # Rak toples sepanjang dinding belakang, di bawah jendela.
    for x0 in (-330, 90, 330):
        for z in (40, 104, 168):
            m.tint = rng.random() * 0.4
            m.box((x0, -LY + 8, z - 6), (x0 + 220, -LY + 62, z), "Kayu_Muda")
            x = x0 + 24
            while x < x0 + 200:
                s = rng.uniform(11, 18)
                jar(m, x + s, -LY + 36, z, s, str(rng.choice(("Kue", "Apel", "Kain_Hijau", "Jepit", "Lakban"))), str(rng.choice(("Kain_Merah", "Kain_Biru", "Batik"))))
                x += s * 2 + rng.uniform(6, 22)
        for x in (x0 + 4, x0 + 206):
            m.box((x, -LY + 8, 0), (x + 10, -LY + 60, 196), "Kayu")
        solid((x0, -LY, 0), (x0 + 220, -LY + 64, 196))
    m.tint = 0
    # Gentong air dan karung beras.
    for x, y, s in ((-420, 330, 1.0), (-300, 372, 0.75), (620, 260, 1.05)):
        m.lathe([(34 * s, 0), (56 * s, 26 * s), (60 * s, 60 * s), (46 * s, 96 * s), (38 * s, 104 * s), (44 * s, 112 * s), (40 * s, 113 * s), (34 * s, 104 * s)], "Genteng", 28, (x, y, 0))
        m.lathe([(46 * s, 112 * s), (46 * s, 117 * s), (8 * s, 121 * s), (8 * s, 130 * s), (0, 132 * s)], "Kayu", 24, (x, y, 0))
        solid((x - 48 * s, y - 48 * s, 0), (x + 48 * s, y + 48 * s, 116 * s))
    for x, y, a in ((230, 350, 0.2), (330, 390, -0.4), (278, 366, 0.1)):
        z = 62 if (x, y) == (278, 366) else 0
        m.blob((x, y, z + 30), (50, 34, 32), "Rotan", 2.8, 18, 10, 0.05)
        m.tube([(x + 20, y, z + 56), (x + 30, y, z + 72), (x + 40, y + 4, z + 78)], [11, 6, 10], "Rotan", 10)
    solid((180, 316, 0), (380, 424, 60))
    # Kardus, peti, roda pedati Kakek, dan tangga.
    moving_box(m, (-740, 260, 0), (-630, 370, 78), "GUDANG")
    solid((-740, 260, 0), (-630, 370, 78))
    m.box((-720, 280, 79), (-650, 350, 128), "Kardus")
    for x, y, r in ((-690, 440, 70),):
        m.lathe([(r - 8, -5), (r, -5), (r, 5), (r - 8, 5), (r - 8, -5)], "Kayu", 36, (x, y, r), 1)
        m.lathe([(0, -9), (12, -9), (12, 9), (0, 9)], "Kayu", 18, (x, y, r), 1)
        for i in range(8):
            a = TAU * i / 8
            m.beam((x + 10 * math.cos(a), y, r + 10 * math.sin(a)), (x + (r - 6) * math.cos(a), y, r + (r - 6) * math.sin(a)), 6, 6, "Kayu_Muda", (0, 1, 0))
    # Tempat payung di ambang, dan gantungan bawang serta jagung di balok.
    x, y, z = -985, -215, denah.GUDANG_AMBANG[4]
    m.lathe([(20, 0), (22, 3), (22, 52), (24, 55), (20, 55), (19, 6), (0, 5)], "Rotan", 20, (x, y, z))
    for x in (-880, -440, -220, 220, 440, 880):
        y = rng.uniform(-150, 40)
        m.tube([(x, y, HIGH - 34), (x, y, HIGH - 92)], 1.0, "Rafia", 6)
        kind = rng.choice(("Kain_Putih", "Kue", "Kain_Merah"))
        for i in range(9):
            a, h = i * 2.4, HIGH - 60 - i * 7
            m.ball((x + 8 * math.cos(a), y + 8 * math.sin(a), h), (7, 7, 8), str(kind), 12, 8)
    # Lampu minyak di tiang: dua titik hangat di ruang yang dingin.
    for x, y, z in ((-660, LY - 52, 330), (660, LY - 52, 330), (-1130, -240, 390)):
        m.lathe([(9, 0), (11, 4), (8, 12)], "Besi", 14, (x, y, z))
        m.lathe([(7, 12), (9, 22), (6, 34)], "Lampu", 14, (x, y, z))
        m.lathe([(9, 34), (10, 36), (2, 44), (0, 45)], "Besi", 14, (x, y, z))
        m.tube([(x - 9, y, z + 8), (x - 11, y, z + 40), (x, y, z + 54), (x + 11, y, z + 40), (x + 9, y, z + 8)], 1.0, "Besi", 6)
    # Jamur kecil menyala di sudut dan sela batu.
    for _ in range(46):
        edge = rng.random()
        if edge < 0.55:
            x, y, z = rng.uniform(-1000, 770), -LY + rng.uniform(80, 130), 0
        elif edge < 0.8:
            x, y, z = rng.uniform(800, 1180), rng.uniform(-500, -470), denah.GUDANG_RAK[4]
        else:
            x, y, z = rng.uniform(-560, 760), LY - rng.uniform(20, 70), 0
        mushroom(m, (x, y, z), rng.uniform(5, 13), rng.uniform(8, 22), str(rng.choice(("Nyala_Toska", "Nyala_Toska", "Nyala_Ungu"))))
    # Akar pohon yang menembus dinding di ujung timur.
    for k in range(6):
        x = rng.uniform(300, 1150)
        path = [(x, -LY + 6, HIGH - 30)]
        for i in range(5):
            path.append((path[-1][0] + rng.uniform(-26, 26), -LY + rng.uniform(14, 22), path[-1][2] - rng.uniform(26, 50)))
        m.tube(path, np.linspace(6, 1.5, 6), "Kulit_Kayu", 8)
    return m.build(0.6)


def mushroom(m, at, r, tall, mat):
    x, y, z = at
    m.lathe([(r * 0.34, 0), (r * 0.24, tall * 0.6), (r * 0.3, tall)], "Kain_Putih", 10, at)
    m.lathe([(r * 0.3, tall * 0.92), (r, tall * 0.9), (r * 1.02, tall * 0.98), (r * 0.8, tall + r * 0.42), (r * 0.4, tall + r * 0.66), (0, tall + r * 0.72)], mat, 18, at)


def jamur_batang():
    """Batang jamur raksasa. Titik asal di atas topinya, 285 cm dari lantai."""
    m = Model("SM_JamurBatang")
    m.lathe([(62, -285), (40, -262), (28, -200), (24, -120), (26, -50), (34, -22)], "Kain_Putih", 28)
    for i in range(3):
        a = TAU * i / 3 + 0.4
        mushroom(m, (58 * math.cos(a), 58 * math.sin(a), -285), 20 + 5 * i, 34 + 14 * i, "Nyala_Toska")
    m.lathe([(27, -150), (44, -158), (46, -154), (28, -138)], "Kain_Putih", 28)
    return m.build(0.4)


def jamur_topi():
    """Topi jamur yang membuka kena sinar matahari. Atasnya di z 0, jari-jari 78."""
    m = Model("SM_JamurTopi")
    m.lathe([(24, -24), (72, -17), (78, -12), (77, -8), (66, -2), (40, 0), (0, 0.6)], "Nyala_Toska", 44)
    for i in range(30):
        a = TAU * i / 30
        m.beam((24 * math.cos(a), 24 * math.sin(a), -25), (72 * math.cos(a), 72 * math.sin(a), -18.4), 1.2, 3, "Kain_Putih")
    for r, count, size in ((0, 1, 13), (36, 6, 8), (60, 11, 6)):
        for i in range(count):
            a = TAU * i / count + r
            m.ball((r * math.cos(a), r * math.sin(a), -0.6 if r < 50 else -2.5), (size, size, 2.0), "Kain_Putih", 14, 8)
    m.hull((-62, -62, -14), (62, 62, 0))
    m.hull((-76, -34, -14), (76, 34, -1))
    m.hull((-34, -76, -14), (34, 76, -1))
    return m.build(0.2)


def jamur_nada(name, r, mat):
    """Jamur dinding yang bernyanyi. Menghadap Y+, titik asal di dinding."""
    m = Model("SM_JamurNada_" + name)
    m.tube([(0, 0, -r * 0.9), (0, r * 0.5, -r * 0.8), (0, r * 0.8, -r * 0.3)], [r * 0.34, r * 0.4, r * 0.44], "Kain_Putih", 18)
    m.lathe([(r * 0.4, -r * 0.34), (r, -r * 0.32), (r * 1.06, -r * 0.12), (r * 0.86, r * 0.42), (r * 0.46, r * 0.74), (0, r * 0.84)], mat, 36, (0, r * 0.8, 0))
    # Wajah: dua mata dan mulut bulat yang siap bernyanyi.
    y = r * 0.8 + r * 0.42
    for s in (-1, 1):
        m.ball((s * r * 0.17, y, -r * 0.42), (r * 0.06, r * 0.04, r * 0.09), "Hitam", 12, 8)
        m.ball((s * r * 0.29, y - r * 0.05, -r * 0.56), (r * 0.08, r * 0.03, r * 0.05), "Jepit", 12, 8)
    m.ball((0, y + 0.5, -r * 0.62), (r * 0.09, r * 0.04, r * 0.1), "Hitam", 14, 8)
    for i in range(5):
        a = -0.2 + i * 0.9
        m.ball((r * 0.7 * math.cos(a), r * 0.8 + r * 0.7 * math.sin(a), r * 0.5), (r * 0.12, r * 0.12, r * 0.05), "Kain_Putih", 12, 8)
    return m.build(0.2)


def jamur_nada_a():
    return jamur_nada("A", 52, "Nyala_Merah")


def jamur_nada_b():
    return jamur_nada("B", 42, "Nyala_Kuning")


def jamur_nada_c():
    return jamur_nada("C", 33, "Nyala_Biru")


def jamur_tangga():
    """Jamur papan yang tumbuh dari dinding. Atasnya di z 0, menjorok ke Y+ dari Y -100."""
    m = Model("SM_JamurTangga")
    edge = [(math.cos(a) * 64, -100 + math.sin(a) * 156) for a in np.linspace(0, math.pi, 26)]
    m.prism([(x, y) for x, y in edge], 2, -9, 0, "Nyala_Toska")
    m.prism([(x * 0.93, -100 + (y + 100) * 0.94) for x, y in edge], 2, -17, -9, "Kain_Putih")
    for x, y, s in ((0, -20, 11), (30, -50, 7), (-32, -44, 8), (12, 22, 6), (-20, 14, 5)):
        m.ball((x, y, -0.4), (s, s, 1.8), "Kain_Putih", 14, 8)
    m.hull((-56, -100, -12), (56, 20, 0))
    m.hull((-34, 20, -12), (34, 50, 0))
    return m.build(0.4)


def toples_garam():
    m = Model("SM_ToplesGaram")
    m.lathe([(17, 0), (20, 3), (20, 30), (15, 37), (15, 40)], "Kain_Putih", 28)
    m.lathe([(18, 39), (18, 43), (6, 46), (6, 52), (0, 54)], "Kayu", 24)
    m.lathe([(20.6, 11), (20.6, 25)], "Kain_Biru", 28)
    m.tube([(16 * math.cos(a), 16 * math.sin(a), 38) for a in np.linspace(0, TAU, 21)], 1.2, "Rafia", 6)
    return m.build(0.3)


def sereh():
    m = Model("SM_Sereh")
    m.lathe([(17, 0), (24, 26), (27, 27), (27, 32), (23, 32), (22, 24), (0, 23)], "Genteng", 26)
    m.lathe([(22, 26), (0, 28)], "Tanah_Gelap", 20)
    for i in range(34):
        a, d = rng.uniform(0, TAU), rng.uniform(1, 13)
        x, y = d * math.cos(a), d * math.sin(a)
        tall, out = rng.uniform(46, 84), rng.uniform(10, 38)
        m.tube([(x, y, 25), (x * 1.2, y * 1.2, 44)], [2.2, 1.6], "Kain_Putih", 7)
        path = [(x * 1.2 + out * t ** 2 * math.cos(a), y * 1.2 + out * t ** 2 * math.sin(a), 42 + tall * (t - 0.35 * t ** 3)) for t in np.linspace(0, 1, 6)]
        side = (-math.sin(a), math.cos(a))
        w = [1.8, 2.3, 2.2, 1.7, 1.0, 0.1]
        m.sheet([[(p[0] - side[0] * k, p[1] - side[1] * k, p[2]), (p[0], p[1], p[2] - k * 0.5), (p[0] + side[0] * k, p[1] + side[1] * k, p[2])] for p, k in zip(path, w)], "Kain_Hijau" if i % 3 else "Daun_Terang")
    return m.build(0.2)


def daun_jeruk():
    """Daun jeruk purut: dua helai bersambung. Datar di z 0, panjang 100."""
    m = Model("SM_DaunJeruk")
    def lobe(y0, long, wide):
        rows = []
        for t in np.linspace(0, 1, 9):
            w = wide * math.sin(math.pi * min(1.0, t * 0.96 + 0.04)) ** 0.7
            y = y0 + long * t
            lift = 7 * math.sin(math.pi * t)
            rows.append([(-w, y, lift + w * 0.16), (-w * 0.5, y, lift + w * 0.03), (0, y, lift - 1.5), (w * 0.5, y, lift + w * 0.03), (w, y, lift + w * 0.16)])
        m.sheet(rows, "Daun_Terang")
        m.tube([(0, y0 + long * t, 7 * math.sin(math.pi * t) - 1.0) for t in np.linspace(0, 1, 9)], [1.6, 1.5, 1.4, 1.2, 1.1, 0.9, 0.8, 0.5, 0.2], "Kain_Hijau", 6)
    lobe(-50, 40, 17)
    lobe(-10, 60, 25)
    m.tube([(0, -62, -3), (0, -50, -1)], 1.8, "Kain_Hijau", 6)
    return m.build(0)


def payung():
    """Payung batik Kakek, terbuka. Titik asal di gagang tempat tangan, tudungnya di z 62..108, jari-jari 86."""
    m = Model("SM_Payung")
    n, rows = 8, 7
    R, base, peak = 86, 62, 106
    def at(i, t):
        # Kain di antara dua jari-jari sedikit melendut ke dalam.
        a = TAU * i / n
        return (R * t * math.cos(a), R * t * math.sin(a), peak - (peak - base) * t ** 1.9)
    for i in range(n):
        mat = "Kain_Merah" if i % 2 else "Kain_Emas"
        grid = []
        for k in range(rows + 1):
            t = 0.03 + 0.97 * k / rows
            p, q = np.array(at(i, t)), np.array(at(i + 1, t))
            grid.append([tuple(p + (q - p) * s + np.array((0, 0, -9 * t * math.sin(math.pi * s) * 0.4)) - np.array((*((p + q) / 2)[:2], 0)) * 0.10 * t * math.sin(math.pi * s)) for s in np.linspace(0, 1, 5)])
        m.sheet(grid, mat)
        m.tube([np.array(at(i, t)) - (0, 0, 1.2) for t in np.linspace(0.03, 1.02, 8)], 0.9, "Kayu", 6)
        b = np.array(at(i, 0.52)) - (0, 0, 2)
        m.tube([(0, 0, 58), b], 0.7, "Kayu", 6)
        m.ball(tuple(np.array(at(i, 1.03))), (2.2, 2.2, 2.2), "Logam", 10, 6)
    m.tube([(0, 0, -16), (0, 0, 112)], 1.9, "Kayu", 12)
    m.lathe([(4.6, 54), (4.6, 62), (2, 63)], "Logam", 14)
    m.lathe([(4, 105), (3, 110), (1.6, 118), (0, 121)], "Logam", 14)
    m.tube([(0, 0, -14), (0, 0, -22), (0, 4, -27), (0, 10, -27), (0, 13, -22)], [2.6, 2.7, 2.7, 2.6, 2.2], "Kayu_Muda", 10)
    return m.build(0.2)


def payung_tutup():
    """Payung terlipat, berdiri di tempatnya. Titik asal di ujung bawah."""
    m = Model("SM_PayungTutup")
    m.lathe([(1.2, 0), (2.6, 12), (9, 78), (11, 84), (7, 88), (2.4, 90)], "Kain_Merah", 16)
    for i in range(8):
        a = TAU * i / 8
        m.beam((2.8 * math.cos(a), 2.8 * math.sin(a), 12), (10.6 * math.cos(a), 10.6 * math.sin(a), 82), 2.2, 2.2, "Kain_Emas" if i % 2 else "Kain_Merah", (math.cos(a), math.sin(a), 0))
    m.lathe([(7.4, 50), (7.8, 54), (7.8, 57), (8.2, 60)], "Kain_Biru", 16)
    m.tube([(0, 0, 88), (0, 0, 116), (0, 4, 124), (0, 11, 124), (0, 14, 118)], [1.9, 2.4, 2.7, 2.6, 2.2], "Kayu_Muda", 10)
    return m.build(0.2)


def lubang_gudang():
    """Lubang di lantai dapur dengan bibir kayu. Tutupnya model sendiri, supaya bisa terkunci dulu. Titik asal di lantai."""
    m = Model("SM_LubangGudang")
    m.quad((0, 0, 0.5), (38, 0, 0), (0, 38, 0), (0, 0, 1), "Hitam")
    for a, b in (((-46, -46, 0), (46, -38, 6)), ((-46, 38, 0), (46, 46, 6)), ((-46, -38, 0), (-38, 38, 6)), ((38, -38, 0), (46, 38, 6))):
        m.box(a, b, "Kayu")
    for s in (-1, 1):
        m.box((s * 20 - 3, -16, 0.6), (s * 20 + 3, -10, 26), "Kayu_Muda")
    for z in (8, 20):
        m.box((-20, -15, z), (20, -11, z + 4), "Kayu_Muda")
    return m.build(0.6)


def tutup_gudang():
    """Tutup lubang gudang dalam keadaan tertutup. Titik asal di engselnya, papannya menjulur ke Y+."""
    m = Model("SM_TutupGudang")
    for i in range(3):
        m.box((-43 + i * 28.8, 1, 0), (-43 + i * 28.8 + 27.8, 92, 4.5), "Papan")
    for y in (14, 68):
        m.box((-39, y, 4.5), (39, y + 9, 8), "Kayu")
    for s in (-1, 1):
        m.box((s * 30 - 4, -3, 2), (s * 30 + 4, 24, 6.5), "Besi")
    m.tube([(12 * math.cos(a), 84 + 0.5, 6 + 9 * math.sin(a)) for a in [math.pi * k / 10 for k in range(11)]], 1.4, "Besi", 10)
    return m.build(0.5)


def tutup_loteng():
    """Daun pintu loteng dalam keadaan tertutup, dilihat dari bawah. Titik asal di engselnya, papannya menjulur ke Y+."""
    m = Model("SM_TutupLoteng")
    for i in range(3):
        m.box((-32 + i * 21.4, 0, -4), (-32 + i * 21.4 + 20.8, 64, 0), "Papan")
    for y in (10, 46):
        m.box((-29, y, -7), (29, y + 8, -4), "Kayu")
    for s in (-1, 1):
        m.box((s * 21 - 3, -2, -6), (s * 21 + 3, 18, -2), "Besi")
    m.tube([(8 * math.cos(a), 58, -5 - 8 * math.sin(a)) for a in [math.pi * k / 10 for k in range(11)]], 1.2, "Besi", 10)
    return m.build(0.4)


def tungku():
    """Tungku tanah liat berkaki dengan panci sup. Titik asal di lantai, bibir panci di z 88."""
    m = Model("SM_TungkuSup")
    m.lathe([(24, 0), (28, 4), (22, 16), (30, 34), (38, 46), (38, 52), (31, 52), (26, 42), (0, 40)], "Genteng", 32)
    m.box((-13, 20, 12), (13, 40, 30), "Hitam")
    m.box((-16, 27, 30), (16, 38, 34), "Genteng")
    for i in range(9):
        a, d = rng.uniform(0, TAU), rng.uniform(0, 22)
        m.blob((d * math.cos(a), d * math.sin(a), 43), (6, 5, 4), "Bara", 2.6, 8, 5, 0.2)
    for i in range(3):
        a = TAU * i / 3
        m.box((30 * math.cos(a) - 4, 30 * math.sin(a) - 4, 48), (30 * math.cos(a) + 4, 30 * math.sin(a) + 4, 58), "Genteng")
    m.lathe([(0, 57), (26, 57), (33, 62), (35, 70), (35, 86), (37.5, 87), (37.5, 89), (33, 89), (32.4, 82), (0, 82)], "Blirik", 40)
    for s in (-1, 1):
        m.tube([(s * 35, -8, 78), (s * 42, -7, 80), (s * 43, 0, 80), (s * 42, 7, 80), (s * 35, 8, 78)], 2.0, "Hitam", 8)
    return m.build(0.4)


def kuah():
    """Permukaan sup yang diaduk. Jari-jari 32, titik asal di tengahnya."""
    m = Model("SM_KuahSup")
    m.lathe([(32, 0), (20, 0.6), (0, 0.2)], "Kuah", 32)
    for i in range(16):
        a, d = i * 2.4, 5 + i * 1.6
        mat = ("Daun_Terang", "Kain_Merah", "Kain_Putih", "Jeruk")[i % 4]
        m.blob((d * math.cos(a), d * math.sin(a), 1.2), (3.4, 2.6, 1.6), mat, 2.6, 8, 5, 0.1)
    # Sendok sayur kayu yang ikut berputar.
    m.tube([(17, 0, -2), (22, 0, 10), (30, 0, 46)], [2.0, 1.7, 2.1], "Kayu_Muda", 9)
    return m.build(0.1)


def api():
    m = Model("SM_Api")
    for i, (r, tall) in enumerate(((13, 34), (8, 26), (8, 24), (6, 19))):
        a = TAU * i / 3
        x, y = (0, 0) if i == 0 else (11 * math.cos(a), 11 * math.sin(a))
        m.lathe([(r * 0.5, 0), (r, tall * 0.22), (r * 0.8, tall * 0.5), (r * 0.34, tall * 0.8), (0, tall)], "Nyala_Api", 12, (x, y, 0))
    return m.build(0)


def kentongan(name, long, r, band):
    """Kentongan bambu di tiangnya, menghadap Y+. Titik asal di tanah."""
    m = Model("SM_Kentongan_" + name)
    for s in (-1, 1):
        m.tube([(s * 34, 0, -14), (s * 34, 0, 172)], [5.2, 4.4], "Kulit_Kayu", 12)
        m.lathe([(6, 170), (5, 176), (0, 179)], "Kayu", 12, (s * 34, 0, 0))
    m.tube([(-44, 0, 158), (44, 0, 158)], 4.4, "Kulit_Kayu", 12)
    top, z = 142, 142 - long
    for s in (-1, 1):
        m.tube([(s * r * 0.6, 0, 160), (s * r * 0.5, 0, top - 4)], 1.1, "Rafia", 6)
    m.lathe([(r * 0.86, z), (r, z + 4), (r, z + long * 0.48), (r * 1.08, z + long * 0.5), (r, z + long * 0.52), (r, top - 4), (r * 0.86, top)], "Bambu", 24)
    m.lathe([(0, z), (r * 0.86, z)], "Bambu", 24)
    m.lathe([(r * 0.86, top), (0, top)], "Bambu", 24)
    # Celah suaranya, dan pita kain dengan warna nadanya.
    m.box((-r * 0.2, r * 0.86, z + long * 0.18), (r * 0.2, r + 0.8, z + long * 0.82), "Hitam")
    # Pitanya lebar supaya warnanya terbaca dari jauh, juga di tengah kabut.
    for h in (z + long * 0.16, z + long * 0.84):
        w = long * 0.13
        m.lathe([(r + 0.4, h - w), (r + 1.8, h - w + 1.5), (r + 1.8, h + w - 1.5), (r + 0.4, h + w)], band, 24)
    # Pemukul yang tergantung di sampingnya, dan bendera kecil sewarna.
    m.tube([(46, 0, 156), (47, 2, 120)], 0.8, "Rafia", 5)
    m.tube([(47, 2, 122), (48, 2, 86)], [2.0, 3.6], "Kayu", 10)
    m.sheet([[(-34 + 0, 1, 176 + 26 * v), (-34 + 13 - 6 * abs(v - 0.5), 3, 176 + 26 * (0.5 + (v - 0.5) * 0.6)), (-34 + 30 * (1 - abs(2 * v - 1)), 0, 176 + 26 * 0.5 + (v - 0.5) * 3)] for v in np.linspace(0, 1, 5)], band)
    m.tube([(-34, 0, 172), (-34, 0, 206)], 1.2, "Kayu", 8)
    m.hull((-40, -8, 0), (40, 8, 170))
    return m.build(0.3)


def kentongan_a():
    return kentongan("A", 98, 17, "Kain_Merah")


def kentongan_b():
    return kentongan("B", 76, 13.5, "Kain_Emas")


def kentongan_c():
    return kentongan("C", 56, 10.5, "Kain_Biru")


def pohon_jeruk():
    """Pohon jeruk Nenek: bulat, rapi, penuh buah."""
    crowns = [((0, 0, 268), (112, 108, 84)), ((-62, 30, 232), (74, 70, 58)), ((66, -22, 236), (78, 72, 60)), ((10, 58, 244), (70, 66, 56)), ((-8, -58, 240), (74, 64, 56)), ((0, 0, 330), (72, 70, 48))]

    def trunk(m):
        m.tube([(0, 0, -14), (2, 1, 40), (-3, 3, 96), (2, 0, 150), (0, 0, 220)], [21, 14, 12, 11, 7], "Kulit_Kayu", 16)
        for a in (0.4, 2.4, 4.4):
            m.tube([(0, 0, 118), (30 * math.cos(a), 30 * math.sin(a), 160), (60 * math.cos(a), 60 * math.sin(a), 214)], [8, 6, 3.5], "Kulit_Kayu", 10)
        for i in range(5):
            a = TAU * i / 5
            m.tube([(8 * math.cos(a), 8 * math.sin(a), 12), (26 * math.cos(a), 26 * math.sin(a), 1), (42 * math.cos(a), 42 * math.sin(a), -8)], [9, 7, 2], "Kulit_Kayu", 9)
        for i in range(34):
            c, r = crowns[i % len(crowns)]
            d = rng.normal(size=3)
            d /= np.linalg.norm(d)
            d[2] = -abs(d[2]) * 0.6 if i % 2 else d[2]
            p = np.array(c) + d * np.array(r) * 0.98
            m.ball(tuple(p), (9.5, 9.5, 9.0), "Jeruk", 16, 10)
            m.ball((p[0], p[1], p[2] + 8.6), (2.2, 2.2, 1.2), "Kain_Hijau", 8, 5)
        m.hull((-14, -14, 0), (14, 14, 180))
    return foliage("SM_PohonJeruk", crowns, 27, 5200, ("Daun_Semak",), trunk)


def balon():
    """Selimut perca Nenek yang menggembung jadi balon. Titik asal di mulutnya, dalam cm dunia Luar, tinggi 150."""
    m = Model("SM_BalonPerca")
    n, rows = 14, 11
    mats = ("Kain_Merah", "Kain_Emas", "Kain_Biru", "Kain_Putih", "Kain_Hijau", "Gorden", "Batik")
    def at(i, k):
        t = k / rows
        r = 9 + 60 * math.sin(math.pi * min(1.0, t * 0.94 + 0.03)) ** 0.78 if k < rows else 0.0
        r *= (1 - 0.55 * max(0.0, 0.34 - t) / 0.34)
        a = TAU * i / n
        return np.array((r * math.cos(a), r * math.sin(a), 150 * (t ** 0.92)))
    for k in range(rows):
        for i in range(n):
            p, q, r, s = at(i, k), at(i + 1, k), at(i + 1, k + 1), at(i, k + 1)
            mid = (p + q + r + s) / 4
            out = np.array((mid[0], mid[1], (mid[2] - 85) * 0.8))
            out /= np.linalg.norm(out)
            # Tiap perca menggembung sendiri seperti bantal.
            grid = []
            for v in np.linspace(0, 1, 4):
                row = []
                for u in np.linspace(0, 1, 4):
                    x = (p * (1 - u) + q * u) * (1 - v) + (s * (1 - u) + r * u) * v
                    row.append(tuple(x + out * 3.4 * math.sin(math.pi * u) * math.sin(math.pi * v)))
                grid.append(row)
            m.sheet(grid, mats[(i * 3 + k * 2 + (i * k) % 3) % len(mats)])
    for i in range(0, n, 2):
        m.tube([at(i, k) * 1.004 for k in range(rows + 1)], 0.7, "Rafia", 6)
    m.lathe([(8.6, -2), (10.4, 0), (10.4, 4), (8.8, 5)], "Rotan", 28)
    return m.build(0)


def cincin():
    """Cincin uap wangi, jari-jari 100, menghadap X."""
    m = Model("SM_CincinWangi")
    path = [((3.5 * math.sin(a * 6)), (100 + 5 * math.sin(a * 5)) * math.cos(a), (100 + 5 * math.sin(a * 5)) * math.sin(a)) for a in np.linspace(0, TAU, 73)]
    m.tube(path, [7 + 2.6 * math.sin(a * 5) for a in np.linspace(0, TAU, 73)], "Nyala_Wangi", 12)
    return m.build(0)


def kepul():
    """Gumpalan uap wangi."""
    m = Model("SM_KepulWangi")
    for x, y, z, r in ((0, 0, 0, 10), (8, 3, 3, 7), (-8, -2, 2, 7.4), (2, 7, 5, 6), (-2, -7, 4, 6)):
        m.ball((x, y, z), (r, r, r * 0.86), "Nyala_Wangi", 14, 9)
    return m.build(0)


def pisau():
    """Pisau dapur. Titik asal di pangkal mata pisau, matanya ke X+, sisi tajam di Z 0."""
    m = Model("SM_Pisau")
    m.box((0, -0.25, 0), (15, 0.25, 4.2), "Logam")
    m.box((15, -0.2, 0.6), (17.5, 0.2, 3.4), "Logam")
    m.box((-1.2, -0.8, 1.2), (0, 0.8, 4.4), "Logam")
    m.tube([(-1, 0, 2.9), (-6, 0, 3.0), (-12, 0, 2.6)], [1.25, 1.5, 1.35], "Kayu", 10)
    return m.build(0.08)


def kipas_anyam():
    """Kipas bambu untuk tungku. Titik asal di tengah gagangnya, daunnya ke X+ dan rata di bidang XY."""
    m = Model("SM_KipasAnyam")
    m.tube([(-7, 0, 0), (0, 0, 0), (10, 0, 0), (30, 0, 0)], [1.35, 1.25, 1.0, 0.6], "Bambu", 10)
    n, wide, x0 = 9, 26.0, 9.0
    w = wide / n
    for i in range(n):
        for j in range(n):
            # Anyaman dua-dua: helai yang di atas bergantian.
            up = (i + j) % 2
            cx, cy = x0 + (i + 0.5) * w, (j + 0.5) * w - wide / 2
            m.box((cx - w * 0.53, cy - w * 0.46, 0.15 if up else -0.45), (cx + w * 0.53, cy + w * 0.46, 0.5 if up else -0.1), "Rotan")
    edge = [(x0, -wide / 2, 0), (x0 + wide, -wide / 2, 0), (x0 + wide, wide / 2, 0), (x0, wide / 2, 0), (x0, -wide / 2, 0)]
    for a, b in zip(edge, edge[1:]):
        m.tube([a, b], 0.8, "Kain_Merah", 8)
    return m.build(0)


def sereh_potong():
    """Batang sereh di talenan, 21 cm ke X+, titik asal di ujung yang diiris."""
    m = Model("SM_SerehPotong")
    for y, r in ((-1.7, 1.25), (1.0, 1.4), (-0.2, 1.1)):
        z = r + (1.9 if y == -0.2 else 0)
        m.tube([(0, y, z), (9, y, z), (16, y * 1.2, z), (21, y * 1.5, z + 0.3)], [r, r, r * 0.8, r * 0.4], "Kain_Putih", 9)
        m.tube([(11, y, z), (17, y * 1.2, z), (21.6, y * 1.6, z + 0.4)], [r * 1.02, r * 0.86, r * 0.45], "Daun_Terang", 9)
    return m.build(0.05)


def sereh_iris():
    """Tumpukan irisan sereh. Titik asal di tengah bawah."""
    m = Model("SM_SerehIris")
    for i in range(34):
        a, d = i * 2.4, 0.9 * math.sqrt(i)
        z = max(0.0, 2.6 - d * 0.5) * rng.uniform(0.4, 1.0)
        m.lathe([(0, z), (1.1, z), (1.1, z + 0.45), (0, z + 0.45)], "Kain_Putih" if i % 3 else "Daun_Terang", 9, (d * math.cos(a), d * math.sin(a), 0))
    return m.build(0)


MADE = (gudang, kulit_gudang, gudang_isi, jamur_batang, jamur_topi, jamur_nada_a, jamur_nada_b, jamur_nada_c, jamur_tangga, toples_garam, sereh, daun_jeruk, payung, payung_tutup, lubang_gudang, tutup_gudang, tutup_loteng,
        tungku, kuah, api, kentongan_a, kentongan_b, kentongan_c, pohon_jeruk, balon, cincin, kepul, pisau, kipas_anyam, sereh_potong, sereh_iris)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    x, made = 0, []
    for f in MADE:
        if which != "semua" and f.__name__ not in which.split(","):
            continue
        obj = f()
        made.append(obj)
        if obj.name in ("SM_Gudang", "SM_GudangIsi", "SM_Kulit_Gudang"):
            obj.hide_render = which == "semua"
            if which == "semua":
                continue
        wide = max(obj.dimensions.x, 0.3)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        low = min(c[2] for c in obj.bound_box)
        if which == "semua" or len(which.split(",")) > 2:
            obj.location = (x + wide / 2 - off, 0, -low)
            x += wide + 0.25
    if x:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_gudang.png"), [], (x * 50, x * 60, x * 14), (x * 50, 0, 110), 40, (2600, 700))
    else:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_gudang.png"), [], (0, 1500, 700), (0, 0, 240), 80, (2000, 900))
    print("SELESAI")
