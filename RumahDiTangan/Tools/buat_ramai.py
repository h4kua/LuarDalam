"""Isi pemandangan di sepanjang jalan dan hewan kecilnya, dipakai RdtRamai.cpp.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_ramai.py -- semua
Hewannya menghadap X+, titik asalnya di telapak kakinya.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model

rng = np.random.default_rng(909)
TAU = 2 * math.pi


def bilah(m, akar, arah, panjang, lebar, tekuk, mat, ruas=6):
    """Satu helai daun yang melengkung karena beratnya sendiri."""
    dx, dy = math.cos(arah), math.sin(arah)
    baris = []
    for i in range(ruas + 1):
        t = i / ruas
        keluar, naik = panjang * tekuk * t ** 1.7, panjang * (t - 0.42 * tekuk * t ** 2.4)
        w = lebar * (0.55 + 0.9 * t) * (1 - t) ** 0.55 if t < 1 else 0.02
        lipat = 0.35 * w
        c = np.array((akar[0] + dx * keluar, akar[1] + dy * keluar, akar[2] + naik))
        s = np.array((-dy, dx, 0.0))
        baris.append([c - s * w + (0, 0, lipat), c, c + s * w + (0, 0, lipat)])
    m.sheet(baris, mat)
    return baris[-1][1]


def ilalang():
    m = Model("SM_Ilalang")
    for i in range(26):
        a, r = rng.uniform(0, TAU), rng.uniform(1, 15)
        bilah(m, (r * math.cos(a), r * math.sin(a), 0), a + rng.uniform(-0.7, 0.7), rng.uniform(58, 104), rng.uniform(1.0, 1.7), rng.uniform(0.18, 0.62), "Rumput_Bilah")
    # Malainya putih dan berbulu, merunduk ke arah angin.
    for i in range(7):
        a, r = rng.uniform(0, TAU), rng.uniform(1, 10)
        x, y, h, k = r * math.cos(a), r * math.sin(a), rng.uniform(98, 134), rng.uniform(10, 24)
        batang = [(x + k * t ** 2, y + 0.4 * k * t ** 2, h * t) for t in np.linspace(0, 1, 7)]
        m.tube(batang, 0.45, "Rumput_Bilah", 5)
        ujung = np.array(batang[-1])
        malai = [ujung + np.array((11 * t + 4 * t * t, 4 * t, 17 * t - 9 * t * t)) for t in np.linspace(0, 1, 7)]
        m.tube(malai, [0.5, 1.9, 2.4, 2.2, 1.7, 1.0, 0.2], "Bunga_Putih", 7)
    m.build(0)


def pakis():
    m = Model("SM_Pakis")
    for i in range(11):
        a, p, naik = TAU * i / 11 + rng.uniform(-0.2, 0.2), rng.uniform(44, 66), rng.uniform(0.62, 0.95)
        tulang = [(math.cos(a) * p * t, math.sin(a) * p * t, 4 + p * naik * (t - 0.86 * t * t)) for t in np.linspace(0, 1, 12)]
        m.tube(tulang, [0.7 * (1 - 0.8 * t) for t in np.linspace(0, 1, 12)], "Daun_Gelap", 5)
        for k in range(1, 12):
            t = k / 11.5
            c, l = np.array(tulang[k]), 15 * math.sin(math.pi * min(1, 0.18 + 0.82 * t)) ** 0.8 * (1.12 - t)
            maju, samping = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
            for s in (-1, 1):
                u = c + samping * s * l + maju * l * 0.35 + (0, 0, -0.18 * l)
                tengah = (c + u) / 2
                m.sheet([[c - maju * 0.8, c + maju * 0.8], [tengah - maju * 1.7 + (0, 0, 0.5), tengah + maju * 1.7 + (0, 0, 0.5)], [u - maju * 0.1, u + maju * 0.1]], "Daun_Gelap")
    m.build(0)


def jamur():
    m = Model("SM_JamurHutan")
    for x, y, h, r in ((0, 0, 15, 8), (9, 5, 9, 5), (-7, 6, 11, 6), (3, -9, 7, 4.4), (-10, -4, 5, 3.2)):
        miring = np.array((x, y)) * 0.12
        m.tube([(x, y, -2), (x + miring[0] * 0.4, y + miring[1] * 0.4, h * 0.5), (x + miring[0], y + miring[1], h)], [r * 0.24, r * 0.19, r * 0.2], "Kain_Putih", 9)
        m.lathe([(0, h - r * 0.12), (r * 0.6, h - r * 0.16), (r * 0.98, h - r * 0.08), (r, h + r * 0.06), (r * 0.8, h + r * 0.38), (r * 0.42, h + r * 0.56), (0, h + r * 0.6)], "Sarung_Muda", 20, (x + miring[0], y + miring[1], 0))
    m.build(0)


def kodok():
    m = Model("SM_Kodok")
    # Badan duduk: dada tegak, punggung miring ke belakang.
    m.tube([(-9, 0, 4.2), (-6, 0, 5.6), (-1.5, 0, 7.6), (3.5, 0, 9.0), (7.5, 0, 9.2), (10.4, 0, 8.4), (11.8, 0, 7.8)], [1.6, 4.3, 5.6, 5.5, 4.7, 3.1, 0.7], "Kulit_Kodok", 18)
    m.ball((4.6, 0, 6.4), (4.6, 4.7, 3.6), "Kain_Putih", 18, 10)
    for s in (-1, 1):
        # Mata menonjol di atas kepala.
        m.ball((6.6, 3.1 * s, 12.6), (1.9, 1.7, 1.9), "Kulit_Kodok", 14, 9)
        m.ball((7.3, 3.75 * s, 12.9), (1.35, 1.15, 1.4), "Mata_Oyen", 14, 9)
        m.ball((8.05, 4.3 * s, 12.95), (0.8, 0.62, 0.55), "Hitam", 10, 7)
        # Paha belakang terlipat, telapaknya lebar.
        m.tube([(-6.5, 3.8 * s, 4.6), (-3.2, 6.8 * s, 5.6), (1.0, 7.9 * s, 4.2)], [2.4, 2.9, 1.7], "Kulit_Kodok", 12)
        m.tube([(1.0, 7.9 * s, 4.2), (-3.4, 8.2 * s, 2.0), (-5.6, 7.6 * s, 0.9)], [1.6, 1.2, 0.8], "Kulit_Kodok", 10)
        for j in (-0.42, 0, 0.42):
            m.tube([(-5.6, 7.6 * s, 0.8), (-5.6 + 6.4 * math.cos(j), 7.6 * s + 6.4 * math.sin(j) + 0.8 * s, 0.45)], [0.7, 0.42], "Kulit_Kodok", 7)
        # Kaki depan pendek, ujungnya menghadap ke dalam.
        m.tube([(5.4, 3.7 * s, 6.6), (6.2, 5.4 * s, 3.4), (7.0, 4.7 * s, 0.7)], [1.5, 1.15, 0.75], "Kulit_Kodok", 10)
        for j in (-0.5, 0, 0.5):
            m.tube([(7.0, 4.7 * s, 0.6), (7.0 + 2.6 * math.cos(j), 4.7 * s + 2.6 * math.sin(j), 0.4)], [0.55, 0.36], "Kulit_Kodok", 6)
    m.build(0)


def pipit():
    m = Model("SM_Pipit")
    m.tube([(-6.4, 0, 6.0), (-4.4, 0, 6.2), (-1.4, 0, 6.6), (1.8, 0, 7.4), (4.0, 0, 9.0), (5.0, 0, 10.2)], [0.8, 2.3, 3.4, 3.3, 2.5, 1.8], "Bulu_Pipit", 16)
    m.ball((0.8, 0, 5.9), (3.7, 2.9, 2.7), "Kain_Putih", 16, 10)
    m.ball((5.4, 0, 11.0), (2.5, 2.25, 2.25), "Bulu_Pipit", 16, 10)
    m.lathe([(0.95, 0), (0.7, 0.9), (0.28, 1.9), (0, 2.4)], "Kayu_Muda", 10, (7.5, 0, 10.8), 0)
    for s in (-1, 1):
        m.ball((6.6, 1.7 * s, 11.5), (0.5, 0.42, 0.5), "Hitam", 9, 6)
        m.tube([(0.2, 1.2 * s, 4.0), (0.9, 1.3 * s, 2.0), (0.4, 1.3 * s, 0.3)], [0.42, 0.26, 0.24], "Kayu_Muda", 6)
        for j in (-0.5, 0, 0.5, math.pi):
            m.tube([(0.4, 1.3 * s, 0.25), (0.4 + 1.5 * math.cos(j), 1.3 * s + 1.5 * math.sin(j), 0.15)], 0.17, "Kayu_Muda", 5)
    # Ekornya pipih, sedikit mendongak.
    m.sheet([[(-5.4, -1.2, 6.2), (-5.4, 0, 6.6), (-5.4, 1.2, 6.2)], [(-9.6, -1.6, 7.0), (-9.8, 0, 7.3), (-9.6, 1.6, 7.0)], [(-13.0, -2.0, 7.9), (-12.2, 0, 7.9), (-13.0, 2.0, 7.9)]], "Bulu_Pipit")
    m.build(0)
    m = Model("SM_PipitSayap")
    m.sheet([[(3.6, 0, 0), (0.5, 0, 0.5), (-4.4, 0, 0)], [(3.8, 5, 0.6), (0.0, 5, 1.0), (-5.6, 5, 0.3)], [(1.8, 10, 0.7), (-1.6, 10, 0.9), (-6.2, 10, 0.4)], [(-2.6, 14.4, 0.4), (-4.4, 14.4, 0.4), (-6.4, 14.0, 0.3)]], "Bulu_Pipit")
    m.build(0)


def cicak():
    m = Model("SM_Cicak")
    m.tube([(-19, 3.4, 0.6), (-15, 2.6, 0.8), (-11, 0.8, 1.0), (-7, -0.4, 1.3), (-3, 0, 1.6), (1.5, 0, 1.7), (4.6, 0, 1.5), (6.2, 0, 1.5), (8.2, 0, 1.5), (10.6, 0, 1.1), (11.4, 0, 0.9)], [0.12, 0.5, 0.85, 1.15, 1.75, 1.9, 1.35, 1.15, 1.75, 1.0, 0.25], "Kulit_Cicak", 14)
    for s in (-1, 1):
        m.ball((8.6, 1.25 * s, 2.4), (0.62, 0.5, 0.6), "Hitam", 9, 6)
        for x, maju in ((4.2, 1.0), (-2.6, -1.0)):
            siku, tapak = (x + 1.2 * maju, 3.6 * s, 1.2), (x + 3.0 * maju, 4.9 * s, 0.35)
            m.tube([(x, 1.2 * s, 1.3), siku, tapak], [0.7, 0.55, 0.42], "Kulit_Cicak", 7)
            for j in np.linspace(-1.1, 1.1, 5):
                a = math.atan2(s * 0.8, maju) + j
                u = (tapak[0] + 1.5 * math.cos(a), tapak[1] + 1.5 * math.sin(a), 0.25)
                m.tube([tapak, u], [0.26, 0.2], "Kulit_Cicak", 5)
                m.ball(u, (0.36, 0.36, 0.18), "Kulit_Cicak", 7, 5)
    m.build(0)


def tambalan():
    """Tambalan darurat di atap: papan yang dipaku menyilang, dan terpal yang ditindih bata. Titik asal di bidang atap."""
    m = Model("SM_TambalanAtap_A")
    for i, (y, z, putar) in enumerate(((-38, 0, 0.05), (-12, 1, -0.04), (14, 0, 0.03), (39, 1, -0.02))):
        dx, dy = math.cos(putar), math.sin(putar)
        p = 76 + 6 * math.sin(i * 2.1)
        m.beam((-dx * p, y - dy * p, 3 + z), (dx * p, y + dy * p, 3 + z), 22, 4, "Papan", (0, 0, 1))
        for s in (-1, 1):
            m.ball((s * (p - 14), y + s * dy * p, 5.6 + z), (1.8, 1.8, 1.0), "Logam", 10, 6)
    for s in (-1, 1):
        m.beam((s * 50 - 6, -54, 8.4), (s * 50 + 6, 56, 8.4), 15, 4, "Kayu_Muda", (0, 0, 1))
    m.build(0.5)
    m = Model("SM_TambalanAtap_B")
    n = 19
    kain = []
    for i in range(n):
        u = 2 * i / (n - 1) - 1
        kain.append([(80 * u + 3 * math.sin(5 * v), 62 * v + 3 * math.sin(4 * u), 5 + 2.6 * math.sin(6.1 * u + 1.7 * v) * math.cos(4.4 * v) + 3.0 * abs(u * v) ** 2) for v in np.linspace(-1, 1, 15)])
    m.sheet(kain, "Terpal")
    for x, y, a in ((-62, -44, 0.3), (60, -46, -0.2), (-60, 45, 0.1), (63, 44, 0.5), (4, -50, 0.0)):
        dx, dy = math.cos(a), math.sin(a)
        m.beam((x - 11 * dx, y - 11 * dy, 12), (x + 11 * dx, y + 11 * dy, 12), 11, 7, "Bata", (0, 0, 1))
    m.build(0.6)


MADE = (ilalang, pakis, jamur, kodok, pipit, cicak, tambalan)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    x = 0
    for f in MADE:
        if which == "semua" or f.__name__ in which.split(","):
            f()
    kecil = {"SM_Kodok": 5, "SM_Pipit": 6, "SM_PipitSayap": 6, "SM_Cicak": 5, "SM_JamurHutan": 3}
    for obj in list(bentuk.bpy.context.scene.objects):
        s = kecil.get(obj.name, 1)
        obj.scale = (s, s, s)
        wide = obj.dimensions.x * s
        obj.location = (x + wide / 2, 0, 0)
        x += wide + 0.25
    bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_ramai.png"), [], (x * 50, x * 72, x * 24), (x * 50, 0, 35), 40, (2000, 900))
    print("SELESAI")
