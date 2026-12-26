"""Membuat isi rumah Nenek: perabot diam, benda gantung, kursi goyang, dan benda kecil yang bebas meluncur.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_isi.py -- diam|lepas
Jalankan Tools/buat_gambar.py lebih dulu untuk karpet, foto, dan gambar anak.
Jalur yang harus tetap kosong: bufet |y| < 60, jatuhnya kaleng di (338, -190), dan lantai y > -205 di belakang.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model
from buat_model import H, WIN, X0, X1, Y0, leaf

rng = np.random.default_rng(31)
COVERS = ("Cat_Merah", "Cat_Biru", "Cat_Hijau", "Bufet", "Kain_Merah", "Kayu_Muda", "Cat_Putih", "Kain_Biru")


def cell(col, row, wide=1.0):
    """Petak di T_Isi_D: (u0, v0, u1, v1)."""
    return (col / 4, 1 - (row + 1) / 4, (col + wide) / 4, 1 - row / 4)


def frame(m, x, z, w, h, rect, mat="Kayu", depth=3.0):
    """Bingkai foto di dinding belakang."""
    for a0, a1, z0, z1 in ((x - w - 2.5, x + w + 2.5, z + h, z + h + 2.5), (x - w - 2.5, x + w + 2.5, z - h - 2.5, z - h), (x - w - 2.5, x - w, z - h, z + h), (x + w, x + w + 2.5, z - h, z + h)):
        m.box((a0, Y0, z0), (a1, Y0 + depth, z1), mat)
    m.picture((x, Y0 + depth * 0.5, z), (w, 0, 0), (0, 0, h), (0, 1, 0), "Isi", rect)


def book(m, x, y, z, thick, deep, tall, lean=0.0):
    """Buku berdiri. x = sisi kiri punggungnya, y = sisi depan."""
    m.tint = rng.random()
    mat = COVERS[rng.integers(len(COVERS))]
    turn = (1, lean) if lean else None
    m.box((x, y - deep, z), (x + thick, y, z + tall), mat, turn=turn, pivot=(x, 0, z))
    if thick > 3:
        for k in (0.18, 0.78):
            m.box((x - 0.05, y - 0.2, z + tall * k), (x + thick + 0.05, y + 0.15, z + tall * k + 0.9), "Logam", turn=turn, pivot=(x, 0, z))
    m.tint = 0


def mug(m, x, y, z, mat="Keramik", size=1.0):
    r = 4.2 * size
    m.lathe([(0, 0.4), (r * 0.85, 0), (r, 1.5 * size), (r, 8.6 * size), (r * 1.05, 9 * size), (r * 0.9, 9 * size), (r * 0.88, 1.6 * size), (0, 1.4 * size)], mat, 24, (x, y, z))
    m.tube([(x + (r + 2.8 * size * math.sin(a)), y, z + 4.6 * size + 2.9 * size * math.cos(a)) for a in np.linspace(0.1, math.pi - 0.1, 9)], 0.6 * size, mat, 8)


def lemari_buku(m):
    x0, x1, y0, y1, top = -598, -522, Y0, -216, 212
    for lo, hi in (((x0, y0, 0), (x0 + 3, y1, top)), ((x1 - 3, y0, 0), (x1, y1, top)), ((x0 - 1, y0, top), (x1 + 3, y1 + 3, top + 4)), ((x0, y0, 0), (x1, y1 - 1, 8))):
        m.box(lo, hi, "Kayu")
    m.box((x0 + 3, y0, 8), (x1 - 3, y0 + 1.5, top), "Kayu_Muda", skip=("y-",))
    shelves = (8, 50, 90, 130, 170)
    for z in shelves:
        m.box((x0 + 3, y0 + 1, z), (x1 - 3, y1 - 1, z + 2.4), "Kayu")
    for k, z in enumerate(shelves):
        x, limit = x0 + 4, x1 - 5 - (0, 20, 0, 24, 14)[k]
        while x < limit - 6:
            thick = rng.uniform(2.6, 6.0)
            book(m, x, y1 - rng.uniform(3, 6), z + 2.4, thick, rng.uniform(17, 21), rng.uniform(21, 33))
            x += thick + 0.15
            if rng.random() < 0.10:
                x += rng.uniform(4, 8)
    # Benda kenangan di sela buku.
    m.lathe([(0, 0), (5, 0), (6.5, 6), (3, 12), (3.6, 16), (3, 16.6), (2.4, 12), (0, 12)], "Cat_Biru", 24, (x1 - 13, -232, 52.4))
    m.ball((x1 - 15, -231, 143), (9, 9, 9), "Cat_Biru", 28, 18)
    m.tube([(x1 - 15 + 10.4 * math.sin(a), -231, 143 + 10.4 * math.cos(a)) for a in np.linspace(-0.3, 3.5, 22)], 0.6, "Logam", 8)
    m.lathe([(6, 0), (5, 1.2), (1, 2.4), (1, 5)], "Kayu", 20, (x1 - 15, -231, 132.4))
    for i in range(3):
        m.box((x1 - 17, y1 - 25, 172.4 + i * 4), (x1 - 4, y1 - 6, 176 + i * 4), COVERS[(i * 3 + 1) % 8])
    # Koper dan kotak di atas lemari.
    m.box((x0 + 6, y0 + 3, top + 4), (x0 + 50, y1 - 4, top + 22), "Kulit_Kayu")
    for x in (x0 + 15, x0 + 38):
        m.box((x, y0 + 2.6, top + 3.8), (x + 3, y1 - 3.6, top + 22.4), "Kayu")
    m.tube([(x0 + 22, y1 - 3.6, top + 12), (x0 + 23, y1 - 1, top + 14), (x0 + 33, y1 - 1, top + 14), (x0 + 34, y1 - 3.6, top + 12)], 0.8, "Kayu", 8)
    m.hull((x0, y0, 0), (x1, y1, top + 4))


def mesin_jahit(m):
    x, y, top = -430, -227, 72
    # Kaki besi melengkung, injakan, dan roda.
    for s in (-1, 1):
        for d in (-1, 1):
            m.tube([(x + s * 38, y + d * 16, 0), (x + s * 34, y + d * 10, 14), (x + s * 34, y - d * 8, 44), (x + s * 38, y - d * 13, top - 4)], [1.6, 1.3, 1.3, 1.8], "Besi", 10)
        m.tube([(x + s * 34, y + 11 * math.cos(a), 30 + 11 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 21)], 0.9, "Besi", 8)
        m.tube([(x + s * 38, y - 17, 1.5), (x + s * 38, y + 17, 1.5)], 1.8, "Besi", 8)
    m.tube([(x - 34, y, 14), (x + 34, y, 14)], 1.2, "Besi", 8)
    for i in range(7):
        m.box((x - 16, y - 13 + i * 4, 12), (x + 16, y - 10.6 + i * 4, 13.4), "Besi")
    m.tube([(x + 29, y + 17 * math.cos(a), 34 + 17 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 33)], 1.4, "Besi", 10)
    for i in range(6):
        a = i * math.pi / 3
        m.tube([(x + 29, y, 34), (x + 29, y + 17 * math.cos(a), 34 + 17 * math.sin(a))], 0.8, "Besi", 6)
    m.box((x - 48, y - 21, top - 4), (x + 48, y + 21, top), "Kayu")
    for s in (-1, 1):
        m.box((x + s * 34 - 11, y - 19, top - 17), (x + s * 34 + 11, y + 20, top - 4), "Kayu")
        m.ball((x + s * 34, y + 21, top - 10), (1.6, 1.6, 1.6), "Logam", 12, 8)
    # Kepala mesin: hitam dengan garis emas.
    m.box((x - 21, y - 9, top), (x + 23, y + 9, top + 4.5), "Kayu_Muda")
    m.blob((x, y, top + 6), (20, 7.4, 2.4), "Hitam", 6, 24, 8)
    m.blob((x + 13.5, y, top + 15), (5.2, 5.4, 11), "Hitam", 4, 24, 10)
    m.blob((x - 1, y, top + 24), (18, 4.8, 4.6), "Hitam", 5, 24, 10)
    m.blob((x - 16, y, top + 19), (3.8, 4.4, 8), "Hitam", 5, 20, 10)
    m.tube([(x - 16, y, top + 12), (x - 16, y, top + 7)], 0.6, "Logam", 8)
    m.box((x - 13, y + 4.7, top + 22.6), (x + 9, y + 5.0, top + 23.4), "Logam")
    m.box((x - 13, y + 4.7, top + 25.2), (x + 9, y + 5.0, top + 25.8), "Logam")
    m.lathe([(0, 0), (6.2, 0), (6.6, 1.2), (6.2, 2.4), (2, 2.6), (2, 4), (0, 4)], "Logam", 28, (x + 18.6, y, top + 23), 0)
    m.lathe([(1.6, 0), (1.6, 0.6), (1.2, 0.6), (1.2, 5), (1.6, 5), (1.6, 5.6), (0, 5.6)], "Kain_Merah", 14, (x + 4, y, top + 28))
    # Kain setengah jadi menjuntai dari meja.
    rows = []
    for i in range(15):
        t = i / 14
        rows.append([(x - 40 + 34 * j / 16 + 1.5 * math.sin(t * 5 + j), y - 4 + min(t * 46, 25.4) + (1.2 * math.sin(j * 1.1) if t * 46 > 25 else 0), top + 0.9 - max(0, t * 46 - 25) * 1.0) for j in range(17)])
    m.sheet(rows, "Kain_Biru")
    for i, mat in enumerate(("Cat_Merah", "Cat_Hijau", "Bunga_Kuning", "Cat_Putih")):
        m.lathe([(2.2, 0), (2.2, 0.8), (1.6, 0.8), (1.6, 5), (2.2, 5), (2.2, 5.8), (0, 5.8)], mat if i != 2 else "Lakban", 16, (x + 30 + (i % 2) * 6, y - 8 + (i // 2) * 7, top))
    m.hull((x - 48, y - 23, 0), (x + 48, y + 21, top))


def televisi(m):
    x, y0, y1 = -290, Y0 + 2, -208
    m.box((x - 47, y0, 8), (x + 47, y1, 50), "Kayu")
    m.box((x - 49, y0, 50), (x + 49, y1 + 2, 53), "Kayu")
    for s in (-1, 1):
        for y in (y0 + 5, y1 - 5):
            m.lathe([(2, 0), (3, 8)], "Kayu", 12, (x + s * 42, y, 0))
        m.box((x + s * 23 - 20, y1, 12), (x + s * 23 + 20, y1 + 1.6, 46), "Kayu_Muda")
        m.ball((x + s * 6, y1 + 3, 30), (1.6, 1.6, 1.6), "Logam", 12, 8)
        for i in range(9):
            m.box((x + s * 23 - 16 + i * 3.8, y1 + 1.6, 16), (x + s * 23 - 14 + i * 3.8, y1 + 2.6, 42), "Kayu")
    # Badan TV tabung.
    m.blob((x, -231, 74), (32, 18, 21), "Kayu", 8, 40, 14)
    m.box((x - 29, -214, 56), (x + 29, -211, 92), "Kayu_Muda")
    m.blob((x - 8, -211.5, 74), (19.5, 3.6, 15), "Layar", 5, 36, 14)
    m.box((x + 14.5, -211, 58), (x + 27, -210, 90), "Hitam")
    for z in (84, 76):
        m.lathe([(3, 0), (2.6, 2.6), (0, 2.8)], "Logam", 18, (x + 20.7, -210, z), 1)
    for i in range(6):
        m.box((x + 16.5, -210.2, 60 + i * 1.9), (x + 25, -209.6, 60.9 + i * 1.9), "Logam")
    rows = [[(x - 24 + 48 * i / 24, y + 0.0, 95.6 if y < -213.5 else 95.6 - (y + 213.5) * 1.1 - 1.6 * abs(math.sin(i * math.pi / 4))) for i in range(25)] for y in (-246, -238, -230, -222, -214, -212, -209, -206)]
    m.sheet(rows, "Kain_Putih")
    m.lathe([(5, 0), (4.4, 2.6), (0, 3)], "Hitam", 20, (x + 3, -230, 95.8))
    for s in (-1, 1):
        m.tube([(x + 3, -230, 98), (x + 3 + s * 25, -232, 124)], 0.45, "Logam", 6)
        m.ball((x + 3 + s * 25, -232, 124), (0.9, 0.9, 0.9), "Logam", 8, 6)
    mug(m, x - 16, -226, 95.8, "Cat_Hijau", 0.9)
    m.hull((x - 48, Y0, 0), (x + 48, y1, 95))


def peti(m):
    x, y0, y1 = -158, Y0 + 3, -207
    m.box((x - 42, y0, 3), (x + 42, y1, 30), "Kulit_Kayu")
    outline = [(y0, 30), (y1, 30)] + [((y0 + y1) / 2 + (y1 - y0) / 2 * math.cos(a), 30 + 13 * math.sin(a)) for a in np.linspace(0, math.pi, 13)[1:-1]]
    m.prism(outline, 0, x - 42, x + 42, "Kulit_Kayu")
    for s in (-32, 0, 32):
        m.box((x + s - 2.5, y0 - 0.5, 2.4), (x + s + 2.5, y1 + 0.8, 30), "Kayu")
        m.tube([(x + s, (y0 + y1) / 2 + ((y1 - y0) / 2 + 0.4) * math.cos(a), 30 + 13.4 * math.sin(a)) for a in np.linspace(0, math.pi, 13)], 1.5, "Kayu", 6)
    for sx in (-1, 1):
        for z in (4, 27):
            m.ball((x + sx * 41, y1 - 0.5, z), (3, 2, 3), "Logam", 12, 8)
    m.box((x - 5, y1 + 0.4, 23), (x + 5, y1 + 2, 34), "Logam")
    # Selimut terlipat.
    for i, (mat, w) in enumerate((("Kain_Hijau", 27), ("Kain_Putih", 26), ("Kain_Merah", 24))):
        m.blob((x - 6 + i, -229, 45.5 + i * 6), (w, 14.5, 3.5), mat, 5, 32, 8, 0.03)
    m.hull((x - 42, Y0, 0), (x + 42, y1, 43))


def tungku(m):
    x0, x1, y0, y1, top = 222, 300, Y0 + 4, -206, 76
    m.box((x0 - 6, Y0, 0), (x1 + 6, y1 + 10, 2.4), "Batu")
    for x in (x0 + 5, x1 - 5):
        for y in (y0 + 5, y1 - 5):
            m.lathe([(3, 2), (2, 6), (3.4, 14)], "Besi", 12, (x, y, 0))
    m.blob(((x0 + x1) / 2, (y0 + y1) / 2, 43), ((x1 - x0) / 2, (y1 - y0) / 2, 30), "Besi", 9, 44, 12)
    m.box((x0 - 3, y0, top - 4), (x1 + 3, y1 + 3, top), "Besi")
    for x in (243, 279):
        m.lathe([(13, 0), (13, 0.8), (10, 1), (10, 0.4), (4, 0.4), (4, 1), (0, 1)], "Besi", 32, (x, -227, top))
    # Pintu berkisi dengan bara di belakangnya.
    c = (x0 + x1) / 2 - 8
    m.box((c - 20, y1 - 1, 24), (c + 20, y1 + 2, 58), "Besi")
    m.quad((c, y1 + 2.3, 41), (15, 0, 0), (0, 0, 11), (0, 1, 0), "Bara")
    for i in range(7):
        m.box((c - 15.8 + i * 4.9, y1 + 2, 29), (c - 13.6 + i * 4.9, y1 + 3.8, 53), "Besi")
    m.tube([(c + 23, y1 + 2, 48), (c + 23, y1 + 6, 48), (c + 23, y1 + 6, 34), (c + 23, y1 + 2, 34)], 0.9, "Logam", 8)
    for z in (30, 40, 50):
        m.lathe([(3, 0), (2.4, 3), (0, 3.2)], "Logam", 16, (x1 - 9, y1 + 0.6, z), 1)
    # Cerobong ke langit-langit.
    m.tube([(242, -224, top - 2), (242, -224, H)], 5, "Besi", 20)
    for z in (110, 200, 290):
        m.lathe([(5.8, 0), (5.8, 3), (5, 3)], "Besi", 20, (242, -224, z))
    m.lathe([(5, 0), (12, 3), (12, 4)], "Besi", 24, (242, -224, H - 4))
    # Ceret enamel dan panci.
    m.lathe([(0, 0), (10, 0), (11.5, 4), (10.5, 12), (6, 16.5), (5, 17), (5.4, 17.8), (3, 19.6), (0, 20)], "Cat_Merah", 32, (279, -227, top + 1))
    m.ball((279, -227, top + 22), (1.6, 1.6, 1.8), "Hitam", 12, 8)
    m.tube([(270, -227, top + 6), (264, -227, top + 11), (261, -227, top + 17)], [2.6, 1.8, 1.4], "Cat_Merah", 12)
    m.tube([(279 + 10 * math.cos(a), -227, top + 15 + 13 * math.sin(a)) for a in np.linspace(0.15, math.pi - 0.15, 13)], 0.9, "Hitam", 8)
    m.hull((x0 - 6, Y0, 0), (x1 + 6, y1 + 8, top))


def meja_dapur(m):
    x0, x1, y0, y1, top = 398, 520, Y0 + 2, -209, 82
    m.box((x0, y0, 7), (x1, y1, top - 4), "Cat_Biru")
    m.box((x0 + 3, y0, 0), (x1 - 3, y1 - 5, 7), "Hitam")
    m.box((x0 - 3, y0, top - 4), (x1 + 3, y1 + 3, top), "Kayu_Muda")
    for i in range(3):
        a, b = x0 + 2 + i * 40, x0 + 38 + i * 40
        m.box((a, y1, 60), (b, y1 + 1.8, 75), "Cat_Putih")
        m.box((a, y1, 11), (b, y1 + 1.8, 57), "Cat_Putih")
        m.box((a + 5, y1 + 1.8, 16), (b - 5, y1 + 2.8, 52), "Cat_Biru")
        for z in (67.5, 50):
            m.ball(((a + b) / 2, y1 + 3.4, z), (1.7, 1.7, 1.7), "Logam", 12, 8)
    # Rak piring.
    for x in (404, 436):
        m.box((x, -240, top), (x + 1.6, -216, top + 9), "Kayu")
    for y in (-238, -218):
        m.tube([(404, y, top + 8), (437, y, top + 8)], 0.8, "Kayu", 8)
    for i in range(6):
        m.lathe([(0, 0), (6, 0.2), (10, 1.5), (10, 2), (6, 0.8), (0, 0.7)], ("Keramik", "Ubin", "Keramik")[i % 3], 28, (407 + i * 4.8, -228, top + 11), 0)
    # Toples bumbu, roti, dan talenan.
    for i, (mat, h) in enumerate((("Keramik", 17), ("Ubin", 14), ("Keramik", 11))):
        q = (450 + i * 12.5, -234, top)
        m.lathe([(0, 0), (5.2, 0), (5.6, 1.4), (5.6, h - 3), (4.4, h - 1), (4.4, h)], mat, 24, q)
        m.lathe([(5, h), (5, h + 1.6), (2, h + 2.2), (1.4, h + 4), (0, h + 4.2)], "Kayu", 20, q)
    m.box((486, -246, top), (512, -243.6, top + 32), "Kayu", turn=(0, 7), pivot=(0, -245, top))
    m.box((451, -224.5, top), (491, -207, top + 1.8), "Kayu")
    m.lathe([(0, 0), (6, 0), (9.4, 5), (9, 11), (4.6, 15), (3, 15.6), (1.2, 17), (0, 18)], "Bufet_Pintu", 30, (504, -226, top))
    m.tube([(496, -226, top + 5), (490.5, -226, top + 9), (489, -226, top + 13.5)], [2, 1.4, 1.1], "Bufet_Pintu", 10)
    m.tube([(511 + 5 * math.sin(a), -226, top + 8 + 5 * math.cos(a)) for a in np.linspace(0.2, 2.9, 10)], 0.9, "Bufet_Pintu", 8)
    m.hull((x0 - 3, Y0, 0), (x1 + 3, y1 + 3, top))
    # Cangkir di bawah rak.
    for i, mat in enumerate(("Keramik", "Cat_Merah", "Ubin", "Cat_Biru", "Keramik", "Bufet_Pintu")):
        x = 384 + i * 29
        m.tube([(x, -221, 250), (x, -221, 247), (x + 1.6, -221, 245.6), (x + 2.6, -221, 247)], 0.35, "Logam", 6)
        mug(m, x - 4.6, -221, 236.8, mat, 0.95)


def dinding(m):
    # Piring hias di atas lukisan.
    for x in (-290, 290):
        for i, d in enumerate((-30, 0, 30)):
            q = (x + d, Y0, 272 + (6 if d == 0 else 0))
            m.lathe([(0, 1), (7, 1.4), (12, 3.4), (12, 4), (7, 2.4), (0, 2.2)], ("Ubin", "Keramik", "Ubin")[i], 32, q, 1)
            m.lathe([(8.4, 2.9), (9.6, 3.4)], "Cat_Biru", 32, q, 1)
    # Foto kecil di samping lemari buku dan di kanan rak.
    frame(m, -56, 258, 13, 13, cell(0, 0), "Logam")
    frame(m, 0, 262, 15, 15, cell(1, 0), "Kayu")
    frame(m, 56, 258, 13, 13, cell(2, 0), "Logam")
    # Dinding kiri: gambar anak, papan tinggi badan, dan topi Nenek.
    for (y, z, w, turn), c in zip(((112, 198, 15, 0.06), (146, 190, 15, -0.05), (114, 160, 14, -0.04), (147, 154, 14, 0.07)), ((0, 1), (1, 1), (2, 1), (3, 1))):
        s, k = math.sin(turn) * w, math.cos(turn) * w
        m.picture((X0 + 0.7, y, z), (0, -k, -s), (0, -s, k), (1, 0, 0), "Isi", cell(*c))
        m.box((X0, y - 4, z + w - 2.5), (X0 + 1, y + 4, z + w + 0.5), "Lakban", turn=(0, turn * 300), pivot=(0, y, z + w))
    m.box((X0, 211, 58), (X0 + 7, 237, 204), "Kayu")
    m.picture((X0 + 7.3, 224, 131), (0, -11.5, 0), (0, 0, 70), (1, 0, 0), "Isi", cell(1, 2, 0.25))
    m.box((X0, 168, 206), (X0 + 2.4, 206, 212), "Kayu")
    for y in (176, 198):
        m.tube([(X0 + 2, y, 209), (X0 + 7, y, 208), (X0 + 9, y, 212)], 0.8, "Logam", 8)
    m.lathe([(0, 9), (8, 7), (9.4, 1.4), (17, -0.4), (17, 0.4), (9.6, 2.4), (8.4, 8), (0, 10)], "Rotan", 36, (X0 + 6, 176, 200), 0)
    rows = [[(X0 + 6 + 2.4 * math.sin(j * 1.2 + i * 0.1), 191 + 13 * j / 14 + 1.5 * math.sin(i * 0.4), 209 - 84 * i / 20) for j in range(15)] for i in range(21)]
    m.sheet(rows, "Kain_Hijau")
    # Dinding kanan: kalender dengan hari pindah dilingkari, resep, dan sapu.
    m.box((X1 - 1.6, 200, 138), (X1, 236, 182), "Putih")
    m.picture((X1 - 1.9, 218, 160), (0, 18, 0), (0, 0, 22), (-1, 0, 0), "Isi", cell(0, 2))
    m.picture((X1 - 0.8, -225, 165), (0, 12, 0), (0, 0, 13), (-1, 0, 0), "Isi", cell(2, 2))
    m.tube([(X1 - 24, 238, 22), (X1 - 3, 243, 150)], 1.4, "Kayu_Muda", 10)
    for i in range(46):
        a = rng.uniform(0, 6.28)
        r = rng.uniform(0, 1)
        m.tube([(X1 - 24 + 2 * math.cos(a), 238 + 2 * math.sin(a), 26), (X1 - 27 + 9 * r * math.cos(a), 236 + 8 * r * math.sin(a), 1)], [0.7, 0.4], "Rotan", 5)
    m.lathe([(3, 22), (3.4, 26), (2.4, 30)], "Kain_Merah", 14, (X1 - 24, 238, 0))
    # Lampu hias kecil sepanjang dinding belakang.
    hooks = np.linspace(X0 + 8, X1 - 8, 9)
    for a, b in zip(hooks, hooks[1:]):
        path = [(a + (b - a) * t, Y0 + 9, 306 - 17 * 4 * t * (1 - t)) for t in np.linspace(0, 1, 15)]
        m.tube(path, 0.4, "Hitam", 5)
        for p in path[1:-1:2]:
            m.lathe([(0.9, 0), (0.9, -1.8)][::-1], "Hitam", 8, p)
            m.ball((p[0], p[1], p[2] - 3.6), (1.7, 1.7, 2.3), "Lampu_Kecil", 12, 8)
    for x in hooks:
        m.tube([(x, Y0, 307), (x, Y0 + 9, 307)], 0.6, "Logam", 6)


def lantai(m):
    # Permadani: sedikit bergelombang, berumbai di kedua ujung.
    x0, x1, y0, y1 = -555, -158, 74, 232
    bump = lambda x, y: 0.75 + 0.35 * math.sin(x * 0.045 + 1) * math.sin(y * 0.06)
    part = m.begin(kind="picture", size=0)
    m.parts[part]["frame"] = (np.array(((x0 + x1) / 2, (y0 + y1) / 2, 0.0)), np.array(((x1 - x0) / 2, 0, 0.0)), np.array((0, (y1 - y0) / 2, 0.0)), (0, 0, 1, 1))
    xs, ys = np.linspace(x0, x1, 27), np.linspace(y0, y1, 11)
    for i in range(26):
        for j in range(10):
            m.poly([(xs[a], ys[b], bump(xs[a], ys[b])) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))], "Karpet", part)
    for x, s in ((x0, -1), (x1, 1)):
        for i in range(64):
            y = y0 + (i + 0.5) * (y1 - y0) / 64
            m.tube([(x, y, 0.8), (x + s * 3, y + rng.normal(0, 0.4), 0.7), (x + s * 7, y + rng.normal(0, 1), 0.3)], 0.45, "Kain_Putih", 5)
    # Karpet kepang bundar di dapur.
    for i in range(13):
        r = 4 + i * 5.6
        mat = ("Kain_Merah", "Kain_Putih", "Kain_Biru", "Kain_Hijau")[(i // 2) % 4]
        n = max(16, int(r * 1.4))
        m.tube([(300 + (r + 0.5 * math.sin(k * 2.4)) * math.cos(a), 10 + (r + 0.5 * math.sin(k * 2.4)) * math.sin(a), 0.2) for k, a in enumerate(np.linspace(0, 2 * math.pi, n + 1))], 2.9 / 2.4, mat, 6)
        m.tube([(300 + (r + 2.6) * math.cos(a), 10 + (r + 2.6) * math.sin(a), 0.2) for a in np.linspace(0, 2 * math.pi, n + 1)], 2.9 / 2.4, mat, 6)


def kardus_buka(m):
    lo, hi = (-597, -136, 0), (-546, -84, 38)
    for a, b in (((lo[0], lo[1], 0), (hi[0], lo[1] + 1, 38)), ((lo[0], hi[1] - 1, 0), (hi[0], hi[1], 38)), ((lo[0], lo[1], 0), (lo[0] + 1, hi[1], 38)), ((hi[0] - 1, lo[1], 0), (hi[0], hi[1], 38))):
        m.box(a, b, "Kardus")
    m.box((lo[0] + 1, lo[1] + 1, 0), (hi[0] - 1, hi[1] - 1, 22), "Kain_Putih")
    m.box((hi[0], lo[1], 37), (hi[0] + 22, hi[1], 37.8), "Kardus", turn=(1, 38), pivot=(hi[0], 0, 38))
    m.box((lo[0], hi[1], 37), (hi[0], hi[1] + 20, 37.8), "Kardus", turn=(0, -46), pivot=(0, hi[1], 38))
    for (x, y, dx, dy), mat in zip(((-585, -120, -6, -4), (-578, -112, 3, -6), (-588, -104, -4, 5)), ("Putih", "Kain_Merah", "Lakban")):
        m.tube([(x, y, 16), (x + dx, y + dy, 66)], 3.2, mat, 16)
    m.box((-572, -128, 14), (-551, -125, 52), "Logam", turn=(0, -10), pivot=(0, -126, 20))
    m.picture((-561.5, -123.0, 33.6), (9, 0, 0), (0, -2.7, 15.3), (0, 0.985, 0.17), "Isi", cell(3, 2))
    m.ball((-562, -102, 27), (9, 9, 8), "Jepit", 20, 12)
    m.hull(lo, hi)


def diam():
    m = Model("SM_Isi")
    for part in (lemari_buku, mesin_jahit, televisi, peti, tungku, meja_dapur, dinding, lantai, kardus_buka):
        part(m)
    return m.build(0.35)


# ---- benda gantung dan goyang; titik asal di titik putarnya ----

def gantung_daun(name, seed, length):
    global rng
    rng = np.random.default_rng(seed)
    m = Model(name)
    m.tube([(0, 0, 0), (0, 0, -14)], 0.5, "Kain_Putih", 6)
    for i in range(4):
        a = i * math.pi / 2 + 0.4
        m.tube([(0, 0, -14), (9 * math.cos(a), 9 * math.sin(a), -36), (12.6 * math.cos(a), 12.6 * math.sin(a), -46), (8 * math.cos(a), 8 * math.sin(a), -63), (0, 0, -67)], 0.55, "Kain_Putih", 6)
    m.ball((0, 0, -14), (1.6, 1.6, 2), "Kayu_Muda", 12, 8)
    for i in range(9):
        a = i * 0.7
        m.tube([(0, 0, -66), (2.4 * math.cos(a), 2.4 * math.sin(a), -80)], 0.4, "Kain_Putih", 5)
    m.lathe([(0, -62), (7, -62), (11.6, -46), (12.4, -46), (12.4, -43), (10.8, -43), (10.4, -47)], "Genteng", 28)
    m.lathe([(10.6, -46.5), (0, -45)], "Tanah_Gelap", 20)
    for i in range(17):
        a = rng.uniform(0, 6.28)
        out, drop = rng.uniform(13, 21), rng.uniform(0.35, 1.0) * length
        path = [np.array((math.cos(a) * r, math.sin(a) * r, z)) for r, z in ((5, -45), (out * 0.7, -39), (out, -46), (out + rng.uniform(0, 5), -46 - drop * 0.5), (out + rng.uniform(-3, 5), -46 - drop))]
        m.tint = rng.random()
        fine = [path[min(int(t), 3)] * (1 - t % 1) + path[min(int(t) + 1, 4)] * (t % 1) for t in np.linspace(0, 3.999, 14)]
        m.tube(fine, 0.35, "Daun", 5)
        for p in fine[2:]:
            for _ in range(2):
                b = rng.uniform(0, 6.28)
                m.tint = rng.random()
                leaf(m, p, (math.cos(b), math.sin(b), rng.uniform(-0.9, 0.3)), rng.uniform(6, 10), rng.uniform(4.5, 6.5))
    m.tint = 0
    return m.build(0)


def gantung_burung():
    """Bangau kertas buatan Kirana."""
    m = Model("SM_GantungBurung")
    m.tube([(-22, 0, -10), (22, 0, -10)], 0.8, "Kayu_Muda", 10)
    m.tube([(-14, 0, -10), (0, 0, 0), (14, 0, -10)], 0.3, "Kain_Putih", 5)
    mats = ("Bunga_Putih", "Bunga_Merah", "Bunga_Kuning", "Bunga_Ungu", "Bunga_Putih")
    for i, (x, drop) in enumerate(((-20, 34), (-10, 56), (0, 40), (10, 64), (20, 30))):
        m.tube([(x, 0, -10), (x, 0, -10 - drop)], 0.18, "Kain_Putih", 5)
        c, a = np.array((x, 0, -14 - drop), float), i * 1.3
        f, s = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
        up = np.array((0, 0, 1.0))
        tris = [(c + f * 4, c - f * 4, c + s * 11 + up * 5), (c + f * 4, c - f * 4, c - s * 11 + up * 5), (c + f * 5, c + up * 3.5, c - up * 2.5), (c - f * 5, c + up * 3.5, c - up * 2.5),
                (c + f * 3 + up * 1, c + f * 4.4 - up * 1, c + f * 10 + up * 8), (c + f * 10 + up * 8, c + f * 9 + up * 6.6, c + f * 13 + up * 5), (c - f * 3 + up * 1, c - f * 4.4 - up * 1, c - f * 12 + up * 6)]
        for t in tris:
            m.poly([tuple(p) for p in t], mats[i])
            m.poly([tuple(p) for p in t[::-1]], mats[i])
    return m.build(0)


def gantung_bumbu():
    """Bawang putih, cabai, dan jagung yang dikeringkan."""
    m = Model("SM_GantungBumbu")
    m.tube([(0, 0, 0), (0, 0, -16)], 0.6, "Rotan", 6)
    m.tube([(-17, 0, -16), (17, 0, -16)], 1.0, "Kayu", 10)
    for x, kind in ((-14, 0), (0, 1), (14, 2)):
        m.tube([(x, 0, -16), (x, 0, -62)], 0.7, "Rotan", 6)
        for i in range((13, 34, 8)[kind]):
            t = i / (13, 34, 8)[kind]
            a = i * 2.4
            z = -22 - 40 * t
            if kind == 0:
                m.ball((x + 3.4 * math.cos(a), 3.4 * math.sin(a), z), (3.2, 3.2, 2.9), "Bulu_Putih", 14, 10)
                m.tube([(x + 3.4 * math.cos(a), 3.4 * math.sin(a), z + 2.4), (x + 1 * math.cos(a), math.sin(a), z + 6)], [0.9, 0.4], "Bulu_Putih", 6)
            elif kind == 1:
                p = np.array((x + 1.4 * math.cos(a), 1.4 * math.sin(a), z))
                d = np.array((math.cos(a) * 2.8, math.sin(a) * 2.8, -4.5))
                m.tube([p, p + d * 0.6, p + d * 1.3 + (0, 0, -1.5)], [0.9, 0.8, 0.15], "Apel" if i % 5 else "Daun", 7)
            else:
                p = np.array((x + 2.6 * math.cos(a), 2.6 * math.sin(a), z))
                m.tube([p + (0, 0, 7), p + (0, 0, 4), p + (math.cos(a), math.sin(a), -3), p + (math.cos(a) * 1.4, math.sin(a) * 1.4, -7)], [0.6, 2.1, 2.2, 0.6], "Oyen", 10)
    return m.build(0)


def kursi_goyang():
    """Kursi goyang rotan Nenek. Titik asal di pusat lengkung kakinya, 110 cm di atas lantai. Depan = Y+."""
    m = Model("SM_KursiGoyang")
    R, f = 110.0, -110.0
    for s in (-1, 1):
        x = s * 25
        m.tube([(x, R * math.sin(a), -R * math.cos(a) + 1.8) for a in np.linspace(-0.56, 0.40, 21)], 2.1, "Rotan", 12)
        m.tube([(x, 23, f + 5), (x, 24, f + 38), (x, 23, f + 60)], 1.9, "Rotan", 12)
        m.tube([(x, -21, f + 5), (x, -21, f + 38), (x * 0.98, -29, f + 74), (x * 0.92, -40, f + 108)], [1.9, 1.9, 1.8, 1.6], "Rotan", 12)
        m.tube([(x, -27, f + 62), (x * 1.06, 0, f + 63), (x * 1.06, 22, f + 61), (x, 30, f + 57), (x, 27, f + 53)], 2.0, "Rotan", 12)
        m.tube([(x, -20, f + 20), (x, 23, f + 20)], 1.2, "Rotan", 8)
    for y, z in ((23, 20), (-21, 20), (23, 37), (-21, 37)):
        m.tube([(-25, y, f + z), (25, y, f + z)], 1.4, "Rotan", 10)
    m.tube([(23 * math.cos(a), -40 - 3 * math.sin(a), f + 108 + 9 * math.sin(a)) for a in np.linspace(0, math.pi, 13)], 1.7, "Rotan", 12)
    m.box((-24, -21, f + 38), (24, 24, f + 40), "Rotan")
    back = lambda t: (-22.5 - 18 * t, f + 46 + 64 * t)
    for i in range(9):
        x = -20 + i * 5
        m.tube([(x, back(0)[0], back(0)[1]), (x, back(0.5)[0] - 1, back(0.5)[1]), (x, back(1)[0], back(1)[1] + 6 * (1 - (x / 22) ** 2))], 0.8, "Rotan", 7)
    for t in (0.12, 0.5, 0.88):
        m.tube([(-22, back(t)[0] + 1, back(t)[1]), (22, back(t)[0] + 1, back(t)[1])], 0.9, "Rotan", 7)
    m.blob((0, 2, f + 43.5), (22, 20, 4), "Kain_Merah", 4.5, 32, 10)
    # Bantal dan selimut rajut bergaris yang tersampir di sandaran.
    m.blob((-3, -19, f + 60), (14, 5.5, 13), "Kain_Putih", 3.4, 28, 14)
    for k, mat in enumerate(("Baju_Kirana", "Kain_Putih", "Kain_Hijau", "Kain_Putih", "Baju_Kirana")):
        rows = []
        for i in range(21):
            t = i / 20
            if t < 0.45:
                q = back(1 - t / 0.45 * 0.75)
                y, z = q[0] + 3.4, q[1]
                if t < 0.04:
                    y, z = back(1)[0], back(1)[1] + 12
            else:
                q = back(1 - (t - 0.45) / 0.55 * 0.9)
                y, z = q[0] - 4.0, q[1]
            rows.append((y, z))
        rows = rows[8::-1] + [(back(1)[0], back(1)[1] + 11.5)] + rows[10:]
        m.sheet([[(2 + k * 4 + j * 1.0, y + 0.5 * math.sin(j + i * 0.5), z) for j in range(5)] for i, (y, z) in enumerate(rows)], mat)
    return m.build(0.3)


# ---- benda kecil yang bebas meluncur; titik asal di tengah alas ----

def benang(name, mat):
    m = Model(name)
    m.ball((0, 0, 8.5), (8, 8, 8), mat, 24, 16)
    for i in range(26):
        n = rng.normal(0, 1, 3)
        n /= np.linalg.norm(n)
        u = np.cross(n, (0.3, 0.5, 0.8))
        u /= np.linalg.norm(u)
        v, off = np.cross(n, u), rng.uniform(-3, 3)
        r = math.sqrt(8.3 ** 2 - off ** 2)
        m.tube([np.array((0, 0, 8.5)) + n * off + (u * math.cos(a) + v * math.sin(a)) * r for a in np.linspace(0, 2 * math.pi, 23)], 0.55, mat, 5)
    for s in (-1, 1):
        d = np.array((0.55 * s, 0.4, 0.75))
        c = np.array((0, 0, 8.5))
        m.tube([c - d * 6, c + d * 17], 0.5, "Kayu_Muda", 8)
        m.ball(tuple(c + d * 17), (1.1, 1.1, 1.1), "Kayu_Muda", 10, 8)
    m.hull((-7, -7, 0), (7, 7, 17))
    return m.build(0)


def buku():
    m = Model("SM_Buku")
    m.box((-9, -12.5, 0), (9, 12.5, 0.6), "Cat_Merah")
    m.box((-9, -12.5, 4.4), (9, 12.5, 5), "Cat_Merah")
    m.box((-9.4, -12.5, 0), (-8.8, 12.5, 5), "Cat_Merah")
    m.box((-8.8, -12, 0.6), (8.5, 12, 4.4), "Putih")
    m.box((-4, -6, 5), (4, 6, 5.15), "Logam")
    m.box((3, 12, 2.2), (5, 16, 2.5), "Kain_Biru")
    m.hull((-9, -12.5, 0), (9, 12.5, 5))
    return m.build(0.25)


def cangkir():
    m = Model("SM_Cangkir")
    mug(m, 0, 0, 0, "Keramik", 1.25)
    m.lathe([(5.3, 10.4), (5.6, 11.4), (5.0, 11.4)], "Cat_Biru", 24)
    m.hull((-5, -5, 0), (5, 5, 11))
    return m.build(0)


def mobil():
    m = Model("SM_Mobil")
    m.blob((0, 0, 7), (15, 7, 4), "Cat_Merah", 6, 28, 10)
    m.blob((-2, 0, 12.5), (8, 6.2, 4.4), "Cat_Merah", 5, 24, 10)
    m.box((-7.6, -5.4, 11), (4, 5.4, 14.6), "Layar")
    m.box((-3, -6.3, 10), (-1.4, 6.3, 16), "Cat_Merah")
    for x in (-9, 9):
        for y in (-1, 1):
            m.lathe([(0, 0), (4, 0), (4.4, 0.8), (4.4, 2.6), (4, 3.4), (1.6, 3.4), (1.4, 4), (0, 4)] if y > 0 else [(0, -4), (1.4, -4), (1.6, -3.4), (4, -3.4), (4.4, -2.6), (4.4, -0.8), (4, 0), (0, 0)], "Hitam", 24, (x, y * 5.6, 4.4), 1)
            m.ball((x, y * 9.2, 4.4), (1.8, 0.8, 1.8), "Logam", 14, 8)
    for y in (-1, 1):
        m.ball((14.4, y * 4, 8), (1.2, 1.6, 1.6), "Kue", 12, 8)
    m.hull((-15, -9, 0), (15, 9, 16))
    return m.build(0.3)


def beruang():
    m = Model("SM_Beruang")
    B = "Boneka"
    m.ball((0, 0, 13), (9.5, 8.5, 11), B, 28, 18)
    m.ball((0, 3.4, 12.5), (6.6, 6, 8), "Bulu_Putih", 24, 16)
    m.ball((0, 1, 29.5), (8.8, 8, 8), B, 28, 18)
    m.ball((0, 7.6, 27.6), (4, 3.4, 3.2), "Bulu_Putih", 20, 14)
    m.ball((0, 10.8, 28.8), (1.5, 1.0, 1.1), "Hitam", 14, 10)
    for s in (-1, 1):
        m.ball((s * 7, 0, 36.4), (3.4, 2.2, 3.4), B, 18, 12)
        m.ball((s * 7, 1.5, 36.2), (2.0, 1.2, 2.0), "Bulu_Putih", 14, 10)
        m.ball((s * 3.4, 8.1, 31.6), (1.0, 0.7, 1.1), "Hitam", 14, 10)
        m.tube([(s * 7, 0, 20), (s * 12, 4, 16), (s * 13.5, 8, 12)], [3.2, 3.3, 3.4], B, 14)
        m.ball((s * 13.5, 8, 12), (3.4, 3.4, 3.4), B, 16, 12)
        m.tube([(s * 5, 2, 4.4), (s * 8, 11, 4), (s * 9, 16, 4.4)], [4.2, 4.0, 3.8], B, 14)
        m.ball((s * 9, 16.6, 5), (3.9, 2.8, 4.6), B, 18, 12)
        m.ball((s * 9, 18.8, 5.2), (2.5, 1.0, 3.0), "Bulu_Putih", 14, 10)
        m.blob((s * 4.4, 7.8, 21), (4, 1.4, 2.6), "Kain_Merah", 2.6, 14, 8)
    m.ball((0, 8.6, 21), (1.6, 1.4, 1.6), "Kain_Merah", 12, 8)
    m.hull((-10, -8, 0), (10, 14, 36))
    return m.build(0)


GROUPS = {
    "diam": (diam,),
    "lepas": (lambda: gantung_daun("SM_GantungDaun", 3, 62), lambda: gantung_daun("SM_GantungDaunB", 8, 38), gantung_burung, gantung_bumbu, kursi_goyang,
              lambda: benang("SM_Benang", "Kain_Merah"), lambda: benang("SM_BenangB", "Kain_Biru"), buku, cangkir, mobil, beruang),
}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    made = [f() for f in GROUPS[which]]
    if which == "lepas":
        x = 0
        for obj in made:
            obj.location = (x, 0, 1.1 if "Kursi" in obj.name else 1.6 if "Gantung" in obj.name else 0.3)
            x += 0.62
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_lepas.png"), [], (310, 760, 190), (310, 0, 78), 45, (1800, 600))
    else:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_isi.png"), [], (0, 1150, 380), (0, -100, 110), 26, (1800, 800))
    print("SELESAI")
