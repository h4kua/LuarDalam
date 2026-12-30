"""Membuat rumah, perabot, dan benda teka-teki, lalu menyimpannya sebagai FBX.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_model.py -- rumah|dalam|benda
Tiga kelompok itu bisa dijalankan bersamaan.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model

# Ukuran ruangan. Samakan dengan RdtSlide.h dan SlidingCabinet.cpp kalau diubah.
X0, X1, Y0, Y1, H = -600, 600, -250, 250, 320
GAP0, GAP1, PIT = -100, 200, 300
WIN = (-430, -150, 150, 430)
HALF, LOW, HIGH = 62, 113, 237
SIDE_HALF = 80
rng = np.random.default_rng(5)


def holes(length, windows, low, high, height, bottom=0):
    """Potongan dinding di sekitar jendela: (a0, a1, z0, z1)."""
    out = [(-length, length, bottom, low), (-length, length, high, height)]
    edge = -length
    for mid, half in windows:
        out.append((edge, mid - half, low, high))
        edge = mid + half
    return out + [(edge, length, low, high)]


def ruang():
    """Ruangan 12 x 5 x 3,2 m. Dinding hanya terlihat dari dalam, jadi kamera boleh berada di luarnya."""
    m = Model("SM_Ruang")
    for a, b in ((X0, GAP0), (GAP1, X1)):
        m.grid(((a + b) / 2, 0, 0), ((b - a) / 2, 0, 0), (0, 250, 0), (0, 0, 1), "Papan", 100)
    # Ujung papan yang patah di tepi lubang.
    for x, side in ((GAP0, 1), (GAP1, -1)):
        for i in range(25):
            y = Y0 + i * 20
            reach = rng.uniform(1, 9)
            m.tint = rng.random()
            m.box((x, y + 0.5, -3.4), (x + side * reach, y + 19.5, -0.15), "Kayu_Muda", skip=("x-" if side > 0 else "x+",))
            for _ in range(2):
                q = y + rng.uniform(2, 17)
                m.prism([(q - 1.6, -2.8), (q + 1.6, -2.8), (q + 0.6, -0.6), (q - 0.6, -0.6)], 0, *sorted((x + side * reach * 0.7, x + side * (reach + rng.uniform(2, 8)))), "Kayu_Muda")
        m.tint = 0
        m.box((x - side * 2, Y0, -26), (x + side * 1.5, Y1, -3.6), "Kayu", skip=("z+",))
        m.grid((x, 0, -165), (0, 250, 0), (0, 0, 139), (side, 0, 0), "Batu_Gelap", 120)
        for i in range(20):
            m.blob((x, rng.uniform(Y0, Y1), rng.uniform(-285, -45)), (rng.uniform(4, 9), rng.uniform(14, 34), rng.uniform(9, 18)), "Batu_Gelap", jitter=0.2)
    gx, gw = (GAP0 + GAP1) / 2, (GAP1 - GAP0) / 2
    for y, side in ((Y0, 1), (Y1, -1)):
        m.grid((gx, y, -PIT / 2), (gw, 0, 0), (0, 0, PIT / 2), (0, side, 0), "Batu_Gelap", 120)
    m.grid((gx, 0, -PIT), (gw, 0, 0), (0, 250, 0), (0, 0, 1), "Tanah_Gelap", 100)
    for i in range(26):
        r = rng.uniform(8, 26)
        m.blob((rng.uniform(GAP0 + 20, GAP1 - 20), rng.uniform(Y0 + 20, Y1 - 20), -PIT + r * 0.2), (r, r * rng.uniform(0.6, 1), r * 0.55), "Batu_Gelap", jitter=0.25)

    # Langit-langit dan balok.
    m.grid((0, 0, H), (X1, 0, 0), (0, Y1, 0), (0, 0, -1), "Plester", 120)
    for x in range(-560, 600, 160):
        m.box((x - 8, Y0, H - 13), (x + 8, Y1, H), "Kayu", skip=("z+", "y+", "y-"))

    # Dinding: kertas dinding di atas, papan kayu bercat di bawah.
    rail = 94
    for y, side in ((Y0, 1), (Y1, -1)):
        flat = side < 0
        for a0, a1, z0, z1 in holes(X1, [(x, HALF) for x in WIN], LOW, HIGH, H, rail):
            m.grid(((a0 + a1) / 2, y, (z0 + z1) / 2), ((a1 - a0) / 2, 0, 0), (0, 0, (z1 - z0) / 2), (0, side, 0), "Kertas", 120)
        if flat:
            # Dinding depan sering berada di antara kamera dan Kirana: semuanya tipis supaya tidak menghalangi dari belakang.
            # Alas gelap di belakang papan: tanpa ini celahnya tembus ke langit, dan di ruang raksasa lebarnya 8 cm.
            m.quad((0, y - 0.1, 48), (X1, 0, 0), (0, 0, 48), (0, -1, 0), "Kayu")
            for x in range(X0, X1, 25):
                m.tint = rng.random() * 0.5
                m.quad((x + 12.5, y - 0.6, 52), (12.1, 0, 0), (0, 0, 42), (0, -1, 0), "Cat_Hijau")
            m.tint = 0
            for z0, z1 in ((0, 14), (88, 96), (H - 12, H)):
                m.quad((0, y - 1.2, (z0 + z1) / 2), (X1, 0, 0), (0, 0, (z1 - z0) / 2), (0, -1, 0), "Kayu")
            for x in WIN:
                for a0, a1, z0, z1 in ((x - 72, x - 62, 103, 247), (x + 62, x + 72, 103, 247), (x - 62, x + 62, 103, 113), (x - 62, x + 62, 237, 247)):
                    m.quad(((a0 + a1) / 2, y - 1.4, (z0 + z1) / 2), ((a1 - a0) / 2, 0, 0), (0, 0, (z1 - z0) / 2), (0, -1, 0), "Kayu")
            continue
        m.quad((0, y + 0.1, 48), (X1, 0, 0), (0, 0, 48), (0, 1, 0), "Kayu")
        for x in range(X0, X1, 25):
            m.tint = rng.random() * 0.5
            m.box((x + 0.4, y, 12), (x + 24.6, y + 2, 90), "Cat_Hijau", skip=("y-", "z+", "z-"))
        m.tint = 0
        m.box((X0, y, 0), (X1, y + 3.6, 13), "Kayu", skip=("y-", "z-", "x+", "x-"))
        m.box((X0, y, 88), (X1, y + 5.5, 96), "Kayu", skip=("y-", "x+", "x-"))
        m.box((X0, y, H - 12), (X1, y + 6, H), "Kayu", skip=("y-", "z+", "x+", "x-"))
        for x in WIN:
            window(m, x, y)
    for x, side in ((X0, 1), (X1, -1)):
        for a0, a1, z0, z1 in holes(Y1, [(0, SIDE_HALF)], LOW, HIGH, H, rail):
            m.grid((x, (a0 + a1) / 2, (z0 + z1) / 2), (0, (a1 - a0) / 2, 0), (0, 0, (z1 - z0) / 2), (side, 0, 0), "Kertas", 120)
        back = "x-" if side > 0 else "x+"
        m.quad((x + side * 0.1, 0, 48), (0, Y1, 0), (0, 0, 48), (side, 0, 0), "Kayu")
        for y in range(Y0, Y1, 25):
            m.tint = rng.random() * 0.5
            m.box((x, y + 0.4, 12), (x + side * 2, y + 24.6, 90), "Cat_Hijau", skip=(back, "z+", "z-"))
        m.tint = 0
        for d, z0, z1 in ((3.6, 0, 13), (5.5, 88, 96), (6, H - 12, H)):
            m.box((x, Y0, z0), (x + side * d, Y1, z1), "Kayu", skip=(back, "y+", "y-"))
        for a0, a1, z0, z1, d in ((-92, -80, 102, 249, 4), (80, 92, 102, 249, 4), (-96, 96, 102, 113, 9), (-94, 94, 237, 250, 5)):
            m.box((x, a0, z0), (x + side * d, a1, z1), "Kayu", skip=(back,))

    # Lukisan di dinding belakang dan jam di dinding kiri.
    for i, x in enumerate((-290, 0, 290)):
        w = (42, 50, 34)[i]
        h, z = (42, 32, 34)[i], 176
        for a0, a1, z0, z1 in ((x - w - 6, x + w + 6, z + h, z + h + 7), (x - w - 6, x + w + 6, z - h - 7, z - h), (x - w - 6, x - w, z - h, z + h), (x + w, x + w + 6, z - h, z + h)):
            m.box((a0, Y0, z0), (a1, Y0 + 5, z1), "Logam", skip=("y-",))
        u0 = i / 3
        cut = 0.5 * (1 - min(1, h / w)) if i == 1 else 0
        m.picture((x, Y0 + 2, z), (w, 0, 0), (0, 0, h), (0, 1, 0), "Lukisan", (u0, cut, u0 + 1 / 3, 1 - cut))
        m.tube([(x - w * 0.6, Y0 + 3, z + h + 6), (x, Y0 + 2, z + h + 24), (x + w * 0.6, Y0 + 3, z + h + 6)], 0.5, "Logam", 6)
    m.lathe([(0, 0), (30, 0), (32, 2), (32, 5), (28, 6.5), (27, 4)], "Kayu", 40, (X0, -170, 190), 0)
    m.lathe([(27, 4), (0, 4)], "Putih", 40, (X0, -170, 190), 0)
    for a, long, wide in ((0.9, 16, 1.4), (-0.7, 22, 1.0)):
        m.beam((X0 + 5, -170, 190), (X0 + 5, -170 + long * math.sin(a), 190 + long * math.cos(a)), wide * 2, 0.6, "Hitam", (1, 0, 0))
    for i in range(12):
        a = math.pi * i / 6
        m.ball((X0 + 4.4, -170 + 23 * math.sin(a), 190 + 23 * math.cos(a)), (0.6, 1.3, 1.3), "Hitam", 8, 6)

    t = 40
    m.hull((X0 - t, Y0 - t, -PIT), (GAP0, Y1 + t, 0))
    m.hull((GAP1, Y0 - t, -PIT), (X1 + t, Y1 + t, 0))
    m.hull((GAP0 - t, Y0 - t, -PIT - t), (GAP1 + t, Y1 + t, -PIT))
    m.hull((X0 - t, Y0 - t, 0), (X0, Y1 + t, H))
    m.hull((X1, Y0 - t, 0), (X1 + t, Y1 + t, H))
    m.hull((X0 - t, Y0 - t, -PIT), (X1 + t, Y0, H))
    m.hull((X0 - t, Y1, -PIT), (X1 + t, Y1 + t, H))
    m.hull((X0 - t, Y0 - t, H), (X1 + t, Y1 + t, H + t))
    return m.build(0.8)


def window(m, x, y):
    """Bingkai dan gorden jendela di dinding belakang."""
    for a0, a1, z0, z1, d in ((-74, -62, 103, 249, 4.5), (62, 74, 103, 249, 4.5), (-78, 78, 237, 251, 5.5), (-82, 82, 104, 113, 13)):
        m.box((x + a0, y, z0), (x + a1, y + d, z1), "Kayu", skip=("y-",))
    # Palang kacanya ikut daun jendela yang bisa terbuka ditiup angin atau didobrak cakar Oyen: SM_DaunJendela.
    m.tube([(x - 92, y + 13, 262), (x + 92, y + 13, 262)], 1.6, "Logam", 12)
    for s in (-1, 1):
        m.ball((x + s * 94, y + 13, 262), (3.4, 3.4, 3.4), "Logam", 14, 10)
        m.box((x + s * 84 - 1.2, y, 258), (x + s * 84 + 1.2, y + 14, 260), "Logam", skip=("y-",))
        rows = []
        for i in range(15):
            t = i / 14
            z = 259 - 158 * t
            pinch = 1 - 0.52 * math.exp(-((t - 0.66) / 0.20) ** 2)
            row = []
            for j in range(29):
                q = j / 28
                wide = 40 * pinch
                wave = math.sin(q * math.pi * 9 + 0.6 * math.sin(3 * t))
                row.append((x + s * (88 - wide * q), y + 13 + (2.6 + 1.2 * t) * wave * (0.6 + 0.4 * pinch), z + 1.5 * math.sin(q * 9)))
            rows.append(row)
        m.sheet(rows, "Gorden")
        m.tube([(x + s * (70 + 20 * math.cos(a)), y + 13 + 6 * math.sin(a), 155) for a in np.linspace(0, 2 * math.pi, 17)], 1.5, "Logam", 8)


def daun_jendela():
    """Satu daun jendela. Engselnya di titik asal, daunnya ke X positif."""
    m = Model("SM_DaunJendela")
    for lo, hi in (((0, -3, 0), (5, 1, 124)), ((57, -3, 0), (62, 1, 124)), ((5, -3, 0), (57, 1, 5)), ((5, -3, 119), (57, 1, 124)), ((5, -2.4, 60), (57, 0.4, 64))):
        m.box(lo, hi, "Kayu")
    m.box((52, 1, 56), (55, 3.4, 68), "Logam")
    return m.build(0.6)


def kulit(name, parts):
    """Dinding tebal tak terlihat: menahan matahari dan memantulkan cahaya, karena dinding ruangan hanya satu sisi."""
    m = Model(name)
    for lo, hi, mat in parts:
        m.box(lo, hi, mat)
    return m.build(0)


def semua_kulit():
    t, e = 16, 1.5
    for name, y0, y1 in (("SM_Kulit_Belakang", Y0 - t, Y0 - e), ("SM_Kulit_Depan", Y1 + e, Y1 + t)):
        kulit(name, [((a0, y0, z0), (a1, y1, z1), "Kertas") for a0, a1, z0, z1 in holes(X1 + t, [(x, HALF) for x in WIN], LOW, HIGH, H, -10)])
    for name, x0, x1 in (("SM_Kulit_Kiri", X0 - t, X0 - e), ("SM_Kulit_Kanan", X1 + e, X1 + t)):
        kulit(name, [((x0, a0, z0), (x1, a1, z1), "Kertas") for a0, a1, z0, z1 in holes(Y1 + t, [(0, SIDE_HALF)], LOW, HIGH, H, -10)])
    kulit("SM_Kulit_Atas", [((X0 - t, Y0 - t, H + e), (X1 + t, Y1 + t, H + t), "Plester")])
    kulit("SM_Kulit_Lantai", [((X0, Y0, -t), (GAP0, Y1, -e), "Papan"), ((GAP1, Y0, -t), (X1, Y1, -e), "Papan")])
    kulit("SM_Kulit_Lubang", [((GAP0 - t, Y0 - t, -PIT - t), (GAP1 + t, Y1 + t, -PIT - e), "Tanah_Gelap"), ((GAP0 - t, Y0 - t, -PIT), (GAP0 - e, Y1 + t, -t), "Batu_Gelap"),
                              ((GAP1 + e, Y0 - t, -PIT), (GAP1 + t, Y1 + t, -t), "Batu_Gelap"), ((GAP0, Y0 - t, -PIT), (GAP1, Y0 - e, -10), "Batu_Gelap"), ((GAP0, Y1 + e, -PIT), (GAP1, Y1 + t, -10), "Batu_Gelap")])


def balok():
    m = Model("SM_Balok")
    for y in (-42, 42):
        m.box((GAP0 - 2, y - 7, -18), (GAP1 + 2, y + 7, -1.5), "Kayu")
    return m.build(1.6)


def fondasi(m):
    """Fondasi batu yang ikut tercabut bersama rumah."""
    t = 14
    lo, hi = -PIT - 10, -22
    m.box((X0 - t + 6, Y0 - t + 6, lo), (X1 + t - 6, Y1 + t - 6, hi), "Batu_Gelap", skip=("z+",))
    rows = 8
    tall = (hi - lo) / rows
    for face in range(4):
        length = (X1 + t) if face < 2 else (Y1 + t)
        for row in range(rows):
            x = -length - rng.uniform(0, 20)
            while x < length:
                w = rng.uniform(34, 66)
                a0, a1 = max(-length, x), min(length, x + w)
                x += w
                if a1 - a0 < 10:
                    continue
                z = lo + (row + 0.5) * tall
                mid, half = (a0 + a1) / 2, (a1 - a0) / 2 - 0.8
                m.tint = rng.random()
                depth = rng.uniform(8, 11)
                if face < 2:
                    m.blob((mid, (1 if face else -1) * (Y1 + t - 7), z), (half, depth, tall / 2 - 0.8), "Batu", 4.2, 14, 8, 0.10)
                else:
                    m.blob(((1 if face == 3 else -1) * (X1 + t - 7), mid, z), (depth, half, tall / 2 - 0.8), "Batu", 4.2, 14, 8, 0.10)
    m.tint = 0


def rumah_luar():
    m = Model("SM_RumahLuar")
    t, lo = 14, -PIT - 10
    fondasi(m)
    for i in range(46):
        r = rng.uniform(26, 62)
        m.blob((rng.uniform(X0, X1), rng.uniform(Y0, Y1), lo - r * 0.15), (r, r * rng.uniform(0.7, 1), r * rng.uniform(0.35, 0.7)), "Tanah", 2.4, 12, 8, 0.25)
    for i in range(34):
        p = np.array((rng.uniform(X0, X1), rng.uniform(Y0, Y1), lo + 4))
        path = [p]
        for k in range(6):
            path.append(path[-1] + np.array((rng.normal(0, 11), rng.normal(0, 11), -rng.uniform(8, 19))))
        m.tube(path, np.linspace(rng.uniform(2.2, 4.4), 0.3, 7), "Kayu", 7)

    # Dinding plester di tiga sisi. Sisi depan ada di SM_RumahTutup.
    for a0, a1, z0, z1 in holes(X1 + t, [(x, HALF) for x in WIN], LOW, HIGH, H, -22):
        m.grid(((a0 + a1) / 2, Y0 - t, (z0 + z1) / 2), ((a1 - a0) / 2, 0, 0), (0, 0, (z1 - z0) / 2), (0, -1, 0), "Plester", 100)
    for x, side in ((X0 - t, -1), (X1 + t, 1)):
        for a0, a1, z0, z1 in holes(Y1 + t, [(0, SIDE_HALF)], LOW, HIGH, H, -22):
            m.grid((x, (a0 + a1) / 2, (z0 + z1) / 2), (0, (a1 - a0) / 2, 0), (0, 0, (z1 - z0) / 2), (side, 0, 0), "Plester", 100)
        out = x + side * 5
        for z0, z1 in ((-24, -6), (H - 18, H)):
            m.box((min(x, out), Y0 - t, z0), (max(x, out), Y1 + t, z1), "Kayu")
        for y in (Y0 - t + 7, Y1 + t - 7):
            m.box((min(x - side * 3, out), y - 9, -24), (max(x - side * 3, out), y + 9, H), "Kayu")
        for a0, a1, z0, z1, d in ((-92, -80, 100, 250, 6), (80, 92, 100, 250, 6), (-98, 98, 99, 113, 15), (-96, 96, 237, 252, 8)):
            m.box((min(x, x + side * d), a0, z0), (max(x, x + side * d), a1, z1), "Kayu")
        for s in (-1, 1):
            shutter(m, (x + side * 3, s * 118, 0), 0, side)
    y = Y0 - t
    for z0, z1 in ((-24, -6), (H - 18, H)):
        m.box((X0 - t, y - 5, z0), (X1 + t, y, z1), "Kayu")
    for x in WIN:
        facade_window(m, x, y, -1)
    # Bibir dinding yang terlihat saat atap dibuka.
    for x0, x1 in ((X0 - t, X0), (X1, X1 + t)):
        m.box((x0, Y0 - t, H), (x1, Y1 + t, H + 3), "Kayu", skip=("z-",))
        m.quad(((x0 + x1) / 2, Y1 + t, (H - 22) / 2), (t / 2, 0, 0), (0, 0, (H + 22) / 2), (0, 1, 0), "Plester")
    m.box((X0, Y0 - t, H), (X1, Y0, H + 3), "Kayu", skip=("z-",))
    m.quad((0, Y1 + t / 2, -11), (X1, 0, 0), (0, t / 2, 0), (0, 0, 1), "Kayu")
    return m.build(1.6)


def shutter(m, at, axis, side):
    """Daun jendela berjalusi yang terbuka, menempel di dinding."""
    x, y, _ = at
    wide = 23
    lo = lambda a, z, d=0: (x + min(0, side * 4) - d, a, z) if axis == 0 else (a, y + min(0, side * 4) - d, z)
    hi = lambda a, z, d=0: (x + max(0, side * 4) + d, a, z) if axis == 0 else (a, y + max(0, side * 4) + d, z)
    mid = y if axis == 0 else x
    m.tint = 0.0
    for a0, a1, z0, z1 in ((-wide, -wide + 6, 108, 242), (wide - 6, wide, 108, 242), (-wide + 6, wide - 6, 108, 116), (-wide + 6, wide - 6, 172, 179), (-wide + 6, wide - 6, 234, 242)):
        m.box(lo(mid + a0, z0), hi(mid + a1, z1), "Cat_Biru")
    m.tint = 0.6
    for z in [*np.arange(119, 170, 6.6), *np.arange(182, 232, 6.6)]:
        m.box(lo(mid - wide + 5, z, -1.2), hi(mid + wide - 5, z + 5.2, -1.2), "Cat_Biru", turn=(1 - axis, (26 if axis == 0 else -26) * side))
    m.tint = 0.0


def facade_window(m, x, y, side, flowers=False, sides=(-1, 1)):
    for a0, a1, z0, z1, d in ((-73, -62, 100, 250, 6), (62, 73, 100, 250, 6), (-80, 80, 99, 113, 16), (-78, 78, 237, 252, 8)):
        lo, hi = sorted((y, y + side * d))
        m.box((x + a0, lo, z0), (x + a1, hi, z1), "Kayu")
    for s in sides:
        shutter(m, (x + s * 97, y + side * 1.5, 0), 1, side)
    if flowers:
        m.box((x - 70, y + 1, 72), (x + 70, y + 25, 97), "Kayu_Muda", skip=("z+",))
        m.quad((x, y + 13, 94), (68, 0, 0), (0, 11, 0), (0, 0, 1), "Tanah")
        for i in range(34):
            p = np.array((x + rng.uniform(-66, 66), y + rng.uniform(5, 23), 94))
            leaf_cluster(m, p, rng.uniform(9, 20), 6)
            if i % 2 == 0:
                q = p + np.array((rng.normal(0, 3), rng.normal(3, 3), rng.uniform(13, 27)))
                m.tube([p, (p + q) / 2 + (0, 1, 1), q], [0.5, 0.45, 0.4], "Daun", 5)
                blossom(m, q, rng.uniform(3.6, 5.2), ("Bunga_Merah", "Bunga_Kuning", "Bunga_Putih")[i // 2 % 3])


def leaf(m, root, direction, long, wide, mat="Daun"):
    """Satu helai daun melengkung, dua sisi."""
    root, d = np.array(root, float), np.array(direction, float)
    d /= np.linalg.norm(d)
    side = np.cross(d, (0.12, 0.07, 0.99))
    side /= np.linalg.norm(side)
    up = np.cross(side, d)
    a = root + d * long * 0.45 + up * long * 0.10
    tip = root + d * long - up * long * 0.12
    l, r = a + side * wide / 2 - up * wide * 0.12, a - side * wide / 2 - up * wide * 0.12
    for order in ((root, l, tip), (root, tip, r)):
        part = m.begin(grain=0, size=0.01)
        m.poly([tuple(p) for p in order], mat, part)
        m.poly([tuple(p) for p in order[::-1]], mat, m.begin(grain=0, size=0.01))


def leaf_cluster(m, at, long, count, mat="Daun"):
    for _ in range(count):
        a, e = rng.uniform(0, 2 * math.pi), rng.uniform(0.2, 1.3)
        m.tint = rng.random()
        leaf(m, at, (math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)), long * rng.uniform(0.7, 1.15), long * 0.42, mat)
    m.tint = 0.0


def blossom(m, at, size, mat):
    turn = rng.uniform(0, 1)
    for i in range(6):
        a = 2 * math.pi * (i + turn) / 6
        m.ball((at[0] + math.cos(a) * size * 0.62, at[1] + math.sin(a) * size * 0.62 + size * 0.15, at[2] + 0.15 * size), (size * 0.46, size * 0.46, size * 0.20), mat, 8, 6)
    m.ball((at[0], at[1] + size * 0.15, at[2] + size * 0.28), (size * 0.32, size * 0.32, size * 0.26), "Jepit", 8, 6)


def atap(m, closed=True):
    """Atap genteng dan segitiga di ujungnya. closed = ada papan di bawah atap."""
    t, over, ridge = 14, 45, 250
    a, b, c = X0 - over, X1 + over, Y1 + over
    top, eave = H + ridge, H - 8
    slope = np.array((0, -c, top - eave), float)
    long = np.linalg.norm(slope)
    if closed:
        m.quad((0, 0, eave + 1), (b, 0, 0), (0, c, 0), (0, 0, -1), "Kayu_Muda")
    else:
        for s in (-1, 1):
            m.quad((0, s * (Y1 + t + c) / 2, eave + 1), (b, 0, 0), (0, (c - Y1 - t) / 2, 0), (0, 0, -1), "Kayu_Muda")
    for x in range(int(a) + 12, int(b), 54):
        for s in (-1, 1):
            m.box((x - 4, s * (Y1 + t), eave - 13), (x + 4, s * (c - 3), eave), "Kayu")
    for s in (-1, 1):
        m.box((a - 2, s * c - 2, eave - 5), (b + 2, s * c + 2, eave + 9), "Kayu")
    # Genteng satu per satu. Tiap keping sedikit miring dan warnanya sedikit beda.
    step, wide = 30.5, 25.8
    rows, cols = math.ceil(long / step), round((b - a) / wide)
    wide = (b - a) / cols
    for s in (-1, 1):
        down = np.array((0, s * c, eave - top), float) / long
        up = np.array((0, s * (top - eave), c), float) / long
        m.poly([(a, 0, top), (b, 0, top), (b, s * c, eave), (a, s * c, eave)][::s], "Kayu")
        for row in range(rows):
            end = min(long + 7, (row + 1) * step + 5)
            for col in range(cols):
                m.tint = float(np.clip(rng.normal(0.4, 0.28), 0, 1))
                x = a + (col + 0.5) * wide
                spin, lift = rng.normal(0, 0.022), rng.uniform(0, 1.3)
                part = m.begin(grain=1, size=0.01)
                prev = None
                for i in range(9):
                    q = i / 8
                    across = (q - 0.5) * (wide + 4)
                    bump = 7.0 * max(0, math.sin(q * math.pi * 1.45 - 0.25)) - 1.6 * (q > 0.72) * math.sin((q - 0.72) / 0.28 * math.pi)
                    near = np.array((x + across - spin * 18, 0, 0)) + down * (end - step - 6) + up * (bump + 1.0) + np.array((0, 0, top))
                    far = np.array((x + across + spin * 18, 0, 0)) + down * end + up * (bump + 4.4 + lift) + np.array((0, 0, top))
                    under = far - up * 2.6
                    if prev is not None:
                        face = [prev[0], near, far, prev[1]]
                        edge = [prev[1], far, under, prev[2]]
                        for f in (face, edge):
                            m.poly([tuple(p) for p in (f if s < 0 else f[::-1])], "Genteng", part)
                    prev = (near, far, under)
    for i in range(round((b - a) / 34)):
        x = a + 17 + i * (b - a) / round((b - a) / 34)
        m.tint = rng.random()
        m.blob((x, 0, top + 2 + rng.uniform(0, 1.4)), (20, 17, 13), "Genteng", 2.6, 16, 8, 0.05)
    m.tint = 0
    # Segitiga di ujung atap.
    for x, side in ((X0 - t, -1), (X1 + t, 1)):
        w = Y1 + t
        for i in range(24):
            y0, y1 = -w + i * 2 * w / 24, -w + (i + 1) * 2 * w / 24
            h0, h1 = (eave + (top - eave) * (1 - abs(q) / c) - 3 for q in (y0, y1))
            m.tint = rng.random() * 0.7
            m.prism([(y0 + 0.6, H - 4), (y1 - 0.6, H - 4), (y1 - 0.6, h1), (y0 + 0.6, h0)], 0, *sorted((x - side * 3, x + side * 2)), "Cat_Hijau")
        m.tint = 0
        m.lathe([(30, 0), (38, 0), (38, 6), (30, 6)] if side > 0 else [(30, -6), (38, -6), (38, 0), (30, 0)], "Kayu", 32, (x + side * 1, 0, H + 92), 0)
        m.lathe([(0, side * 2.4), (30, side * 2.4)][::1 if side < 0 else -1], "Kaca", 32, (x, 0, H + 92), 0)
        for s in (-1, 1):
            m.beam((x + side * 30, 0, top - 3), (x + side * 30, s * (c + 2), eave - 3), 20, 5, "Kayu", (1, 0, 0))
    return top


def rumah_tutup():
    """Atap dan dinding depan, disembunyikan saat Damar mengintip."""
    m = Model("SM_RumahTutup")
    t = 14
    y = Y1 + t
    for a0, a1, z0, z1 in holes(X1 + t, [(x, HALF) for x in WIN], LOW, HIGH, H, -22):
        m.grid(((a0 + a1) / 2, y, (z0 + z1) / 2), ((a1 - a0) / 2, 0, 0), (0, 0, (z1 - z0) / 2), (0, 1, 0), "Plester", 100)
    for z0, z1 in ((-24, -6), (H - 18, H)):
        m.box((X0 - t, y, z0), (X1 + t, y + 5, z1), "Kayu")
    for x in (X0 - t + 8, X1 + t - 8):
        m.box((x - 10, y - 2, -24), (x + 10, y + 7, H), "Kayu")
    for x in WIN:
        # Pintu ada di antara dua jendela kiri, jadi daun jendela di sisi itu ditiadakan.
        facade_window(m, x, y, 1, True, {-430: (-1,), -150: (1,)}.get(x, (-1, 1)))
    # Pintu depan.
    d = -290
    for a0, a1, z0, z1, k in ((-58, -46, -22, 212, 8), (46, 58, -22, 212, 8), (-62, 62, 200, 214, 10)):
        m.box((d + a0, y, z0), (d + a1, y + k, z1), "Kayu")
    for i in range(5):
        m.tint = rng.random() * 0.6
        m.box((d - 46 + i * 18.4, y, -20), (d - 27.9 + i * 18.4, y + 4, 200), "Cat_Merah")
    m.tint = 0
    for z in (20, 160):
        m.box((d - 44, y + 4, z), (d + 30, y + 5.4, z + 7), "Logam")
    m.ball((d + 35, y + 9, 90), (4, 4, 4), "Logam", 16, 10)
    m.lathe([(8, 0), (17, 0), (17, 4), (8, 4)], "Daun", 24, (d, y + 5, 150), 1)
    for i in range(30):
        a = 2 * math.pi * i / 30
        leaf_cluster(m, np.array((d + 14 * math.cos(a), y + 8, 150 + 14 * math.sin(a))), 9, 3)
    # Lentera di kiri kanan pintu.
    for s in (-1, 1):
        q = (d + s * 71, y + 13, 168)
        m.tube([(q[0], y, 186), (q[0], y + 8, 190), (q[0], y + 13, 184), (q[0], y + 13, 180)], 1.0, "Hitam", 8)
        m.lathe([(9, 0), (9, 2), (6, 2)], "Hitam", 8, (q[0], q[1], q[2] - 16))
        m.lathe([(7.5, 2), (8.5, 24)], "Lampu", 8, (q[0], q[1], q[2] - 16))
        m.lathe([(9, 0), (10.5, 0), (3, 8), (0, 10)], "Hitam", 8, (q[0], q[1], q[2] + 8))
        for k in range(4):
            a = math.pi * (k + 0.5) / 2
            m.beam((q[0] + 7.8 * math.cos(a), q[1] + 7.8 * math.sin(a), q[2] - 14), (q[0] + 8.8 * math.cos(a), q[1] + 8.8 * math.sin(a), q[2] + 8), 1.2, 1.2, "Hitam", (1, 0, 0))
    m.box((d - 70, y, -40), (d + 70, y + 46, -22), "Batu")
    m.box((d - 84, y, -62), (d + 84, y + 84, -40), "Batu")

    top = atap(m)
    # Cerobong bata.
    for row in range(23):
        z = H + 80 + row * 10.4
        for lo, hi, axis in (((300, -90), (380, -90), 0), ((300, -10), (380, -10), 0), ((300, -90), (300, -10), 1), ((380, -90), (380, -10), 1)):
            for k in range(4):
                shift = 10 * (row % 2)
                p = -5 + k * 20 + shift
                q0, q1 = max(-4, p), min(84, p + 19)
                if q1 - q0 < 4:
                    continue
                m.tint = rng.random()
                j = rng.uniform(-0.8, 0.8)
                if axis == 0:
                    m.box((300 + q0, lo[1] - 6 + j, z), (300 + q1, lo[1] + 6 + j, z + 9.4), "Bata")
                else:
                    m.box((lo[0] - 6 + j, -90 + q0, z), (lo[0] + 6 + j, -90 + q1, z + 9.4), "Bata")
    m.tint = 0
    m.box((288, -102, H + 318), (392, 2, H + 330), "Batu")
    m.box((304, -86, H + 60), (376, -14, H + 316), "Batu_Gelap")
    m.lathe([(16, 0), (18, 4), (15, 34), (19, 38), (19, 42), (13, 42), (13, 20)], "Genteng", 24, (340, -50, H + 330))
    return m.build(1.6)


def bingkai_ruang():
    """Bingkai ruang Kirana: atap, balok, dan fondasi di sekitar sisi yang terbuka, seperti rumah boneka yang dibelah."""
    t, y = 14, Y1 + 14
    m = Model("SM_AtapBuka")
    m.box((X0 - t, y, H - 16), (X1 + t, y + 6, H + 2), "Kayu")
    atap(m, closed=False)
    m.build(1.6)
    m = Model("SM_FondasiBuka")
    fondasi(m)
    m.box((X0 - t, y - 14, -24), (X1 + t, y + 6, -2), "Kayu")
    return m.build(1.6)


def kaca(name, front):
    """Kaca jendela yang dilihat dari luar. Gorden dan isi kamarnya berupa gambar."""
    m = Model(name)
    t = 11
    views = ((0, 0, 0.5, 1), (0.5, 0, 1, 1))
    for i, x in enumerate(WIN):
        if front:
            m.picture((x, Y1 + t, 175), (62, 0, 0), (0, 0, 62), (0, 1, 0), "Jendela", views[i % 2])
        else:
            m.picture((x, Y0 - t, 175), (-62, 0, 0), (0, 0, 62), (0, -1, 0), "Jendela", views[1 - i % 2])
    if not front:
        for x, side in ((X0 - t, -1), (X1 + t, 1)):
            m.picture((x, 0, 175), (0, -side * 80, 0), (0, 0, 62), (side, 0, 0), "Jendela", views[0])
    return m.build(0)


def bufet():
    """Lemari antik Nenek: kaki bubut, pintu berpanel, dan gagang kuningan."""
    m = Model("SM_Bufet")
    for x in (-134, 134):
        for y in (-50, 50):
            m.lathe([(0, 0), (5, 0), (6.5, 3), (4, 6), (6, 9), (7, 12)], "Kayu", 16, (x, y, 0))
    m.box((-142, -58, 9), (142, 58, 15), "Kayu")
    m.box((-138, -54, 15), (138, 54, 80), "Bufet")
    m.box((-142, -58, 78), (142, 58, 83), "Kayu")
    m.box((-145, -60, 83), (145, 60, 90), "Kayu")
    for x in (-139, -47, 47, 139):
        for y in (-55, 55):
            m.lathe([(3.4, 15), (4.6, 19), (2.8, 23), (3.8, 46), (2.8, 70), (4.6, 74), (3.4, 78)], "Kayu", 14, (x, y, 0))
    for y, s in ((54, 1), (-54, -1)):
        for x in (-93, 0, 93):
            lo, hi = sorted((y, y + s * 3))
            wide = 42 if x else 43
            for a0, a1, z0, z1 in ((-wide, -wide + 8, 17, 76), (wide - 8, wide, 17, 76), (-wide + 8, wide - 8, 17, 25), (-wide + 8, wide - 8, 68, 76)):
                m.box((x + a0, lo, z0), (x + a1, hi, z1), "Bufet_Pintu")
            lo2, hi2 = sorted((y, y + s * 1.2))
            m.box((x - wide + 8, lo2, 25), (x + wide - 8, hi2, 68), "Bufet_Pintu")
            lo3, hi3 = sorted((y, y + s * 2.6))
            m.tint = 0.7
            m.box((x - wide + 14, lo3, 31), (x + wide - 14, hi3, 62), "Bufet_Pintu")
            m.tint = 0
            m.ball((x + wide - 4, y + s * 5.2, 47), (2.4, 2.4, 2.4), "Logam", 14, 10)
            m.lathe([(3.4, 0), (3.4, 0.8), (1.2, 1.4), (1.2, 4)] if s > 0 else [(1.2, -4), (1.2, -1.4), (3.4, -0.8), (3.4, 0)], "Logam", 14, (x + wide - 4, y + s * 3, 47), 1)
            # Bunga ukir di tengah panel.
            for k in range(8):
                a = math.pi * k / 4
                m.ball((x + 6.5 * math.cos(a), y + s * 2.8, 46.5 + 6.5 * math.sin(a)), (3.0, 0.9, 3.0), "Jepit", 10, 6)
            m.ball((x, y + s * 3.0, 46.5), (3.2, 1.3, 3.2), "Putih", 12, 8)
    for x in (-138, 138):
        s = 1 if x > 0 else -1
        lo, hi = sorted((x, x + s * 1.6))
        m.tint = 0.7
        m.box((lo, -40, 26), (hi, 40, 68), "Bufet_Pintu")
        m.tint = 0
    # Taplak rajut.
    rows = [[(-60 + 120 * i / 30, y0, 90.6 if abs(y0) < 60.4 else 90.6 - (abs(y0) - 60.4)) for i in range(31)] for y0 in (-60.9, -60.3, -30, 0, 30, 60.3, 60.9)]
    m.sheet(rows, "Kain_Putih")
    return m.build(0.8)


def lampu():
    m = Model("SM_Lampu")
    m.tube([(0, 0, 0), (0, 0, -84)], 0.8, "Hitam", 8)
    m.lathe([(0, 0), (7, 0), (7, -3), (3, -6), (0, -6)][::-1], "Logam", 24)
    m.lathe([(36, -113), (34, -108), (29, -100), (16, -90), (8, -86), (5, -80), (0, -79)], "Cat_Merah", 40)
    m.lathe([(0, -81), (5, -82.5), (8, -88), (15, -92), (28, -101.5), (33, -109.5), (36, -113)], "Putih", 40)
    m.lathe([(0, -119), (6, -117), (9, -112), (8.4, -106), (4.5, -100), (3.6, -95), (0, -95)], "Lampu", 24)
    return m.build(0)


def saklar():
    m = Model("SM_Saklar")
    m.box((-3, -11, -16), (0, 11, 16), "Keramik")
    m.box((-7, -3.4, -6), (-3, 3.4, 7), "Jepit", turn=(1, 16))
    for z in (-12, 12):
        m.ball((-3, 0, z), (0.6, 1.5, 1.5), "Logam", 12, 8)
    return m.build(0.8)


def toples():
    m = Model("SM_Toples")
    m.lathe([(0, 0), (10.5, 0), (12, 2), (12.4, 8), (12, 18), (10, 22.5), (9.6, 24)], "Kaca_Toples", 32)
    m.lathe([(0, 1), (10.5, 1.4), (11.2, 8), (10.8, 15), (0, 15.6)], "Kue", 24)
    m.lathe([(9.9, 23), (10.8, 23.6), (10.8, 27), (9.8, 28), (0, 28)], "Logam", 32)
    m.ball((0, 0, 28.8), (2.4, 2.4, 1.6), "Kayu", 14, 8)
    m.hull((-10, -10, 0), (10, 10, 28))
    return m.build(0)


def apel():
    m = Model("SM_Apel")
    m.tint = 0
    m.lathe([(0, 1.6), (2.6, 0.4), (5.0, 0.2), (7.4, 2.6), (8.7, 6.4), (8.9, 9.6), (7.8, 13.0), (5.2, 15.0), (2.4, 14.6), (0, 13.2)], "Apel", 28)
    m.tube([(0, 0, 13), (0.3, 0.2, 16), (1.2, 0.5, 19)], [0.5, 0.45, 0.6], "Kayu", 8)
    leaf(m, (0.5, 0.2, 16.5), (1, 0.4, 0.35), 8, 4)
    m.hull((-6, -6, 0), (6, 6, 15))
    return m.build(0)


def kursi():
    m = Model("SM_Kursi")
    for x in (-18, 18):
        m.lathe([(2.0, 0), (2.8, 4), (2.2, 12), (3.0, 30), (2.6, 42)], "Kayu", 14, (x, 17, 0))
        m.beam((x, -15, 0), (x * 1.02, -18, 46), 4.6, 4.6, "Kayu", (0, 1, 0))
        m.beam((x * 1.02, -18, 44), (x * 1.06, -23, 92), 4.4, 4.0, "Kayu", (0, 1, 0))
        m.tube([(x, 17, 16), (x, -16, 16)], 1.3, "Kayu", 8)
    m.tube([(-18, 17, 22), (18, 17, 22)], 1.3, "Kayu", 8)
    m.box((-21.5, -20, 41), (21.5, 21, 45), "Kayu")
    m.blob((0, 0.5, 46.5), (19.5, 18.5, 3.6), "Kain_Merah", 4.5, 28, 10)
    m.box((-19, -24.5, 82), (19, -21, 93), "Kayu")
    m.box((-18.6, -21, 56), (18.6, -18, 60), "Kayu")
    for x in (-10, -3.4, 3.4, 10):
        m.beam((x, -19.6, 59), (x, -22.6, 83), 2.6, 1.6, "Kayu", (0, 1, 0))
    m.hull((-21, -21, 0), (21, 21, 46))
    m.hull((-21, -24, 46), (21, -14, 90))
    return m.build(0.8)


def dapur():
    """Perabot dapur yang tidak bergerak: bak cuci, meja, peti pijakan, dan rak."""
    m = Model("SM_Dapur")
    # Bak cuci di bawah jendela kanan.
    m.box((541, -70, 8), (599, 70, 78), "Cat_Biru")
    m.box((545, -68, 0), (599, 68, 8), "Hitam")
    for y in (-46, 0, 46):
        for a0, a1, z0, z1 in ((-21, -15, 12, 74), (15, 21, 12, 74), (-15, 15, 12, 19), (-15, 15, 67, 74)):
            m.box((538.5, y + a0, z0), (541, y + a1, z1), "Cat_Biru")
        m.ball((536.6, y + (17 if y <= 0 else -17), 45), (2, 2, 2), "Logam", 14, 8)
    # Bak keramik berlubang.
    for lo, hi in (((534, -74, 78), (548, 74, 86)), ((590, -74, 78), (599, 74, 86)), ((548, -74, 78), (590, -42, 86)), ((548, 42, 78), (590, 74, 86))):
        m.box(lo, hi, "Keramik")
    m.box((546, -44, 66), (592, 44, 84), "Keramik", skip=("z+",))
    for lo, hi, n in (((548, -42), (548, 42), (1, 0, 0)), ((590, -42), (590, 42), (-1, 0, 0))):
        m.quad((lo[0], 0, 76), (0, 42, 0), (0, 0, 9), n, "Keramik")
    for y, n in ((-42, (0, 1, 0)), (42, (0, -1, 0))):
        m.quad((569, y, 76), (21, 0, 0), (0, 0, 9), n, "Keramik")
    m.quad((569, 0, 68), (21, 0, 0), (0, 42, 0), (0, 0, 1), "Keramik")
    m.lathe([(0, 68.4), (4, 68.6), (4.6, 68.1)][::-1], "Logam", 16, (569, 0, 0))
    # Keran leher angsa.
    m.lathe([(5, 86), (5, 88), (2.6, 90), (2.6, 96)], "Logam", 20, (594, 0, 0))
    m.tube([(594, 0, 94), (594, 0, 106), (591.5, 0, 111.5), (585, 0, 113.5), (577, 0, 111.5), (573, 0, 106), (572, 0, 101)], [2.2, 2.2, 2.2, 2.2, 2.2, 2.3, 2.6], "Logam", 16)
    # Keramik dinding di kiri kanan jendela.
    for s in (-1, 1):
        for i in range(6):
            for k in range(8):
                m.tint = rng.random() * 0.5 + (0.5 if (i + k) % 5 == 0 else 0)
                a0 = s * (99 + i * 14.5) if s > 0 else s * (99 + (i + 1) * 14.5)
                m.box((597.6, a0 + 0.5, 98 + k * 14.5), (600, a0 + 14, 98 + k * 14.5 + 14), "Ubin", skip=("x+",))
    m.tint = 0
    m.hull((540, -70, 0), (600, 70, 86))
    # Meja berkaki bubut dan taplak kotak-kotak.
    m.box((400, 140, 75), (530, 240, 80), "Kayu")
    m.box((406, 146, 64), (524, 234, 75), "Kayu", skip=("z+", "z-"))
    for x in (411, 519):
        for y in (151, 229):
            m.lathe([(2.4, 0), (3.6, 4), (2.6, 10), (4.4, 34), (3, 54), (5, 60), (5, 66)], "Kayu", 16, (x, y, 0))
    m.hull((400, 140, 0), (530, 240, 80))
    # Kardus pijakan.
    m.box((320, 150, 0), (398, 235, 39), "Kardus")
    m.box((319.6, 150.5, 39), (358.5, 234.5, 40), "Kardus")
    m.box((359.5, 150.5, 39), (398.4, 234.5, 40), "Kardus")
    m.box((354, 149.6, 27), (364, 235.4, 40.3), "Lakban")
    m.picture((359, 149.5, 17), (-24, 0, 0), (0, 0, 8), (0, -1, 0), "Tulisan", (0, 0.5, 1, 1))
    m.hull((320, 150, 0), (398, 235, 40))
    # Rak dengan buku dan tanaman.
    m.box((340, -249, 250), (570, -205, 255), "Kayu")
    for x in (362, 548):
        m.prism([(-249, 250), (-249, 218), (-245, 218), (-212, 246), (-212, 250)], 0, x - 2, x + 2, "Kayu")
    for i, (mat, w, h) in enumerate((("Cat_Merah", 7, 30), ("Cat_Biru", 9, 27), ("Kain_Merah", 6, 32), ("Cat_Hijau", 8, 28))):
        x = 532 + sum((7, 9, 6, 8)[:i]) + i * 0.6
        m.box((x, -246, 255), (x + w, -214, 255 + h), mat)
        m.box((x + 1, -245, 256), (x + w - 1, -213.2, 255 + h - 1), "Putih")
        m.box((x - 0.1, -214.4, 255 + h * 0.7), (x + w + 0.1, -213.6, 255 + h * 0.8), "Logam")
    return m.build(0.8)


def kaleng():
    """Kaleng biskuit Nenek. Isinya, tentu saja, bukan biskuit."""
    m = Model("SM_Kaleng")
    m.lathe([(0, 0), (14, 0), (15, 0.8), (14.6, 1.6), (14.6, 14.4), (15, 15)], "Kaleng", 48)
    m.lathe([(15.6, 13.8), (15.9, 14.6), (15.6, 18.2), (14.6, 19), (12, 19), (11.6, 18.6), (0, 18.6)], "Kaleng", 48)
    m.lathe([(14.75, 4), (14.75, 11)], "Jepit", 48)
    for i in range(12):
        a = 2 * math.pi * i / 12
        m.ball((14.8 * math.cos(a), 14.8 * math.sin(a), 7.5), (1.6, 1.6, 2.2), "Putih", 10, 6)
    m.lathe([(0, 18.8), (7, 18.8), (7.4, 18.5)][::-1], "Jepit", 32)
    return m.build(0)


def gagang():
    m = Model("SM_Gagang")
    m.lathe([(0, 0), (2.6, 0), (3, 1), (2.6, 7), (4.4, 8), (4.4, 11), (3, 12.4), (0, 12.6)], "Logam", 20)
    for i in range(4):
        a = math.pi * i / 2
        c, s = math.cos(a), math.sin(a)
        m.tube([(3 * c, 3 * s, 9.4), (11 * c, 11 * s, 9.4)], [1.8, 1.5], "Logam", 12)
        m.ball((12.6 * c, 12.6 * s, 9.4), (3.2, 3.2, 2.8), "Cat_Merah", 16, 10)
    return m.build(0)


def moving_box(m, lo, hi, label=None):
    """Kardus pindahan: lakban, tutup yang agak menganga, dan tulisan spidol."""
    x0, y0, z0 = lo
    x1, y1, z1 = hi
    m.tint = rng.random() * 0.7
    m.box((x0, y0, z0), (x1, y1, z1 - 0.8), "Kardus")
    mid = (x0 + x1) / 2
    m.box((x0 - 0.3, y0 + 0.4, z1 - 0.8), (mid - 0.5, y1 - 0.4, z1), "Kardus", turn=(1, rng.uniform(-0.8, 0)), pivot=(x0, 0, z1 - 0.8))
    m.box((mid + 0.5, y0 + 0.4, z1 - 0.8), (x1 + 0.3, y1 - 0.4, z1), "Kardus", turn=(1, rng.uniform(0, 0.8)), pivot=(x1, 0, z1 - 0.8))
    m.tint = 0
    m.box((mid - 4, y0 - 0.4, z1 - 14), (mid + 4, y1 + 0.4, z1 + 0.3), "Lakban", skip=("z-",))
    if label is not None:
        w = min((x1 - x0) * 0.36, 34)
        rect = (0, 0.5, 1, 1) if label == 0 else (0, 0, 1, 0.5)
        z = z0 + (z1 - z0) * 0.42
        m.picture((mid, y1 + 0.3, z), (w, 0, 0), (0, 0, w / 3), (0, 1, 0), "Tulisan", rect)
        m.picture((mid, y0 - 0.3, z), (-w, 0, 0), (0, 0, w / 3), (0, -1, 0), "Tulisan", rect)


def kardus():
    """Lantai di atas lubang, penuh kardus pindahan. Runtuh saat rumah menyusut."""
    m = Model("SM_Kardus")
    for i in range(25):
        m.box((GAP0, Y0 + i * 20 + 0.2, -3.5), (GAP1, Y0 + i * 20 + 19.8, 0), "Papan")
    for x in (-60, 50, 160):
        m.box((x - 6, Y0, -16), (x + 6, Y1, -3.6), "Kayu")
    m.hull((GAP0, Y0, -14), (GAP1, Y1, 0))
    for i in range(5):
        y, wide = Y0 + i * 100, 58 + (i * 37) % 23
        x = 20 + (i * 53) % 31
        tall = 128 + (i * 41) % 34
        moving_box(m, (x - wide, y + 3, 0), (x + wide, y + 97, tall * 0.55), i % 2)
        moving_box(m, (x - wide * 0.86, y + 8, tall * 0.55 + 0.6), (x + wide * 0.8, y + 90, tall), (i + 1) % 2)
    m.hull((-60, Y0, 0), (100, Y1, 150))
    return m.build(0.8)


def kotak():
    """Tumpukan kardus dan barang pindahan di halaman."""
    m = Model("SM_Kotak")
    moving_box(m, (-62, -40, 0), (8, 34, 56), 1)
    moving_box(m, (16, -34, 0), (80, 38, 48), 0)
    moving_box(m, (-48, -32, 56.6), (6, 22, 100), 0)
    # Lampu duduk yang menyembul.
    m.lathe([(0, 48), (9, 48), (9, 51), (2, 53), (1.6, 78)], "Logam", 20, (46, 4, 0))
    m.lathe([(17, 76), (10, 100)], "Kain_Merah", 28, (46, 4, 0))
    m.lathe([(16.6, 76), (9.6, 100)], "Kain_Putih", 28, (46, 4, 0))
    m.hull((-62, -40, 0), (80, 38, 100))
    return m.build(0.8)


def papan_jual():
    m = Model("SM_PapanJual")
    # Tiangnya di belakang papan, supaya tulisannya utuh dari jalan.
    m.box((-13, -5, -30), (-3.2, 5, 165), "Kayu_Muda")
    m.box((-3, -62, 88), (3, 62, 150), "Kayu_Muda", turn=(0, 3))
    r = math.radians(3)
    for side in (1,):
        m.picture((side * 3.2, 0, 119), (0, -side * 57 * math.cos(r), -side * 57 * math.sin(r)), (0, -28 * math.sin(r), 28 * math.cos(r)), (side, 0, 0), "Papan_Jual")
    for y, z in ((-56, 94), (56, 94), (-56, 144), (56, 144)):
        m.ball((3.4, y, z + y * 0.052), (0.9, 2, 2), "Logam", 10, 6)
    m.hull((-13, -62, 0), (4, 62, 165))
    return m.build(0.8)


def kincir(name="SM_Kincir", lost=()):
    """Kincir air. Poros di sumbu X, tengahnya di titik asal. lost = nomor bilah yang hilang."""
    m = Model(name)
    m.tube([(-36, 0, 0), (36, 0, 0)], 4.2, "Logam", 20)
    m.lathe([(0, -26), (13, -26), (15, -23), (15, 23), (13, 26), (0, 26)], "Kayu", 24, axis=0)
    n = 10
    for side in (-1, 1):
        x = side * 22
        for i in range(20):
            a0, a1 = 2 * math.pi * i / 20 + 0.012, 2 * math.pi * (i + 1) / 20 - 0.012
            m.tint = rng.random()
            m.prism([(r * math.cos(a), r * math.sin(a)) for r, a in ((49, a0), (59, a0), (59.6, (a0 + a1) / 2), (59, a1), (49, a1))], 0, x - 2.6, x + 2.6, "Kayu_Muda")
        for i in range(n):
            a = 2 * math.pi * i / n
            m.tint = rng.random()
            m.beam((x, 13 * math.cos(a), 13 * math.sin(a)), (x, 50 * math.cos(a), 50 * math.sin(a)), 6, 3.4, "Kayu", (1, 0, 0))
            m.ball((x + side * 3, 54 * math.cos(a), 54 * math.sin(a)), (1.2, 1.8, 1.8), "Logam", 10, 6)
    for i in range(n):
        a = 2 * math.pi * i / n
        m.tint = rng.random()
        r0, r1 = 34, 66
        if i in lost:
            continue
        m.beam((0, r0 * math.cos(a), r0 * math.sin(a)), (0, r1 * math.cos(a - 0.12), r1 * math.sin(a - 0.12)), 41, 3, "Kayu_Muda", (0, -math.sin(a), math.cos(a)))
    return m.build(0.8)


def dudukan():
    m = Model("SM_Dudukan")
    for x in (-40, 32):
        m.box((x, -8, 0), (x + 8, 8, 72), "Kayu")
        for s in (-1, 1):
            m.beam((x + 4, s * 44, 8), (x + 4, s * 6, 60), 6, 6, "Kayu", (1, 0, 0))
        m.lathe([(9, -5), (9, 5)], "Logam", 24, (x + 4, 0, 62), 0)
    # Kolam batu.
    for side in range(4):
        length = 72 if side < 2 else 55
        a = -length
        while a < length - 4:
            w = min(rng.uniform(16, 28), length - a)
            p = a + w / 2
            m.tint = rng.random()
            size = (8, w / 2 - 0.4, 10) if side < 2 else (w / 2 - 0.4, 8, 10)
            m.blob(((-55, p, 8) if side == 0 else (55, p, 8) if side == 1 else (p, -72, 8) if side == 2 else (p, 72, 8)), size, "Batu", 3.4, 14, 8, 0.10)
            a += w
    m.tint = 0
    m.quad((0, 0, 3), (52, 0, 0), (0, 68, 0), (0, 0, 1), "Batu_Gelap")
    m.quad((0, 0, 8), (50, 0, 0), (0, 66, 0), (0, 0, 1), "M_Air")
    m.hull((-55, -66, 0), (55, 72, 130))
    return m.build(0.8)


def gerbang():
    """Satu daun gerbang. Engsel di titik asal, daunnya memanjang ke Y."""
    m = Model("SM_Gerbang")
    n = 8
    for i in range(n):
        y0, y1 = 3 + i * 20, 3 + i * 20 + 19.2
        arch = lambda y: 168 + 44 * (y / 163) ** 1.6
        m.tint = rng.random()
        m.prism([(y0, 6), (y1, 6), (y1, arch(y1)), (y0, arch(y0))], 0, -3, 3, "Cat_Hijau")
    m.tint = 0
    for z in (34, 142):
        m.box((-8, 1, z), (-3, 163, z + 15), "Kayu")
    m.beam((-5.5, 8, 48), (-5.5, 156, 143), 5, 13, "Kayu", (1, 0, 0))
    for z in (34, 142):
        m.prism([(-4, z + 3), (52, z + 5.5), (60, z + 7.5), (52, z + 9.5), (-4, z + 12)], 0, 3, 4.6, "Logam")
        m.prism([(-4, z + 3), (52, z + 5.5), (60, z + 7.5), (52, z + 9.5), (-4, z + 12)], 0, -9.4, -8, "Logam")
        for y in (8, 24, 40):
            for x in (-9.6, 4.8):
                m.ball((x, y, z + 7.5), (1, 1.7, 1.7), "Logam", 10, 6)
    m.hull((-9, 0, 0), (6, 163, 200))
    return m.build(0.8)


def tiang():
    """Dua tiang batu dan lengkung kayu berdaun di atas gerbang."""
    m = Model("SM_Tiang")
    for s in (-1, 1):
        for row in range(9):
            z = 14 + row * 27.4
            for k in range(2):
                m.tint = rng.random()
                off = 13 if row % 2 == k else -13
                size = (24, 12.4, 13.4) if row % 2 else (12.4, 24, 13.4)
                c = (0, s * 190 + off, z) if row % 2 else (off, s * 190, z)
                m.blob(c, size, "Batu", 4.6, 16, 8, 0.07)
        m.tint = 0
        m.box((-31, s * 190 - 31, 246), (31, s * 190 + 31, 258), "Batu")
        m.hull((-26, s * 190 - 26, 0), (26, s * 190 + 26, 258))
        m.lathe([(5, 258), (3, 264), (9, 268), (9, 270), (2, 296), (0, 300)], "Logam", 20, (0, s * 190, 0))
    arc = [np.array((0, 190 * math.cos(a), 262 + 96 * math.sin(a))) for a in np.linspace(0, math.pi, 25)]
    for x in (-14, 14):
        m.tube([p + (x, 0, 0) for p in arc], 4, "Kayu", 12)
    for p in arc[1:-1:2]:
        m.tube([p + (-17, 0, 0), p + (17, 0, 0)], 2.2, "Kayu", 8)
    vine = [p + (rng.normal(0, 7), rng.normal(0, 5), rng.normal(3, 4)) for p in arc]
    m.tube(vine, 1.8, "Kayu", 8)
    for i in range(330):
        p = arc[rng.integers(0, 25)] + np.array((rng.normal(0, 13), rng.normal(0, 13), rng.normal(5, 9)))
        leaf_cluster(m, p, rng.uniform(11, 19), 5)
        if i % 8 == 0:
            blossom(m, p + (0, 0, 9), rng.uniform(6, 9), ("Bunga_Merah", "Bunga_Putih")[i // 8 % 2])
    return m.build(0.8)


def pagar():
    m = Model("SM_Pagar")
    for i in range(12):
        y = -150 + i * 25 + 3
        h = 104 + rng.uniform(-3, 6)
        m.tint = rng.random()
        j = rng.normal(0, 0.4)
        m.prism([(y + j, 2), (y + 18 + j, 2), (y + 18 + j * 3, h), (y + 9 + j * 3, h + 13), (y + j * 3, h)], 0, -2.2, 2.2, "Cat_Putih")
        for z in (30, 82):
            m.ball((-2.4, y + 9, z + 5.5), (0.6, 1.1, 1.1), "Logam", 8, 6)
    m.tint = 0.4
    for z in (30, 82):
        m.box((2.2, -150, z), (6.8, 150, z + 11), "Cat_Putih")
    m.box((4, -156, -10), (14, -145, 124), "Kayu")
    m.lathe([(9, 124), (9, 127), (0, 134)], "Kayu", 4, (9, -150.5, 0))
    m.hull((-12, -150, 0), (12, 150, 220))
    return m.build(0.8)


GROUPS = {
    "daun": (daun_jendela,),
    "rumah": (rumah_luar, rumah_tutup, bingkai_ruang, lambda: kaca("SM_RumahJendela", False), lambda: kaca("SM_RumahJendelaDepan", True)),
    "dalam": (ruang, semua_kulit, balok, bufet, dapur),
    "benda": (lampu, saklar, toples, apel, kursi, kaleng, gagang, kardus, kotak, papan_jual, kincir, dudukan, gerbang, tiang, pagar),
}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    made = [f() for f in GROUPS[which]]
    out = lambda n: os.path.join(bentuk.OUT, f"pratinjau_{n}.png")
    if which == "rumah":
        bentuk.preview(out("rumah"), [], (900, 1500, 520), (0, 100, 150), 42)
    elif which == "dalam":
        for obj in bentuk.bpy.context.scene.objects:
            obj.hide_render = obj.type == "MESH" and obj.name.startswith("SM_Kulit")
        bentuk.bpy.data.objects["SM_Bufet"].location = (-3.4, 0, 0)
        bentuk.preview(out("dalam"), [], (60, 900, 330), (0, -100, 95), 30)
    else:
        x = 0
        for obj in made:
            wide = obj.dimensions.x
            obj.location = (x + wide / 2, 0, 0)
            x += wide + 0.6
        bentuk.preview(out("benda"), [], (x * 50, 1500, 420), (x * 50, 0, 90), 50, (1800, 600))
    print("SELESAI")
