"""Membuat Kampung Lereng Jingga di sekeliling rumah Nenek: rumah warga, warung Bu Minah, balai, sawah bertingkat, dan isinya.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_kampung.py -- semua|nama,nama
Angka letaknya di denah.py, pemasangannya di village() di Tools/unreal/level.py. Yang bergerak digerakkan oleh RdtVillage.cpp.
Muka semua bangunan menghadap X+, lantainya di z 0, dan pondasinya dalam supaya tidak menggantung di lereng.
"""
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model, export, make_object, ramp
from buat_halaman import height, kisi, noise

rng = np.random.default_rng(145)
TAU = 2 * math.pi
HERE = os.path.dirname(os.path.abspath(__file__))


def tabel():
    """Tinggi tanah dari kisi SM_Tanah yang sebenarnya, untuk level.py dan sawah. x -7000..6000 dan y -8000..8000, tiap 100 cm."""
    xs, ys = kisi()
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    z = height(gx, gy) + np.vectorize(denah.tinggi_lembah)(gx, gy)
    x, y = np.arange(-7000, 6001, 100.0), np.arange(-8000, 8001, 100.0)
    across = np.array([np.interp(y, ys, row) for row in z])
    return x, y, np.array([np.interp(x, xs, column) for column in across.T]).T


GX, GY, GZ = tabel()


def tanah_di(x, y):
    i, j = min(max((x + 7000) / 100, 0), len(GX) - 1.001), min(max((y + 8000) / 100, 0), len(GY) - 1.001)
    a, b = int(i), int(j)
    return sum(GZ[a + p][b + q] * abs(1 - p - i + a) * abs(1 - q - j + b) for p in (0, 1) for q in (0, 1))


def simpan_tinggi():
    with open(os.path.join(HERE, "kampung.json"), "w") as file:
        json.dump(np.round(GZ, 1).tolist(), file)


def muka(m, pts, out, mat, part):
    """Satu muka yang pasti menghadap ke arah out, apa pun urutan titiknya."""
    p = np.array(pts, float)
    turn = sum(np.cross(a - p[0], b - p[0]) for a, b in zip(p[1:], p[2:]))
    # Pencerminan Y membalik arah putaran titik.
    m.poly([tuple(q) for q in (p[::-1] if turn @ np.array(out, float) > 0 else p)], mat, part)


# ---- bagian bangunan ----

def genteng(m, eave, ridge, rows, cols, mat="Genteng", bump=5.0):
    """Satu bidang atap. eave dan ridge = pasangan titik ujung sisi bawah dan sisi atas, dilihat dari luar dari kiri ke kanan."""
    e0, e1, r0, r1 = (np.array(p, float) for p in (*eave, *ridge))
    out = np.cross(e1 - e0, (r0 + r1) / 2 - (e0 + e1) / 2)
    out *= (1 if out[2] > 0 else -1) / np.linalg.norm(out)
    down = (e0 + e1) / 2 - (r0 + r1) / 2
    at = lambda u, t: (e0 * (1 - u) + e1 * u) * (1 - t) + (r0 * (1 - u) + r1 * u) * t
    for row in range(rows):
        low, high = row / rows, min(1.0, (row + 1.12) / rows)
        for col in range(cols):
            m.tint = float(np.clip(rng.normal(0.42, 0.28), 0, 1))
            part = m.begin(grain=1, size=0)
            prev = None
            for i in range(5):
                u, wave = (col + i / 4) / cols, bump * math.sin(i / 4 * math.pi)
                pair = at(u, low) + out * (wave + 5.0), at(u, high) + out * (wave + 1.0), at(u, low) + out * -1.0
                if prev is not None:
                    muka(m, (prev[0], pair[0], pair[1], prev[1]), out, mat, part)
                    muka(m, (prev[2], pair[2], pair[0], prev[0]), down, mat, part)
                prev = pair
    m.tint = 0.0
    muka(m, [p - out * 3 for p in (e0, r0, r1, e1)], -out, "Kayu", m.begin(size=0))


def pelana(m, half, long, eave, top, over_x, over_y, mat="Genteng", wall="Plester"):
    """Atap pelana. Bubungannya di sumbu Y; dinding segitiganya di kedua ujung."""
    a, b = half + over_x, long + over_y
    low = eave - (top - eave) * over_x / half
    rows, cols = max(4, round(math.hypot(a, top - low) / 34)), max(6, round(2 * b / 30))
    genteng(m, ((a, -b, low), (a, b, low)), ((0, -b, top), (0, b, top)), rows, cols, mat)
    genteng(m, ((-a, b, low), (-a, -b, low)), ((0, b, top), (0, -b, top)), rows, cols, mat)
    m.tube([(0, y, top + 7 + 1.5 * math.sin(y * 0.3)) for y in np.linspace(-b - 3, b + 3, 25)], 10, mat, 8)
    for s in (-1, 1):
        m.prism([(eave - 2, -half), (eave - 2, half), (top - 6, 0)], 1, s * long - 5, s * long + 5, wall)
        for side in (-1, 1):
            m.beam((side * (a + 2), s * (b + 1), low + 2), (0, s * (b + 1), top + 4), 7, 17, "Kayu", (0, 0, 1))
    for y in np.linspace(-b + 12, b - 12, 9):
        for side in (-1, 1):
            m.beam((side * (half - 4), y, eave - 6), (side * (a - 5), y, low - 6), 7, 8, "Kayu")


def limas(m, half, long, eave, top, over, crest, mat="Genteng"):
    """Atap limasan: empat bidang, bubungan sepanjang 2 x crest di sumbu Y."""
    a, b = half + over, long + over
    low = eave - (top - eave) * over / half
    rows = max(4, round(math.hypot(a, top - low) / 34))
    genteng(m, ((a, -b, low), (a, b, low)), ((0, -crest, top), (0, crest, top)), rows, round(2 * b / 32), mat)
    genteng(m, ((-a, b, low), (-a, -b, low)), ((0, crest, top), (0, -crest, top)), rows, round(2 * b / 32), mat)
    genteng(m, ((a, b, low), (-a, b, low)), ((0, crest, top), (0, crest, top)), rows, round(2 * a / 32), mat)
    genteng(m, ((-a, -b, low), (a, -b, low)), ((0, -crest, top), (0, -crest, top)), rows, round(2 * a / 32), mat)
    m.tube([(0, y, top + 6) for y in np.linspace(-crest - 6, crest + 6, 9)], 10, mat, 8)
    for x in (-1, 1):
        for y in (-1, 1):
            m.tube([(0, y * crest, top + 5), (x * a, y * b, low + 6)], 9, mat, 8)
    m.quad((0, 0, low + 3), (a - 4, 0, 0), (0, b - 4, 0), (0, 0, -1), "Kayu_Muda")


def jendela(m, center, wide, high, axis, sign, frame="Kayu", glass="Jendela_Senja", shutter=None):
    """Jendela menyala dengan bingkai dan kisi. axis 0 = di dinding X, 1 = di dinding Y."""
    c, u, n = np.array(center, float), np.zeros(3), np.zeros(3)
    u[1 - axis], n[axis] = 1.0, sign
    up = np.array((0, 0, 1.0))
    m.quad(tuple(c + n * 1.2), tuple(u * wide), tuple(up * high), tuple(n), glass)

    def bar(at, a, b, thick):
        p = np.abs(u) * a + up * b + np.abs(n) * thick
        m.box(tuple(at - p), tuple(at + p), frame)
    for s in (-1, 1):
        bar(c + u * s * (wide + 3), 4, high + 7, 5)
        bar(c + up * s * (high + 3), wide + 7, 4, 5)
    bar(c + n * 1.5, 1.8, high, 1.6)
    bar(c + n * 1.5 + up * high * 0.25, wide, 1.8, 1.6)
    if shutter:
        for s in (-1, 1):
            at = c + u * s * (wide * 1.5 + 9) + n * 3
            half = np.abs(u) * wide * 0.5 + up * (high + 3) + np.abs(n) * 1.6
            m.box(tuple(at - half), tuple(at + half), shutter)
            for k in (-0.5, 0.0, 0.5):
                bar(at + n * 1.6 + up * k * high, wide * 0.42, 1.4, 1.4)


def pintu(m, x, y, high, mat, sign=1):
    m.box((x - 3, y - 44, 0), (x + 3 * sign, y + 44, high), mat)
    for k in (-1, 1):
        m.box((x + sign * 2, y + k * 21 - 15, 20), (x + sign * 5, y + k * 21 + 15, high * 0.42), "Kayu_Muda")
        m.box((x + sign * 2, y + k * 21 - 15, high * 0.5), (x + sign * 5, y + k * 21 + 15, high - 16), "Kayu_Muda")
        m.box((x - 4, y + k * 48 - 4, 0), (x + sign * 7, y + k * 48 + 4, high + 8), "Kayu")
    m.box((x - 4, y - 52, high), (x + sign * 7, y + 52, high + 9), "Kayu")
    m.ball((x + sign * 7, y + 5, high * 0.46), (2.4, 2.4, 2.4), "Logam", 10, 6)


def rumah_a():
    """Rumah tembok beratap pelana dengan teras bertiang."""
    m = Model("SM_RumahWargaA")
    m.box((-215, -305, -190), (255, 305, 26), "Batu", skip=("z-",))
    m.box((-200, -290, 26), (150, 290, 285), "Plester", skip=("z-", "z+"))
    m.box((-203, -293, 26), (153, 293, 82), "Cat_Hijau", skip=("z-",))
    for x in (-200, 150):
        for y in (-290, 290):
            m.box((x - 9, y - 9, 26), (x + 9, y + 9, 285), "Kayu")
    pelana(m, 205, 290, 285, 455, 98, 44)
    # Teras depan: atap sendiri yang lebih landai, tiang, dan pagar rendah.
    for y in (-270, -96, 96, 270):
        m.box((232, y - 6, 26), (244, y + 6, 250), "Kayu")
        for s in (-1, 1):
            m.beam((238, y, 205), (238, y + s * 34, 246), 6, 7, "Kayu", (1, 0, 0))
    m.box((230, -300, 246), (246, 300, 258), "Kayu")
    for a, b in ((-270, -96), (96, 270)):
        m.box((234, a, 72), (242, b, 79), "Kayu_Muda")
        for y in np.linspace(a + 14, b - 14, 8):
            m.box((236, y - 3, 26), (240, y + 3, 73), "Kayu_Muda")
    m.box((255, -62, -190), (285, 62, 10), "Batu", skip=("z-",))
    m.box((285, -62, -190), (315, 62, -8), "Batu", skip=("z-",))
    pintu(m, 151, 0, 208, "Cat_Biru")
    for y in (-178, 178):
        jendela(m, (151, y, 168), 40, 46, 0, 1, shutter="Cat_Hijau")
    for s in (-1, 1):
        for x in (-110, 45):
            jendela(m, (x, s * 291, 172), 34, 42, 1, s)
        jendela(m, (0, s * 296, 345), 16, 18, 1, s)
    jendela(m, (-201, -120, 172), 38, 42, 0, -1)
    # Isi terasnya: bangku, pot, dan lampu.
    m.box((168, 130, 62), (204, 240, 69), "Kayu_Muda")
    for y in (138, 232):
        m.box((172, y - 4, 26), (200, y + 4, 62), "Kayu")
    for y in (-250, -205, 262):
        m.lathe([(0, 26), (11, 26), (16, 50), (18, 50), (18, 55), (0, 55)], "Genteng", 16, (212, y, 0))
        m.blob((212, y, 70), (19, 19, 19), "Daun_Terang", 2.3, 12, 8, 0.4)
    m.ball((196, 0, 236), (9, 9, 9), "Jendela_Senja", 14, 9)
    # Cerobong dapur di belakang.
    m.box((-150, 150, 330), (-106, 194, 500), "Bata")
    m.box((-157, 143, 500), (-99, 201, 512), "Batu")
    m.build(1.2)


def rumah_b():
    """Rumah panggung dari anyaman bambu, beratap ijuk."""
    m = Model("SM_RumahWargaB")
    for x in (-170, 0, 170):
        for y in (-240, -80, 80, 240):
            m.tube([(x, y, -190), (x, y, 96)], 11, "Kulit_Kayu", 10)
            m.blob((x, y, -2), (21, 21, 10), "Batu", 3, 12, 6, 0.1)
    m.box((-200, -270, 92), (270, 270, 106), "Papan")
    m.box((-184, -254, 106), (150, 254, 316), "Rotan", skip=("z-", "z+"))
    for z in (112, 210, 306):
        m.box((-189, -259, z - 5), (155, 259, z + 5), "Bambu", skip=("z-", "z+"))
    for x in (-184, -17, 150):
        for y in (-254, 254):
            m.tube([(x, y, 100), (x, y, 318)], 8, "Bambu", 10)
    pelana(m, 190, 256, 314, 520, 118, 56, "Kulit_Kayu", "Rotan")
    pintu_z = 106
    m.box((148, -40, pintu_z), (156, 40, 280), "Papan")
    m.box((152, -48, pintu_z), (160, -40, 288), "Bambu")
    m.box((152, 40, pintu_z), (160, 48, 288), "Bambu")
    m.box((152, -48, 280), (160, 48, 289), "Bambu")
    for y in (-150, 150):
        jendela(m, (151, y, 216), 42, 36, 0, 1, "Bambu")
    for s in (-1, 1):
        jendela(m, (-20, s * 255, 216), 46, 36, 1, s, "Bambu")
    jendela(m, (-185, 60, 216), 40, 34, 0, -1, "Bambu")
    # Pagar beranda dan tangga.
    for a, b in ((-262, -58), (58, 262)):
        m.tube([(262, a, 158), (262, b, 158)], 5, "Bambu", 8)
        for y in np.linspace(a, b, 7):
            m.tube([(262, y, 104), (262, y, 158)], 3.6, "Bambu", 8)
    for y in (-52, 52):
        m.beam((262, y, 100), (372, y, -40), 8, 16, "Kayu", (0, 0, 1))
    for i in range(5):
        x, z = 280 + i * 21, 80 - i * 26
        m.box((x - 13, -52, z), (x + 13, 52, z + 6), "Papan")
    for y in (-262, 262):
        m.tube([(262, y, 104), (262, y, 234)], 7, "Bambu", 10)
    # Kendi dan jemuran padi di beranda, kayu bakar di kolong.
    m.lathe([(0, 106), (15, 106), (24, 124), (22, 142), (10, 152), (13, 160), (0, 160)], "Bata", 18, (222, 205, 0))
    m.lathe([(0, 107), (44, 107), (50, 114), (46, 115), (42, 110), (0, 110)], "Rotan", 24, (212, -190, 0))
    m.lathe([(40, 110), (24, 118), (0, 122)], "Kain_Emas", 20, (212, -190, 0))
    for i in range(14):
        z, y = 9 + 15 * (i // 5), -170 + (i % 5) * 17 + (i // 5) * 8
        m.tube([(-150, y, z), (-20, y + rng.uniform(-3, 3), z)], 7.6, "Kulit_Kayu", 8)
    m.build(1.0)


def rumah_c():
    """Rumah limasan bercat putih dan bata, dengan pintu merah."""
    m = Model("SM_RumahWargaC")
    m.box((-245, -365, -190), (235, 365, 22), "Batu", skip=("z-",))
    m.box((-220, -340, 22), (120, 340, 270), "Cat_Putih", skip=("z-", "z+"))
    m.box((-224, -344, 22), (124, 344, 96), "Bata", skip=("z-",))
    limas(m, 235, 350, 268, 470, 76, 150)
    m.box((-220, -340, 262), (212, 340, 270), "Kayu")
    for y in (-330, -110, 110, 330):
        m.lathe([(17, 22), (17, 34), (12, 38), (10.5, 250), (15, 258), (15, 264)], "Cat_Putih", 14, (205, y, 0))
    pintu(m, 121, -60, 204, "Cat_Merah")
    for y in (-230, 110, 240):
        jendela(m, (121, y, 172), 36, 46, 0, 1, "Kayu", shutter="Cat_Merah" if y != 110 else None)
    for s in (-1, 1):
        for x in (-140, 20):
            jendela(m, (x, s * 341, 172), 34, 44, 1, s)
    for y in (-150, 150):
        jendela(m, (-221, y, 172), 40, 44, 0, -1)
    m.box((235, -120, -190), (268, 0, 6), "Batu", skip=("z-",))
    # Kursi teras, pot gantung, dan sepeda yang disandarkan digantikan tumpukan kardus panen.
    for y in (150, 255):
        m.box((150, y - 27, 56), (196, y + 27, 62), "Rotan")
        m.box((146, y - 27, 62), (153, y + 27, 118), "Rotan")
        for x in (153, 191):
            for k in (-22, 22):
                m.box((x - 3, y + k - 3, 22), (x + 3, y + k + 3, 56), "Rotan")
    for y in (-220, 0, 220):
        m.tube([(205, y, 262), (205, y, 214)], 1.0, "Rafia", 5)
        m.lathe([(0, 198), (11, 198), (15, 214), (13, 214), (0, 208)], "Rotan", 14, (205, y, 0))
        m.blob((205, y, 220), (20, 20, 13), "Daun_Terang", 2.3, 12, 7, 0.5)
    m.build(1.2)


def warung():
    """Warung kecil Bu Minah: meja pajangan, tirai bergaris, toples kerupuk, dan pisang bergantung. Menempel di samping rumahnya."""
    m = Model("SM_Warung")
    m.box((-110, -150, -60), (110, 150, 10), "Batu", skip=("z-",))
    for x in (-100, 100):
        for y in (-140, 140):
            m.box((x - 6, y - 6, 10), (x + 6, y + 6, 250 if x < 0 else 222), "Kayu")
    m.box((-104, -140, 10), (-96, 140, 240), "Rotan")
    for s in (-1, 1):
        m.box((-100, s * 140 - 3, 10), (100, s * 140 + 3, 96), "Papan")
    m.box((62, -140, 10), (106, 140, 92), "Papan")
    m.box((54, -148, 92), (118, 148, 100), "Kayu_Muda")
    genteng(m, ((158, -168, 212), (158, 168, 212)), ((-122, -168, 272), (-122, 168, 272)), 8, 11, "Genteng")
    m.box((-122, -168, 258), (-112, 168, 270), "Kayu")
    # Tirai bergaris yang melengkung keluar.
    stripes = 11
    for i in range(stripes):
        y0, y1 = -150 + i * 300 / stripes, -150 + (i + 1) * 300 / stripes
        rows = [[(112 + 62 * t, y, 214 - 46 * t ** 1.4 + (0 if t < 1 else -5 * math.sin(math.pi * k))) for k, y in ((0, y0), (0.5, (y0 + y1) / 2), (1, y1))] for t in (0, 0.35, 0.7, 1.0)]
        m.sheet(rows, "Kain_Merah" if i % 2 else "Kain_Putih")
    # Rak belakang berisi botol, lalu barang di meja.
    for z in (120, 166):
        m.box((-95, -128, z), (-66, 128, z + 5), "Papan")
        for i in range(11):
            y = -116 + i * 23 + rng.uniform(-3, 3)
            mat = ("Kain_Hijau", "Kain_Emas", "Kain_Merah", "Kain_Biru", "Keramik")[int(rng.integers(5))]
            r = rng.uniform(6, 8)
            m.lathe([(0, z + 5), (r, z + 5), (r, z + 22), (r * 0.4, z + 28), (r * 0.4, z + 33), (0, z + 33)], mat, 12, (-80, y, 0))
    for i, (y, mat) in enumerate(((-118, "Kain_Emas"), (-84, "Kain_Putih"), (-50, "Kain_Emas"), (96, "Kue"), (124, "Jeruk"))):
        m.lathe([(0, 100), (13, 100), (13, 124), (0, 124)], mat, 16, (86, y, 0))
        m.lathe([(14, 124), (14, 131), (0, 133)], "Kain_Merah", 16, (86, y, 0))
    for i in range(12):
        a = i * 2.4
        m.ball((86 + 14 * math.cos(a) * (i % 3) / 2, 24 + 30 * math.sin(a) * (0.4 + 0.6 * (i % 2)), 106 + 6 * (i % 2)), (6.4, 6.4, 6), "Jeruk", 12, 8)
    # Tidak tepat di depan muka Bu Minah.
    for y in (-88, 112):
        m.tube([(104, y, 208), (104, y, 186)], 1.0, "Rafia", 5)
        for k in range(9):
            a = k * 2.399
            d = np.array((math.cos(a), math.sin(a), 0))
            z = 184 - k * 3.4
            m.tube([np.array((104, y, z)) + d * 3, np.array((104, y, z - 9)) + d * 9, np.array((104, y, z - 21)) + d * 9], [2.6, 3.8, 1.4], "Pisang", 9)
    for y in (-130, 130):
        m.ball((112, y, 196), (8, 8, 8), "Jendela_Senja", 14, 9)
    # Papan nama di atas tirai.
    m.box((116, -92, 222), (122, 92, 262), "Kayu")
    m.picture((122.6, 0, 242), (0, -86, 0), (0, 0, 17), (1, 0, 0), "Papan_Kampung", (0, 0.5, 1, 1))
    # Bangku panjang untuk pembeli.
    m.box((176, -96, 42), (206, 96, 48), "Kayu_Muda")
    for y in (-82, 82):
        m.box((180, y - 4, -30), (202, y + 4, 42), "Kayu")
    m.hull((-110, -150, -60), (110, 150, 10))
    m.hull((54, -148, 10), (118, 148, 100))
    m.hull((-106, -144, 10), (-94, 144, 250))
    for s in (-1, 1):
        m.hull((-106, s * 140 - 8, 10), (106, s * 140 + 8, 96))
    m.hull((174, -97, -30), (208, 97, 48))
    m.build(1.0)


def gapura():
    """Gapura kampung di atas jalan, tepat di luar pagar barat. Tulisannya terbaca dari halaman."""
    m = Model("SM_Gapura")
    for s in (-1, 1):
        y = s * 205
        m.box((-34, y - 34, -90), (34, y + 34, 30), "Batu", skip=("z-",))
        m.box((-25, y - 25, 30), (25, y + 25, 258), "Bata")
        for z, r in ((36, 30), (128, 28), (252, 31), (272, 24), (290, 17)):
            m.box((-r, y - r, z - 6), (r, y + r, z + 9), "Batu")
        m.prism([(y - 15, 298), (y + 15, 298), (y, 338)], 0, -13, 13, "Bata")
        m.box((-5, y - s * 25 - 1, 150), (5, y - s * 25 + 1, 205), "Kain_Merah")
        # Janur melengkung ke luar dari tiangnya, supaya tidak menutupi tulisan.
        path = [np.array((22, y + s * 30, 230)) + np.array((0, s * 62 * t, 74 * math.sin(t * 2.5) - 24 * t)) for t in np.linspace(0, 1.15, 12)]
        m.tube(path, np.linspace(2.8, 0.8, 12), "Bambu", 7)
        for k, p in enumerate(path[2:]):
            m.sheet([[tuple(p + (0, -3, 0)), tuple(p + (0, 3, 0))], [tuple(p + (4, -2, -15 - k)), tuple(p + (4, 2, -15 - k))], [tuple(p + (1, -0.4, -30 - k)), tuple(p + (1, 0.4, -30 - k))]], "Kain_Emas" if k % 2 else "Daun_Terang")
    m.box((-10, -186, 226), (10, 186, 306), "Kayu")
    m.box((-16, -196, 304), (16, 196, 314), "Kayu_Muda")
    m.box((-16, -196, 218), (16, 196, 228), "Kayu_Muda")
    for s in (-1, 1):
        m.picture((s * 10.8, 0, 266), (0, -s * 178, 0), (0, 0, 36), (s, 0, 0), "Papan_Kampung", (0, 0, 1, 0.5))
    genteng(m, ((44, -214, 316), (44, 214, 316)), ((0, -200, 352), (0, 200, 352)), 2, 14)
    genteng(m, ((-44, 214, 316), (-44, -214, 316)), ((0, 200, 352), (0, -200, 352)), 2, 14)
    m.tube([(0, -206, 357), (0, 206, 357)], 8, "Genteng", 8)
    for s in (-1, 1):
        m.hull((-34, s * 205 - 34, -90), (34, s * 205 + 34, 300))
    m.build(1.0)


def balai():
    """Balai kampung: atap bersusun di atas tiang, tanpa dinding, terang di dalamnya. Semua warga sedang di sini."""
    m = Model("SM_Balai")
    m.box((-420, -420, -200), (420, 420, 34), "Batu", skip=("z-",))
    m.box((-400, -400, 34), (400, 400, 40), "Papan", skip=("z-",))
    for i, x in enumerate((-370, -125, 125, 370)):
        for j, y in enumerate((-370, -125, 125, 370)):
            inner = i in (1, 2) and j in (1, 2)
            m.box((x - 11, y - 11, 40), (x + 11, y + 11, 440 if inner else 268), "Kayu")
            m.box((x - 18, y - 18, 40), (x + 18, y + 18, 62), "Batu")
    for c, z in ((370, 262), (125, 430)):
        for s in (-1, 1):
            m.box((s * c - 9, -c - 12, z - 9), (s * c + 9, c + 12, z + 9), "Kayu_Muda")
            m.box((-c - 12, s * c - 9, z - 9), (c + 12, s * c + 9, z + 9), "Kayu_Muda")
    a, b, low, mid = 455, 165, 250, 392
    for turn in range(4):
        r = lambda x, y, z, t=turn: tuple(np.array((x * math.cos(t * TAU / 4) - y * math.sin(t * TAU / 4), x * math.sin(t * TAU / 4) + y * math.cos(t * TAU / 4), z)))
        genteng(m, (r(a, -a, low), r(a, a, low)), (r(b, -b, mid), r(b, b, mid)), 10, 26)
        genteng(m, (r(190, -190, 432), r(190, 190, 432)), (r(0, -34 if turn % 2 else 0, 640), r(0, 34 if turn % 2 else 0, 640)), 8, 12)
    m.lathe([(22, 632), (16, 652), (20, 660), (9, 676), (0, 700)], "Logam", 14)
    # Lampu gantung dan panggung kecil dengan gong dan kendang.
    for x in (-240, 0, 240):
        for y in (-240, 0, 240):
            m.tube([(x, y, 300), (x, y, 226)], 1.2, "Hitam", 5)
            m.ball((x, y, 214), (15, 15, 13), "Jendela_Senja", 14, 9)
    m.box((-300, -150, 40), (-180, 150, 66), "Kayu_Muda")
    m.tube([(-240, -80, 66), (-240, -80, 200), (-240, 10, 200), (-240, 10, 66)], 5, "Kayu", 8)
    m.lathe([(0, -5), (44, -5), (48, 4), (14, 5), (11, 11), (0, 12)], "Logam", 28, (-240, -35, 132), 0)
    for y in (60, 110):
        m.lathe([(20, -34), (25, 0), (18, 34)], "Kayu", 18, (-236, y, 94), 1)
        m.lathe([(0, 34), (18, 34)], "Kain_Putih", 18, (-236, y, 94), 1)
    # Meja panjang berisi hasil panen.
    for y in (-250, 250):
        m.box((-120, y - 34, 104), (250, y + 34, 111), "Kayu_Muda")
        for x in (-105, 65, 235):
            m.box((x - 5, y - 26, 40), (x + 5, y + 26, 104), "Kayu")
        for i in range(8):
            x, mat = -98 + i * 46, ("Jeruk", "Kain_Emas", "Daun_Terang", "Apel")[i % 4]
            m.lathe([(0, 111), (13, 111), (19, 121), (17, 121), (0, 116)], "Rotan", 14, (x, y, 0))
            m.blob((x, y, 124), (14, 14, 11), mat, 2.2, 12, 8, 0.2)
    m.build(1.2)


def pos_ronda():
    m = Model("SM_PosRonda")
    for x in (-80, 80):
        for y in (-95, 95):
            m.box((x - 6, y - 6, -60), (x + 6, y + 6, 214), "Bambu")
    m.box((-88, -103, 52), (88, 103, 62), "Papan")
    m.box((-84, -98, 62), (-78, 98, 206), "Rotan")
    for s in (-1, 1):
        m.box((-80, s * 95 - 3, 62), (80, s * 95 + 3, 112), "Rotan")
    pelana(m, 92, 100, 212, 288, 42, 26, "Genteng", "Rotan")
    # Gantungan kentongan yang kosong: kentongannya masih di rumah Nenek, lihat RdtTitip.
    m.tube([(84, 60, 200), (104, 60, 203)], 2.0, "Kayu", 8)
    m.tube([(102, 60, 203), (102, 60, 186), (105, 60, 181), (102, 60, 177), (99, 60, 180)], 0.9, "Rotan", 6)
    m.ball((0, 0, 196), (9, 9, 9), "Jendela_Senja", 14, 9)
    m.hull((-88, -103, -60), (88, 103, 62))
    m.hull((-88, -103, 62), (-74, 103, 214))
    for s in (-1, 1):
        m.hull((-86, s * 95 - 8, 62), (86, s * 95 + 8, 112))
        m.hull((72, s * 95 - 8, 62), (88, s * 95 + 8, 214))
    m.build(1.0)


# ---- sawah, kandang, dan tanaman ----

def teras(index):
    """Satu lereng sawah. Koordinat dunia, titik asalnya di asal dunia. Memberi balik titik rumpun padi: (x, y, z, warna).

    Tiap teras dipecah menjadi petak pendek dengan tingginya sendiri. Lerengnya miring ke dua arah, jadi satu teras panjang akan menjadi tembok.
    """
    x0, x1, y0, up, count, wide = denah.SAWAH[index]
    m = Model(f"SM_Sawah{'ABC'[index]}")
    own = np.random.default_rng(60 + index)
    tepi = lambda k, x: y0 + up * (k * wide + 62 * math.sin(x / 560 + k * 0.5 + index * 2) + 34 * math.sin(x / 233 + k * 1.3))
    rice = []
    for k in range(count):
        x, end = x0 + own.uniform(0, 260) + 40 * k, x1 - own.uniform(0, 260) - 40 * k
        while x < end - 200:
            stop = min(end, x + own.uniform(300, 520))
            xs = np.linspace(x, stop, 7)
            front, back = np.array([tepi(k, q) for q in xs]), np.array([tepi(k + 1, q) for q in xs]) + up * 30
            level = max(max(tanah_di(q, f + (b - f) * t) for t in (0, 0.35, 0.7, 1)) for q, f, b in zip(xs, front, back)) + 8
            kind = ("air", "hijau", "emas", "hijau", "emas")[int(own.integers(5))]
            floor = "Sawah_Air" if kind != "emas" else "Tanah_Gelap"
            wall, water, bund = m.begin(size=0), m.begin(size=0), m.begin(size=0)
            lip = 20
            for i in range(len(xs) - 1):
                a, b, fa, fb, ba, bb = xs[i], xs[i + 1], front[i], front[i + 1], back[i], back[i + 1]
                deep = min(tanah_di(a, fa), tanah_di(b, fb)) - 60
                top, u = level + 11, up * lip
                muka(m, ((a, fa - up * 14, deep), (a, fa, top), (b, fb, top), (b, fb - up * 14, deep)), (0, -up, 0), "Rumput_Galengan", wall)
                muka(m, ((a, fa, top), (a, fa + u, top), (b, fb + u, top), (b, fb, top)), (0, 0, 1), "Rumput_Galengan", bund)
                muka(m, ((a, fa + u, top), (a, fa + u * 1.3, level - 4), (b, fb + u * 1.3, level - 4), (b, fb + u, top)), (0, up, 0.2), "Tanah", bund)
                muka(m, ((a, fa + u * 1.3, level), (a, ba, level), (b, bb, level), (b, fb + u * 1.3, level)), (0, 0, 1), floor, water)
            # Galengan di kedua ujung petak, dan dindingnya sampai ke tanah.
            for i, s in ((0, -1), (len(xs) - 1, 1)):
                a, inner = xs[i], xs[i] - s * lip
                f, b, top = front[i], back[i], level + 11
                deep = min(tanah_di(a, f), tanah_di(a, b)) - 60
                muka(m, ((a, f, top), (a, b, top), (a + s * 12, b, deep), (a + s * 12, f, deep)), (s, 0, 0.1), "Rumput_Galengan", wall)
                muka(m, ((a, f, top), (a, b, top), (inner, b, top), (inner, f, top)), (0, 0, 1), "Rumput_Galengan", bund)
                muka(m, ((inner, f, top), (inner, b, top), (inner - s * 6, b, level - 4), (inner - s * 6, f, level - 4)), (-s, 0, 0.2), "Tanah", bund)
            if kind != "air":
                for q in np.arange(x + 92, stop - 80, 122):
                    f, b = np.interp(q, xs, front), np.interp(q, xs, back)
                    for t in ((0.36, 0.74) if abs(b - f) > 190 else (0.56,)):
                        rice.append((round(float(q + own.uniform(-14, 14)), 1), round(float(f + (b - f) * t + own.uniform(-8, 8)), 1), round(float(level), 1), kind))
            x = stop + own.uniform(4, 30)
    m.build(0.0)
    return rice


def sawah():
    rice = [item for index in range(len(denah.SAWAH)) for item in teras(index)]
    with open(os.path.join(HERE, "padi.json"), "w") as file:
        json.dump(rice, file)
    print("PADI", len(rice))


def padi():
    """Petak padi 120 x 105 cm: daun ramping yang merunduk, ujungnya bulir."""
    for name, mat, bow in (("SM_Padi", "Padi", 0.35), ("SM_PadiEmas", "Padi_Emas", 0.8)):
        pts, faces, uv0, uv1 = [], [], [], []
        for i in range(56):
            root = np.array((rng.uniform(-66, 66), rng.uniform(-56, 56), -4.0))
            a = rng.uniform(0, TAU)
            out, side = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
            h, w, tone, base = rng.uniform(52, 78), rng.uniform(2.6, 4.2), rng.random(), len(pts)
            for t, k in ((0, 0.7), (0.5, 1.0), (0.82, 0.8)):
                p = root + out * bow * h * t * t + (0, 0, h * t * (1 - 0.3 * bow * t))
                pts += [p - side * w * k, p + side * w * k]
            pts.append(root + out * bow * h * 1.15 + (0, 0, h * (0.95 - 0.5 * bow)))
            for f in ((0, 1, 3, 2), (2, 3, 5, 4), (4, 5, 6)):
                faces.append(tuple(base + q for q in f))
                uv0 += [((q % 2) * 0.05, (q // 2) * 0.3) for q in f]
                uv1 += [(0, float(np.clip((q // 2) / 3 * 0.85 + 0.25 * tone - 0.05, 0, 1))) for q in f]
        export(make_object(name, pts, faces, [mat] * len(faces), uv0, uv1))


def pelepah(pts, faces, uv0, uv1, root, turn, long, lift, drop, leaves, leaf):
    """Satu pelepah kelapa: tulang melengkung dengan daun kecil di kedua sisinya."""
    d, s = np.array((math.cos(turn), math.sin(turn), 0)), np.array((-math.sin(turn), math.cos(turn), 0))
    at = lambda t: root + d * long * t * (1 - 0.16 * t) + np.array((0, 0, lift * math.sin(t * 2.0) - drop * t ** 2.2))

    def add(corners, tone):
        base = len(pts)
        pts.extend(corners)
        faces.append(tuple(base + i for i in range(len(corners))))
        uv0.extend([(0.125, 0.25)] * len(corners))
        uv1.extend([(0, tone)] * len(corners))
    for i in range(6):
        p, q = at(i / 6), at((i + 1) / 6)
        w = 5.0 * (1 - i / 7)
        add([p - s * w, q - s * w * 0.85, q + s * w * 0.85, p + s * w], 0.75)
    for i in range(leaves):
        t = 0.12 + 0.86 * i / leaves
        p, ahead = at(t), at(min(1, t + 0.05)) - at(t)
        ahead /= np.linalg.norm(ahead)
        size = leaf * math.sin(math.pi * min(1, 0.22 + 0.72 * t)) * rng.uniform(0.88, 1.1)
        for side in (-1, 1):
            out = s * side * 0.86 + ahead * 0.5 + np.array((0, 0, -0.34 - 0.3 * t))
            tone = float(np.clip(0.42 + 0.3 * rng.random() + 0.2 * t, 0, 1))
            tip = p + out * size
            midway = p + out * size * 0.45 + np.array((0, 0, size * 0.07))
            add([p - ahead * 3.4, midway - ahead * 5.2, tip, midway + ahead * 5.2, p + ahead * 3.4], tone)


def kelapa():
    for name, high, lean in (("SM_Kelapa_A", 820, 110), ("SM_Kelapa_B", 640, -150)):
        m = Model("batang")
        path = [np.array((lean * (t ** 1.7), lean * 0.25 * math.sin(t * 3), high * t - 40)) for t in np.linspace(0, 1, 12)]
        m.tube(path, [30, 23, 19, 17, 16, 15.5, 15, 14.5, 14, 13.5, 13.5, 15], "Kulit_Kayu", 14)
        for k in range(1, 22):
            t = k / 22
            p = np.array((lean * (t ** 1.7), lean * 0.25 * math.sin(t * 3), high * t - 40))
            m.lathe([(17.6 - 3 * t, -2.5), (18.8 - 3 * t, 0), (17.2 - 3 * t, 2.5)], "Kulit_Kayu", 12, tuple(p))
        top = path[-1]
        for k in range(6):
            a = TAU * k / 6 + 0.4
            m.ball(tuple(top + (20 * math.cos(a), 20 * math.sin(a), -12 - 6 * (k % 2))), (12.5, 12.5, 14.5), "Daun_Terang" if k % 3 else "Bata", 14, 9)
        solid = m.build(0, save=False)
        pts, faces, uv0, uv1 = [], [], [], []
        for k in range(13):
            ring = k % 3
            pelepah(pts, faces, uv0, uv1, top + np.array((0, 0, 4)), TAU * k / 13 * 5 + rng.uniform(-0.12, 0.12), rng.uniform(270, 320), (70, 26, 120)[ring], (170, 235, 90)[ring], 17, 92)
        leaf = make_object(name + "_daun", pts, faces, ["Daun_Pohon"] * len(faces), uv0, uv1)
        bentuk.select([solid, leaf], solid)
        bentuk.bpy.ops.object.join()
        solid.name = name
        export(solid, [])


def pisang():
    m = Model("batang")
    spots = ((0, 0, 1.0), (62, 34, 0.72), (-46, 52, 0.55))
    for x, y, s in spots:
        m.tube([(x, y, -20), (x + 3, y, 90 * s), (x, y + 2, 205 * s)], [17 * s + 2, 13 * s + 1, 8 * s], "Daun_Terang", 12)
    # Setandan pisang dan jantungnya.
    m.tube([(0, 0, 200), (26, 0, 214), (42, 0, 184), (44, 0, 140)], [4, 3.4, 3, 2.4], "Daun_Terang", 8)
    for k in range(3):
        for i in range(9):
            a = i * TAU / 9 + k * 0.3
            d = np.array((math.cos(a), math.sin(a), 0))
            c = np.array((43, 0, 178 - k * 14))
            m.tube([c + d * 3, c + d * 11 + (0, 0, 2), c + d * 14 + (0, 0, 11)], [2.4, 3.2, 1.4], "Kain_Emas", 7)
    m.lathe([(0, 116), (6, 124), (7, 132), (2.5, 142)], "Kain_Merah", 14, (44, 0, 0))
    solid = m.build(0, save=False)
    pts, faces, uv0, uv1 = [], [], [], []
    for x, y, s in spots:
        for k in range(8):
            a, long, tone = TAU * k / 8 * 3 + rng.uniform(-0.2, 0.2), 175 * s * rng.uniform(0.85, 1.1), rng.uniform(0.35, 0.85)
            d, side = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
            root, lift = np.array((x, y, 200 * s)), rng.uniform(0.35, 0.95)
            rows = []
            for t in np.linspace(0, 1, 9):
                p = root + d * long * t * (1 - 0.2 * t) + np.array((0, 0, long * (lift * t - 0.95 * t * t)))
                w = 31 * s * math.sin(math.pi * min(1, 0.10 + 0.86 * t)) ** 0.7 * (0.15 if t < 0.12 else 1)
                rows.append((p - side * w + (0, 0, -w * 0.3), p, p + side * w + (0, 0, -w * 0.3)))
            for u, v in zip(rows, rows[1:]):
                for j in (0, 1):
                    base = len(pts)
                    pts += [u[j], u[j + 1], v[j + 1], v[j]]
                    faces.append((base, base + 1, base + 2, base + 3))
                    uv0 += [(0.125, 0.25)] * 4
                    uv1 += [(0, tone)] * 4
    leaf = make_object("SM_Pisang_daun", pts, faces, ["Daun_Semak"] * len(faces), uv0, uv1)
    bentuk.select([solid, leaf], solid)
    bentuk.bpy.ops.object.join()
    solid.name = "SM_Pisang"
    export(solid, [])


def jerami():
    """Tumpukan jerami dengan tiang di tengahnya."""
    m = Model("SM_Jerami")
    m.lathe([(0, -10), (84, -10), (98, 34), (92, 86), (66, 138), (30, 172), (12, 184)], "Jerami", 28)
    m.tube([(0, 0, 150), (3, 0, 236)], 5, "Kulit_Kayu", 9)
    for i in range(120):
        a, t = rng.uniform(0, TAU), rng.uniform(0, 1)
        r, z = np.interp(t, [0, 0.3, 0.6, 1], [97, 95, 66, 20]), np.interp(t, [0, 0.3, 0.6, 1], [26, 82, 138, 178])
        p = np.array((r * math.cos(a), r * math.sin(a), z))
        out = np.array((math.cos(a), math.sin(a), -0.5 + rng.uniform(-0.5, 0.4)))
        m.tube([p, p + out * rng.uniform(9, 22)], [1.4, 0.5], "Jerami", 4)
    m.build(0)


def tiang_listrik():
    m = Model("SM_TiangListrik")
    m.tube([(0, 0, -60), (0, 0, 300), (3, 0, 620)], [13, 11, 8.5], "Kulit_Kayu", 12)
    m.box((-6, -72, 566), (6, 72, 577), "Kayu")
    m.box((-6, -44, 526), (6, 44, 535), "Kayu")
    for y, z in ((-62, 577), (62, 577), (-36, 535), (36, 535)):
        m.lathe([(0, 0), (4.6, 0), (3.4, 5), (5.2, 8), (3, 14), (0, 15)], "Keramik", 12, (0, y, z))
    m.tube([(8, 0, 420), (46, 0, 440), (78, 0, 432)], 2.4, "Besi", 7)
    m.lathe([(0, 0), (15, -8), (17, -8), (4, 4)], "Cat_Hijau", 16, (80, 0, 430))
    m.ball((80, 0, 421), (7, 7, 8), "Jendela_Senja", 14, 9)
    m.build(0.4)
    # Kabel sepanjang satu meter di X dengan lendutan satuan di Z. Level merentangkannya dari tiang ke tiang.
    m = Model("SM_Kabel")
    for y, z in ((-62, 0), (62, 0), (-36, -42)):
        m.tube([(x, y, z - 100 * (1 - (2 * x / 100 - 1) ** 2)) for x in np.linspace(0, 100, 17)], 0.9, "Hitam", 5)
    m.build(0)


def kerbau():
    """Kerbau gemuk yang merumput. Kepalanya terpisah dan berputar di leher."""
    m = Model("SM_Kerbau")
    m.ball((0, 0, 104), (92, 52, 50), "Kerbau", 26, 16)
    m.ball((62, 0, 110), (46, 44, 44), "Kerbau", 22, 14)
    m.ball((-66, 0, 106), (42, 45, 44), "Kerbau", 22, 14)
    for x in (62, -62):
        for y in (-27, 27):
            m.tube([(x, y, 92), (x + 3, y, 46), (x, y, 4)], [21, 14, 12], "Kerbau", 14)
            m.lathe([(0, 0), (14.5, 0), (13.5, 10), (0, 11)], "Hitam", 14, (x, y, 0))
    m.tube([(-104, 0, 128), (-118, 0, 104), (-116, 0, 62)], [5.5, 3.6, 2.6], "Kerbau", 9)
    m.ball((-116, 0, 54), (6, 6, 11), "Hitam", 12, 8)
    m.build(0)
    m = Model("SM_KerbauKepala")
    m.tube([(-16, 0, 4), (12, 0, 0), (34, 0, -10)], [34, 29, 24], "Kerbau", 18)
    m.ball((46, 0, -18), (34, 26, 26), "Kerbau", 22, 14)
    m.ball((74, 0, -27), (17, 20, 16), "Kulit", 18, 12)
    for s in (-1, 1):
        m.ball((86, s * 8, -23), (3, 3.6, 2.8), "Hitam", 10, 6)
        m.ball((56, s * 21, -5), (6.4, 5, 7.6), "Putih", 14, 9)
        m.ball((60.5, s * 23, -5), (3.6, 3.4, 4.8), "Hitam", 12, 8)
        m.tube([(30, s * 19, 4), (18, s * 52, 14), (-14, s * 74, 26), (-42, s * 66, 34)], [9.5, 7.6, 5, 1.4], "Batu_Gelap", 12)
        m.ball((22, s * 40, -10), (9, 21, 7), "Kerbau", 14, 9)
    m.tube([(20, a, -30 - 12 * math.cos(a / 24)) for a in np.linspace(-26, 26, 9)], 2.0, "Rafia", 6)
    m.lathe([(0, -62), (8, -62), (9, -50), (4, -44), (0, -44)], "Kayu_Muda", 14, (20, 0, 0))
    m.build(0)


def kitiran():
    """Baling-baling bambu di sawah. Balingnya berputar di sumbu X, titik asalnya di porosnya."""
    m = Model("SM_KitiranTiang")
    m.tube([(0, 0, -40), (3, 0, 170), (0, 0, 356)], [5.6, 4.6, 3.4], "Bambu", 9)
    m.tube([(-64, 0, 352), (26, 0, 352)], 2.6, "Bambu", 8)
    m.sheet([[(-64, 0, 352 + z) for z in (-20, 20)], [(-104, 0, 352 + z) for z in (-30, 30)]], "Kain_Merah")
    m.build(0)
    m = Model("SM_KitiranBaling")
    m.ball((0, 0, 0), (6, 7, 7), "Kayu", 14, 9)
    for k in range(4):
        a = TAU * k / 4
        d, s = np.array((0, math.cos(a), math.sin(a))), np.array((0, -math.sin(a), math.cos(a)))
        m.sheet([[tuple(d * r + s * w * q + np.array((6.5 * q, 0, 0))) for q in (-1, 1)] for r, w in ((6, 3), (28, 9), (74, 11), (80, 6))], ("Kain_Emas", "Kain_Merah", "Kain_Emas", "Kain_Biru")[k])
    m.build(0)


def layangan():
    """Dua layang-layang. Titik asalnya di simpul talinya, mukanya menghadap X-."""
    m = Model("SM_LayanganA")
    top, low, side = np.array((0, 0, 92)), np.array((0, 0, -78)), 74
    left, right, mid = np.array((8, -side, 24)), np.array((8, side, 24)), np.array((-4, 0, 24))
    for tri, mat in (((top, left, mid), "Kain_Merah"), ((top, mid, right), "Kain_Emas"), ((mid, left, low), "Kain_Emas"), ((mid, low, right), "Kain_Merah")):
        for order in (tri, tri[::-1]):
            m.poly([tuple(p) for p in order], mat, m.begin(size=0))
    m.tube([top, mid, low], 1.6, "Bambu", 6)
    m.tube([left, mid, right], 1.4, "Bambu", 6)
    tail = [np.array((6 * math.sin(t * 7), 15 * math.sin(t * 9), -78 - 250 * t)) for t in np.linspace(0, 1, 22)]
    m.tube(tail, 1.2, "Rafia", 5)
    for i, p in enumerate(tail[2::3]):
        m.sheet([[tuple(p + (0, -17, 5)), tuple(p + (0, 0, 0)), tuple(p + (0, 17, 5))], [tuple(p + (0, -17, -8)), tuple(p + (0, 0, -2)), tuple(p + (0, 17, -8))]], ("Kain_Biru", "Kain_Merah", "Kain_Putih")[i % 3])
    m.build(0)
    m = Model("SM_LayanganB")
    wing = [(0, 40), (52, 74), (128, 62), (150, 24), (96, 10), (40, -12), (0, -34)]
    for s in (-1, 1):
        for a, b in zip(wing, wing[1:]):
            tri = [(0, 0, 0), (0.06 * a[0], s * a[0], a[1]), (0.06 * b[0], s * b[0], b[1])]
            for order in (tri, tri[::-1]):
                m.poly(order, "Kain_Biru" if a[0] > 60 else "Kain_Putih", m.begin(size=0))
        m.tube([(0, 0, 38), (3, s * 52, 74), (8, s * 128, 62), (9, s * 150, 24)], 1.5, "Bambu", 6)
        tri = [(0, 0, -30), (2, s * 58, -96), (0, 0, -84)]
        for order in (tri, tri[::-1]):
            m.poly(order, "Kain_Biru", m.begin(size=0))
    m.tube([(0, 0, 40), (0, 0, -84)], 1.7, "Bambu", 6)
    m.build(0)


def warga():
    """Orang kampung kecil bulat yang terlihat dari jauh. Titik asal di telapak kakinya."""
    for name, cloth, skirt, hat in (("SM_WargaA", "Kain_Merah", "Batik", True), ("SM_WargaB", "Kain_Biru", "Celana", False), ("SM_WargaC", "Kain_Hijau", "Batik", True)):
        m = Model(name)
        for s in (-1, 1):
            m.blob((4, s * 11, 5), (13, 8, 5.5), "Kayu", 2.6, 12, 7)
        m.lathe([(0, 8), (25, 8), (30, 28), (30, 54)], skirt, 18)
        m.lathe([(31, 52), (31, 70), (24, 96), (12, 108), (0, 110)], cloth, 18)
        m.ball((0, 0, 132), (30, 29, 28), "Kulit", 20, 13)
        for s in (-1, 1):
            m.tube([(2, s * 24, 94), (10, s * 40, 86), (22, s * 40, 104)], [8, 7, 6], cloth, 10)
            m.ball((24, s * 40, 108), (7.4, 7, 7.4), "Kulit", 12, 8)
            m.ball((27, s * 10, 134), (2.8, 3, 4.4), "Hitam", 10, 7)
        m.ball((29.5, 0, 126), (4.6, 5, 4), "Hidung", 12, 8)
        if hat:
            m.lathe([(0, 170), (52, 139), (52, 142), (0, 178)], "Rotan", 24)
        else:
            m.ball((-6, 0, 140), (31, 31, 26), "Rambut", 18, 12)
        m.build(0)


def gunung():
    """Gunung di kejauhan: satu gunung api landai, dan satu deret bukit. Titik asal di kaki depannya, dalam cm penuh."""
    m = Model("SM_Gunung")
    n, k = 44, 14
    pts = {}
    for i in range(n):
        a = TAU * i / n
        rough = 1 + 0.10 * math.sin(a * 5 + 1) + 0.07 * math.sin(a * 11 + 2)
        for j in range(k + 1):
            t = j / k
            r = 30000 * (1 - t) ** 1.55 * rough + 1500
            z = 23500 * t - (900 * math.sin(a * 3) + 500 * math.sin(a * 7)) * (t > 0.98)
            ridge = 900 * math.sin(a * 9 + t * 2) * t * (1 - t) * 2.2
            pts[i, j] = ((r + ridge) * math.cos(a), (r + ridge) * math.sin(a), z)
    part = m.begin(size=0)
    for i in range(n):
        for j in range(k):
            a = TAU * (i + 0.5) / n
            muka(m, (pts[i, j], pts[(i + 1) % n, j], pts[(i + 1) % n, j + 1], pts[i, j + 1]), (math.cos(a), math.sin(a), 0.6), "Gunung" if j < 10 else "Gunung_Atas", part)
    m.build(0)
    m = Model("SM_Pegunungan")
    part = m.begin(size=0)
    xs = np.linspace(-60000, 60000, 90)
    top = 5200 + 2600 * np.sin(xs / 9000 + 1) + 1500 * np.sin(xs / 3700) + 700 * np.sin(xs / 1500 + 2)
    top *= np.clip(1 - np.abs(xs / 60000) ** 4, 0, 1)
    rows = [(t, 9000 * (t - 0.5) * 2, math.sin(math.pi * (0.04 + 0.92 * t)) ** 0.8) for t in np.linspace(0, 1, 11)]
    for (_, y0, h0), (_, y1, h1) in zip(rows, rows[1:]):
        for i in range(len(xs) - 1):
            wob = lambda q, y: 500 * math.sin(xs[q] / 2100 + y / 2600)
            muka(m, ((xs[i], y0 + wob(i, y0), top[i] * h0), (xs[i + 1], y0 + wob(i + 1, y0), top[i + 1] * h0), (xs[i + 1], y1 + wob(i + 1, y1), top[i + 1] * h1), (xs[i], y1 + wob(i, y1), top[i] * h1)), (0, 0.2 * (y0 + y1) / 9000, 1), "Gunung", part)
    m.build(0)


MADE = (simpan_tinggi, rumah_a, rumah_b, rumah_c, warung, gapura, balai, pos_ronda, sawah, padi, kelapa, pisang, jerami, tiang_listrik, kerbau, kitiran, layangan, warga, gunung)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for f in MADE:
        if which == "semua" or f.__name__ in which.split(","):
            f()
    x = 0
    for obj in list(bentuk.bpy.context.scene.collection.objects):
        if obj.name in ("SM_Gunung", "SM_Pegunungan", "SM_SawahA", "SM_SawahB", "SM_SawahC") and which != obj.name:
            bentuk.bpy.data.objects.remove(obj)
            continue
        wide = max(obj.dimensions.x, 0.5)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        obj.location = (x + wide / 2 - off, 0, 0)
        x += wide + 1.2
    if x:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_kampung.png"), [], (x * 50 + 300, x * 62, x * 26 + 200), (x * 50, 0, 150), 42, (2000, 800))
    print("SELESAI")
