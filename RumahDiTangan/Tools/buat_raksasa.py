"""Membuat isi ruang raksasa Bab 1: ruang tamu Nenek di mata Kirana yang sekecil kancing.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_raksasa.py -- diam|gerak
Satuannya cm rumah dan titik nolnya tengah lantai ruangan, sama dengan buat_isi.py. Di level semuanya 10 kali lebih besar,
jadi anak tangga setinggi 7 cm di sini adalah 70 cm bagi Kirana. Ia bisa melompat setinggi 95 cm.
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
from buat_isi import COVERS, cell

rng = np.random.default_rng(12)
TAU = 2 * math.pi
circle = lambda n, a0=0.0, a1=TAU: np.linspace(a0, a1, n)


def flat_book(m, lo, hi, mat):
    """Buku rebah. Punggungnya di sisi Y+."""
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    m.tint = rng.random()
    m.box((x0, y0, z0), (x1, y1, z0 + 0.7), mat)
    m.box((x0, y0, z1 - 0.7), (x1, y1, z1), mat)
    m.box((x0, y1 - 0.9, z0 + 0.5), (x1, y1, z1 - 0.5), mat)
    m.box((x0 + 0.8, y0 + 0.8, z0 + 0.7), (x1 - 0.8, y1 - 0.9, z1 - 0.7), "Putih", skip=("z+", "z-"))
    for k in (0.16, 0.8):
        x = x0 + (x1 - x0) * k
        m.box((x, y1 - 0.2, z0 + 0.4), (x + 1.2, y1 + 0.12, z1 - 0.4), "Logam")
    m.tint = 0


def tower(m, spot, stairs):
    """Menara dari buku rebah, setinggi bidang yang diminta."""
    x0, x1, y0, y1, top = spot
    z, i = 0.0, 0
    while z < top - 0.1:
        thick = min(top - z, (6.0, 7.5, 5.5, 8.0)[i % 4])
        if top - z - thick < 3:
            thick = top - z
        slip = 0.0 if z + thick >= top - 0.1 else rng.uniform(-1.3, 1.3)
        flat_book(m, (x0 + slip, y0 + rng.uniform(-1, 0), z), (x1 + slip, y1 + rng.uniform(-0.6, 0), z + thick), COVERS[(i * 3 + 1) % 8])
        z, i = z + thick, i + 1
    m.hull((x0, y0, 0), (x1, y1, top))
    for k in range(stairs):
        high = 7.0 * (k + 1)
        a = y1 + (stairs - 1 - k) * 12
        z = 0.0
        while z < high - 0.1:
            flat_book(m, (x0 + rng.uniform(0, 1.6), a + 0.1, z), (x1 - rng.uniform(0, 1.6), a + 12, z + 7), COVERS[(k * 5 + int(z)) % 8])
            z += 7
        m.hull((x0, a, 0), (x1, a + 12, high))


def bendungan(m):
    """Deretan buku tebal yang menahan air dapur, dengan tangga kotak korek di kedua sisinya."""
    x0, x1, y0, y1, top = denah.BENDUNGAN
    y, i = y0, 0
    while y < y1 - 0.5:
        wide = min(y1 - y, rng.uniform(15, 27))
        if y1 - y - wide < 12:
            wide = y1 - y
        m.tint = rng.random()
        mat = COVERS[(i * 3) % 8]
        high = top - 0.4 * (i % 3)
        m.box((x0, y + 0.15, 0), (x1, y + wide - 0.15, high), mat)
        for s, x in ((-1, x0), (1, x1)):
            for k in (0.12, 0.84):
                m.box((x - 0.15, y + 0.6, high * k), (x + 0.15, y + wide - 0.6, high * k + 1.6), "Logam")
            m.box((x - 0.12, y + wide * 0.28, high * 0.38), (x + 0.12, y + wide * 0.72, high * 0.62), "Putih" if i % 2 else "Meteran")
        m.tint = 0
        y, i = y + wide, i + 1
    # Selotip di sambungannya, supaya jelas ini bendungan darurat.
    for k in range(9):
        c, z = y0 + 24 + k * 50, rng.uniform(16, 58)
        for x in (x0 - 0.3, x1 + 0.3):
            m.box((x - 0.12, c - 8, z), (x + 0.12, c + 8, z + 4.6), "Lakban", turn=(0, rng.uniform(-16, 16)))
    m.hull((x0, y0, 0), (x1, y1, top))
    for a, b in ((x0 - 24, x0), (x1, x1 + 24)):
        for k in range(9):
            high, y = 8.0 * (k + 1), 60 + k * 13
            for j in range(k + 1):
                m.tint = rng.random()
                m.box((a + 0.3, y + 0.2, j * 8 + 0.1), (b - 0.3, y + 12.8, j * 8 + 7.9), "Cat_Merah" if (j + k) % 3 else "Cat_Biru")
                out = a + 0.3 if a < x0 - 1 else b - 0.3
                side = -0.12 if a < x0 - 1 else 0.12
                m.box((out, y + 1.4, j * 8 + 1.6), (out + side, y + 11.6, j * 8 + 6.4), "Meteran")
            m.tint = 0
            m.hull((a, y, 0), (b, y + 13, high))


def rel(m):
    """Rel mainan yang mendaki ke rak helm. Bantalannya renggang, jadi tidak bisa dijalani."""
    points = rel_path(4.0)
    ups = []
    for s in (-1, 1):
        rail = []
        for i, p in enumerate(points):
            d = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
            side = np.cross(d, (0, 0, 1))
            rail.append(tuple(p + side / np.linalg.norm(side) * s * 5.6 + (0, 0, 0.9)))
        m.tube(rail, 0.75, "Logam", 8)
    travelled, last = 0.0, points[0]
    for i, p in enumerate(points[1:], 1):
        travelled += np.linalg.norm(p - last)
        last = p
        if i % 3 == 0:
            d = p - points[i - 1]
            side = np.cross(d, (0, 0, 1))
            side /= np.linalg.norm(side)
            m.beam(tuple(p - side * 9 - (0, 0, 0.9)), tuple(p + side * 9 - (0, 0, 0.9)), 2.2, 1.5, ("Kayu_Muda", "Rotan")[i % 2], (0, 0, 1))
        if i % 12 == 0 and p[2] > 12:
            ups.append(p)
    # Penyangganya gelendong benang dan pensil.
    for k, p in enumerate(ups):
        mat = ("Meteran", "Cat_Hijau", "Kain_Merah", "Cat_Biru")[k % 4]
        for s in (-1, 1):
            flat = np.array((0, s * 6.0, 0)) if p[1] > 5 else np.array((s * 6.0, 0, 0))
            foot = p + flat * 1.6
            m.tube([(foot[0], foot[1], 0.0), tuple(p + flat - (0, 0, 2))], 1.7, mat, 6)
            m.lathe([(0, 0), (4.4, 0), (4.4, 1.2), (2.4, 1.6), (2.4, 5), (4.4, 5.4), (4.4, 6.6), (0, 6.6)], "Kayu", 18, (foot[0], foot[1], 0))
    x0, x1, y0, y1, top = denah.STASIUN
    m.box((x0, y0, 0), (x1, y1, top - 0.8), "Kardus")
    m.box((x0 - 1, y0 - 0.6, top - 0.8), (x1 + 1, y1 + 1, top), "Papan")
    m.hull((x0, y0, 0), (x1, y1, top))
    for a in (x0 + 2, x1 - 2):
        m.tube([(a, y1 - 2, top), (a, y1 - 2, top + 26)], 0.9, "Kain_Merah", 8)
    m.box((x0 - 2, y1 - 3, top + 22), (x1 + 2, y1 - 1.4, top + 31), "Kayu_Muda")
    # Rak helm di dinding kiri.
    x0, x1, y0, y1, top = denah.RAK
    m.box((x0, y0, top - 4), (x1, y1, top), "Papan")
    for y in (y0 + 8, y1 - 8):
        m.beam((x0 + 1, y, top - 34), (x1 - 22, y, top - 4), 3, 3, "Kayu", (0, 1, 0))
        m.box((x0 - 1.5, y - 1.5, top - 40), (x0 + 1.5, y + 1.5, top - 4), "Kayu")
    m.lathe([(9, 0), (9, 1.4), (2, 2.4), (2, 11), (5, 14), (0, 15)], "Kayu_Muda", 24, (-566, -192, top))
    m.hull((x0, y0, top - 4), (x1, y1, top))
    # Bagian datarnya bisa diinjak.
    m.hull((-568, -140, 153), (-552, -12, 155.6))


def rel_path(step):
    """Jalur rel: tanjakan lurus, tikungan seperempat lingkaran, lalu lurus ke rak."""
    a, b, c, d = (np.array(p, float) for p in denah.REL)
    out = []
    n = int(np.linalg.norm(b - a) / step)
    out += [a + (b - a) * i / n for i in range(n)]
    out += [np.array((-520 - 40 * math.sin(t), -10 + 40 * math.cos(t), 155.0)) for t in circle(int(63 / step), 0, math.pi / 2)[:-1]]
    n = int(np.linalg.norm(d - c) / step)
    out += [c + (d - c) * i / n for i in range(n + 1)]
    return out


def lantai_kecil(m):
    """Benda kecil yang jatuh ke lantai: bagi Kirana semuanya sebesar perabot."""
    def button(x, y, r, mat, lean=0.0):
        m.lathe([(0, 0.2), (r, 0), (r * 1.06, 0.7), (r, 1.3), (r * 0.8, 1.0), (0, 1.0)], mat, 28, (x, y, 0.1))
        for a in circle(5)[:-1]:
            m.ball((x + r * 0.3 * math.cos(a), y + r * 0.3 * math.sin(a), 1.1), (r * 0.12, r * 0.12, 0.25), "Hitam", 10, 6)

    def pencil(a, b, mat):
        a, b = np.array(a, float), np.array(b, float)
        d = (b - a) / np.linalg.norm(b - a)
        m.tube([tuple(a), tuple(b - d * 5)], 1.5, mat, 6)
        m.tube([tuple(b - d * 5), tuple(b - d * 1.4)], [1.5, 0.45], "Kayu_Muda", 6)
        m.tube([tuple(b - d * 1.4), tuple(b)], [0.45, 0.1], "Hitam", 6)
        m.tube([tuple(a - d * 3), tuple(a)], 1.6, "Logam", 10)
        m.tube([tuple(a - d * 5.4), tuple(a - d * 3)], 1.5, "Jepit", 10)

    for x, y, r, mat in ((-300, -60, 3.4, "Cat_Merah"), (-250, 20, 2.6, "Cat_Biru"), (-505, -30, 3.0, "Meteran"), (-150, -95, 2.8, "Cat_Hijau"), (212, -140, 3.0, "Jepit"), (430, 60, 3.4, "Cat_Biru")):
        button(x, y, r, mat)
    pencil((-300, -20, 1.5), (-262, -42, 1.5), "Meteran")
    pencil((-585, 40, 1.5), (-578, 92, 1.5), "Cat_Hijau")
    pencil((455, -90, 1.5), (500, -78, 1.5), "Kain_Merah")
    # Bola benang yang terurai menjadi jalan setapak benang merah dari tempat mulai.
    path = [(-215 + 0.5 * i * math.cos(i * 0.09) * 1.1, 128 - 3.2 * i + 7 * math.sin(i * 0.33), 0.55) for i in range(70)]
    m.tube(path, 0.5, "Kain_Merah", 6)
    # Kartu domino berdiri, prangko, koin, dan remah biskuit.
    for i in range(9):
        a = 0.6 + i * 0.16
        x, y = -244 - 78 * (1 - math.cos(a)), -88 - 52 * math.sin(a)
        lean = 0 if i < 6 else 18 + (i - 6) * 20
        m.box((x - 0.8, y - 2.4, 0), (x + 0.8, y + 2.4, 9.6), "Hitam", turn=(1, lean), pivot=(x + 0.8, y, 0))
        for k in range(1 + i % 5):
            m.ball((x + 0.85, y - 1.2 + 1.2 * (k % 3), 2 + 2.6 * (k // 2)), (0.12, 0.45, 0.45), "Putih", 8, 5)
        if lean == 0:
            m.hull((x - 0.8, y - 2.4, 0), (x + 0.8, y + 2.4, 9.6))
    for i in range(6):
        x, y = 262 + rng.uniform(0, 90), rng.uniform(-150, 40)
        m.lathe([(0, 0), (1.35, 0), (1.35, 0.22), (0, 0.22)], "Logam", 24, (x, y, 0.1))
    for i in range(60):
        x, y = -560 + rng.uniform(0, 430), rng.uniform(-150, 66)
        s = rng.uniform(0.25, 1.0)
        m.blob((x, y, s * 0.6), (s, s * 0.8, s * 0.7), ("Kue", "Bulu_Putih", "Kue")[i % 3], 2.4, 8, 5, 0.3)
    # Kemoceng debu di kolong mesin jahit: gumpalan debu sebesar kambing.
    for x, y, s in ((-428, -232, 4.5), (-440, -222, 3.2), (-416, -224, 2.6)):
        for i in range(26):
            a, b = rng.uniform(0, TAU), rng.uniform(-1, 1)
            r = math.sqrt(1 - b * b)
            m.tube([(x, y, s), (x + s * 0.9 * r * math.cos(a), y + s * 0.9 * r * math.sin(a), s + s * 0.9 * b), (x + s * 1.3 * r * math.cos(a + 0.3), y + s * 1.3 * r * math.sin(a + 0.3), s + s * 1.25 * b)], [0.7, 0.35, 0.1], "Bulu_Putih", 5)
        m.ball((x, y, s), (s * 0.8, s * 0.8, s * 0.75), "Bulu_Putih", 18, 11)
    # Karung semut: tenda dari saputangan di pojok, dengan lentera.
    x, y = -575, 214
    rows = [[(x - 16 + 32 * i / 12, y - 14 + 28 * j / 12, 17 * (1 - abs(j - 6) / 6) ** 0.8 + 0.6 * math.sin(i * 1.3)) for i in range(13)] for j in range(13)]
    m.sheet(rows, "Gorden")
    m.tube([(x - 18, y, 0), (x - 18, y, 19)], 0.6, "Kayu_Muda", 7)
    m.tube([(x + 18, y, 0), (x + 18, y, 19)], 0.6, "Kayu_Muda", 7)
    m.tube([(x - 18, y, 18), (x + 18, y, 18)], 0.5, "Kayu_Muda", 7)
    m.ball((x + 18, y - 3, 13), (1.6, 1.6, 2.2), "Lampu_Kecil", 14, 9)


def raksasa():
    m = Model("SM_Raksasa")
    tower(m, denah.MENARA_A, 7)
    tower(m, denah.MENARA_B, 0)
    bendungan(m)
    rel(m)
    lantai_kecil(m)
    # Badan gambang: dua palang kayu di bawah bilahnya, dan pemukul yang bersandar.
    x0, wide, y0, y1, _ = denah.GAMBANG
    for y in (y0 + 7, y1 - 7):
        m.box((x0 - 4, y - 1.6, 0.6), (x0 + wide * 6 + 4, y + 1.6, 4.4), "Kayu")
    m.tube([(x0 - 14, y0 + 4, 1.4), (x0 - 8, y1 + 6, 1.4)], 0.9, "Kayu_Muda", 9)
    m.ball((x0 - 14, y0 + 3, 2.6), (2.8, 2.8, 2.6), "Jepit", 18, 11)
    return m.build(0.35)


# ---- yang bergerak ----

def piring():
    """Piring gantung. Titik nol di langit-langit, jadi memutarnya berarti mengayunkannya."""
    m = Model("SM_PiringGantung")
    z = -denah.PIRING_TALI
    m.lathe([(0, z - 2.4), (7, z - 2.4), (8, z - 1.6), (13, z - 0.8), (16.6, z + 0.9), (16.6, z + 1.4), (12, z), (0, z)], "Keramik", 44)
    m.lathe([(12.6, z + 0.25), (14.8, z + 1.0)], "Cat_Biru", 44)
    m.lathe([(0, z + 0.05), (5, z + 0.06)], "Cat_Biru", 30)
    for i in range(3):
        a = TAU * i / 3 + 0.5
        m.tube([(15.8 * math.cos(a), 15.8 * math.sin(a), z + 1), (3 * math.cos(a), 3 * math.sin(a), z + 90), (0, 0, z + 120)], 0.55, "Rafia", 7)
    m.tube([(0, 0, z + 118), (0, 0, 0)], 0.9, "Rafia", 8)
    m.ball((0, 0, z + 119), (2.4, 2.4, 2.8), "Rafia", 14, 9)
    return m.build(0)


def perahu():
    """Perahu kertas tumpangan. Titik nol di permukaan air, haluannya ke X+."""
    m = Model("SM_PerahuBesar")
    bow, stern = (25, 0, 9.5), (-25, 0, 9.5)
    for s in (-1, 1):
        rim, keel0, keel1 = (0, s * 11, 6.0), (13, 0, -2.6), (-13, 0, -2.6)
        for tri in ((bow, rim, keel0), (rim, keel1, keel0), (rim, stern, keel1)):
            for face in (tri, tri[::-1]):
                m.poly(list(face), "Putih")
        # Garis buku tulis di lambungnya.
        for k in range(3):
            t = 0.25 + 0.25 * k
            a = tuple(np.array(bow) * (1 - t) + np.array(keel0) * t + (0, s * 0.15, 0))
            b = tuple(np.array(rim) * (1 - t) + np.array(keel0) * t + (0, s * 0.15, 0))
            m.tube([a, b], 0.14, "Kain_Biru", 4)
            a = tuple(np.array(stern) * (1 - t) + np.array(keel1) * t + (0, s * 0.15, 0))
            b = tuple(np.array(rim) * (1 - t) + np.array(keel1) * t + (0, s * 0.15, 0))
            m.tube([a, b], 0.14, "Kain_Biru", 4)
    deck = [(19, 0), (0, 8.4), (-19, 0), (0, -8.4)]
    m.prism(deck, 2, 1.2, 2.0, "Kardus")
    # Layar dari kertas ulangan, dengan bendera merah.
    m.tube([(4, 0, 1), (4, 0, 34)], 0.6, "Kayu_Muda", 8)
    rows = [[(4 - 1.0 - 11 * t * (1 - 0.35 * k / 8) + 0, 3.4 * math.sin(math.pi * t) * math.sin(math.pi * k / 8), 9 + 20 * k / 8) for t in np.linspace(0, 1, 9)] for k in range(9)]
    m.sheet(rows, "Putih")
    m.sheet([[(4 - 7 * t, 0.7 * math.sin(t * 5), 31 + k * 3.4 + 0.4 * math.sin(t * 4)) for t in np.linspace(0, 1, 7)] for k in range(2)], "Kain_Merah")
    m.hull((-17, -7.5, -2), (17, 7.5, 2.0))
    return m.build(0)


def palang():
    """Palang sedotan di rel. Titik nol di engselnya, palangnya ke X+."""
    m = Model("SM_Palang")
    m.tube([(0, 0, -8), (0, 0, 3)], 1.6, "Kayu", 10)
    for i in range(7):
        m.tube([(1 + i * 3.6, 0, 0), (4.6 + i * 3.6, 0, 0)], 1.25, "Kain_Merah" if i % 2 else "Putih", 12)
    m.ball((0, 0, 0), (2.4, 2.4, 2.4), "Logam", 16, 10)
    m.lathe([(0, -0.5), (3.4, -0.5), (3.4, 0.5), (0, 0.5)], "Meteran", 24, (17, 0, 4.4), 1)
    return m.build(0)


def bilah():
    """Satu bilah gambang. Titik nol di tengah sisi bawahnya. Warnanya diganti di level."""
    m = Model("SM_Bilah")
    _, wide, y0, y1, top = denah.GAMBANG
    half = (y1 - y0) / 2
    m.box((-wide / 2 + 0.5, -half, top - 1.8), (wide / 2 - 0.5, half, top), "Cat_Merah")
    for y in (-half + 7, half - 7):
        m.ball((0, y, top), (0.9, 0.9, 0.7), "Logam", 14, 8)
    m.hull((-wide / 2, -half, 0), (wide / 2, half, top))
    return m.build(0.5)


def kancing():
    """Kancing hati dari kardigan Nenek, berdiri menghadap Y+. Jari-jarinya 2,2 cm: selebar badan Kirana."""
    m = Model("SM_KancingHati")
    shape = []
    for a in circle(49)[:-1]:
        shape.append((0.155 * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) + 0.3, 0.155 * 16 * math.sin(a) ** 3))
    m.prism(shape, 1, -0.32, 0.32, "Jepit")
    for x, z in ((-0.45, 0.45), (0.45, 0.45), (-0.45, -0.35), (0.45, -0.35)):
        m.ball((x, 0.33, z), (0.2, 0.12, 0.2), "Hitam", 10, 6)
        m.ball((x, -0.33, z), (0.2, 0.12, 0.2), "Hitam", 10, 6)
    for a, b in (((-0.45, 0.45), (0.45, -0.35)), ((0.45, 0.45), (-0.45, -0.35))):
        for y in (0.4, -0.4):
            m.tube([(a[0], y, a[1]), (b[0], y, b[1])], 0.09, "Meteran", 6)
    return m.build(0.12)


def manik():
    """Manik kenangan yang tersembunyi: bola kecil berpita, seukuran genggaman orang."""
    m = Model("SM_Manik")
    m.ball((0, 0, 0), (9, 9, 9), "Meteran", 26, 16)
    for a in (0, 1):
        c, s = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2)
        m.tube([(9.1 * math.cos(t) * c, 9.1 * math.cos(t) * s, 9.1 * math.sin(t)) for t in circle(33)], 0.9, "Kain_Merah", 7)
    for s in (-1, 1):
        m.tube([(0, 0, 9), (s * 6, 1, 15), (s * 9, 0, 11), (0, 0, 9)], [1.4, 2.0, 2.0, 1.2], "Kain_Merah", 8)
    return m.build(0)


def bantal():
    x, y, r, h = denah.BANTAL
    m = Model("SM_BantalPantul")
    m.blob((0, 0, h * 0.5), (r, r, h * 0.55), "Kain_Biru", 2.7, 48, 14)
    m.tube([(r * 0.985 * math.copysign(abs(math.cos(a)) ** 0.74, math.cos(a)), r * 0.985 * math.copysign(abs(math.sin(a)) ** 0.74, math.sin(a)), h * 0.5) for a in circle(65)], 0.8, "Meteran", 7)
    m.ball((0, 0, h * 1.02), (2.2, 2.2, 0.9), "Meteran", 18, 9)
    m.hull((-r * 0.86, -r * 0.86, 0), (r * 0.86, r * 0.86, h * 0.95))
    return m.build(0)


GROUPS = {"diam": (raksasa,), "gerak": (piring, perahu, palang, bilah, kancing, manik, bantal)}

if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    made = [f() for f in GROUPS[which]]
    if which == "gerak":
        x = 0
        for obj in made:
            size = 12 if obj.name == "SM_KancingHati" else 2 if obj.name == "SM_Manik" else 1
            obj.scale = (size,) * 3
            obj.location = (x, 0, 3.1 if obj.name == "SM_PiringGantung" else 0.3)
            x += 0.62
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_raksasa_gerak.png"), [], (190, 620, 170), (190, 0, 40), 42, (1800, 700))
    else:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_raksasa.png"), [], (0, 1250, 560), (0, -60, 60), 34, (2000, 900))
    print("SELESAI")
