"""Lereng longsor: tanahnya, bongkah jalan yang bergerak, akar tempat kait, dan kaitnya.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_lereng.py -- semua
Memakai cm dari LerengOrigin: X melintasi longsoran dari tepi jalan yang masih utuh, Y ke kanan ke arah lembah, Z terhadap jalan. PANJANG sama dengan FLerengSim::GetEnd().
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model, ramp
from buat_balai import kisi
from buat_halaman import noise
from buat_model import leaf_cluster

rng = np.random.default_rng(911)
TAU = 2 * math.pi
PANJANG = 13050.0
LUMPUR = -190.0


def lereng(x, y):
    """Bentuk besarnya. Sama dengan Hill() di RdtLereng.cpp."""
    left, right = np.maximum(-y - 330, 0), np.maximum(y - 330, 0)
    utuh = 1500 * (1 - np.exp(-left / 1500)) + 0.14 * left - 1500 * (1 - np.exp(-(right / 1300) ** 1.2)) + 0.10 * right
    left, right = np.maximum(-y - 130, 0), np.maximum(y - 130, 0)
    luka = LUMPUR + 1500 * (1 - np.exp(-left / 1500)) + 0.14 * left - 1500 * (1 - np.exp(-(right / 1300) ** 1.1)) + 0.10 * right
    s = ramp(0, 90, np.minimum(x, PANJANG - x))
    return utuh + (luka - utuh) * s, s


def tanah():
    m = Model("SM_TanahLereng")
    xs = np.unique(np.concatenate([np.arange(-7000, -1500, 500), np.arange(-1500, -120, 120), np.arange(-120, 241, 20), np.arange(240, PANJANG - 240, 105), np.arange(PANJANG - 240, PANJANG + 121, 20), np.arange(PANJANG + 120, PANJANG + 1600, 120), np.arange(PANJANG + 1600, PANJANG + 7400, 500)]).astype(float))
    ys = np.array([-9000, -6500, -4800, -3500, -2600, -2000, -1550, -1200, -950, -760, -610, -490, -400, -330, -265, -200, -140, -80, -20, 40, 100, 160, 220, 280, 345, 420, 520, 650, 820, 1040, 1320, 1700, 2200, 2900, 3900, 5400, 7500, 9500], float)
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    # Tepi lukanya bergerigi, bukan garis lurus.
    z, s = lereng(gx + 22 * noise(gx, gy, 130, 31), gy)
    jauh = ramp(200, 1100, np.abs(gy))
    gulir = 46 * noise(gx, gy, 340, 32) + 24 * noise(gx, gy, 120, 33)
    z = z + s * (0.35 + 0.65 * jauh) * gulir + (1 - s) * jauh * (90 * noise(gx, gy, 900, 34) + 26 * noise(gx, gy, 260, 35)) + 3 * noise(gx, gy, 70, 36)
    # Di dalam luka tanahnya telanjang, kecuali tambalan rumput yang ikut merosot. Lukanya menyempit ke puncak.
    tepi = np.minimum(gx, PANJANG - gx) - ramp(1500, 6000, -gy) * 1500 + 90 * noise(gx, gy, 300, 37)
    jalan = 285 - np.abs(gy) + 24 * noise(gx, gy, 190, 38)
    rumput = np.where(s > 0.5, 260 * noise(gx, gy, 420, 39) - 175, 60.0)
    wet = np.maximum(-tepi, rumput * 0.6)
    wet = np.where(tepi < 0, np.where(np.abs(gy) < 330, -jalan, np.maximum(wet, 20)), wet)
    kisi(m, xs, ys, z, wet, "Tanah_Gelap", "Rumput")
    for k in range(420):
        x, y = rng.uniform(80, PANJANG - 80), rng.normal(0, 1) * 900
        r = rng.uniform(9, 40) * (1.6 if rng.random() < 0.12 else 1)
        if abs(y) < 150:
            r = min(r, 24)
        h, _ = lereng(np.array(x), np.array(y))
        m.blob((x, y, float(h) + r * 0.25), (r * 1.25, r, r * 0.8), "Batu" if k % 3 else "Tanah", 2.6, 10, 6, 0.3)
    m.build(0)


def gumpal(name, seed, retak=False, batu=False, rumput=0.0, tebal=78):
    """Bongkah jalan sepanjang 200 dan selebar 270: atasnya datar, bawahnya mengerucut dan berakar. Titik asal di tengah permukaannya."""
    own = np.random.default_rng(seed)
    m = Model(name)
    n = 72
    a = np.linspace(0, TAU, n, endpoint=False)
    # Persegi bersudut tumpul yang tepinya sompal.
    c, d = np.cos(a), np.sin(a)
    base = (np.abs(c) ** 5 + np.abs(d) ** 5) ** (-1 / 5)
    chip = 1 + 0.045 * np.sin(a * 5 + seed) + 0.03 * np.sin(a * 11 + 2 * seed) + own.uniform(-0.03, 0.03, n)
    rx, ry = 100 * base, 135 * base
    top = [0.0, 0.16, 0.32, 0.48, 0.64, 0.78, 0.89, 0.96, 1.0]
    lines = [(own.uniform(0, TAU), own.uniform(-40, 40)) for _ in range(5)]

    def tinggi(x, y, t):
        z = 2.2 * math.sin(x / 23 + seed) * math.cos(y / 31) - 9 * max(0, t - 0.86) / 0.14
        if retak:
            for w, off in lines:
                jarak = abs(x * math.cos(w) + y * math.sin(w) - off + 9 * math.sin((x * math.sin(w) - y * math.cos(w)) / 17))
                z -= 12 * math.exp(-(jarak / 4.2) ** 2)
        return z

    def cincin(k, t):
        r = t * (chip[k % n] if t > 0.5 else 1)
        x, y = rx[k % n] * c[k % n] * r, ry[k % n] * d[k % n] * r
        return (x, y, tinggi(x, y, t))
    if retak:
        top = list(np.linspace(0, 1, 22))
    parts = {}

    def pakai(mat):
        if mat not in parts:
            parts[mat] = m.begin(kind="sheet", size=0)
            m.parts[parts[mat]]["halus"] = True
        return parts[mat]
    for i in range(len(top) - 1):
        for k in range(n):
            quad = [cincin(k, top[i]), cincin(k + 1, top[i]), cincin(k + 1, top[i + 1]), cincin(k, top[i + 1])]
            mid = np.mean(quad, 0)
            hijau = abs(mid[1]) + 16 * math.sin(mid[0] / 19 + seed) > 135 * (1 - rumput)
            mat = "Rumput" if hijau and rumput else "Tanah_Gelap" if retak and mid[2] < -5 else "Tanah"
            m.poly(quad, mat, pakai(mat))
    # Sisi dan bawahnya: berlapis, makin ke bawah makin kecil.
    side = m.begin(kind="sheet", size=0)
    m.parts[side]["halus"] = True
    levels = [(1.0, 0.0), (1.02, -14), (0.95, -30), (0.97, -44), (0.78, -tebal * 0.8), (0.45, -tebal), (0.0, -tebal * 1.06)]
    bumps = own.uniform(-0.06, 0.06, (len(levels), n))

    def dinding(i, k):
        s, z = levels[i]
        r = s * chip[k % n] * (1 + (bumps[i, k % n] if 0 < i < len(levels) - 1 else 0))
        x, y = rx[k % n] * c[k % n] * r, ry[k % n] * d[k % n] * r
        return (x, y, tinggi(x, y, 1.0) if i == 0 else z)
    for i in range(len(levels) - 1):
        for k in range(n):
            m.poly([dinding(i, k), dinding(i, k + 1), dinding(i + 1, k + 1), dinding(i + 1, k)], "Tanah_Gelap", side)
    for k in range(11):
        w = own.uniform(0, TAU)
        r = own.uniform(8, 19)
        q = int(w / TAU * n) % n
        m.blob((rx[q] * c[q] * 0.95, ry[q] * d[q] * 0.95, own.uniform(-46, -14)), (r, r * 1.1, r * 0.8), "Batu", 2.8, 12, 7, 0.22)
    if batu:
        # Yang diam duduk di atas batu besar.
        m.blob((-20, 14, -120), (104, 118, 92), "Batu", 3.0, 26, 16, 0.10)
        m.blob((62, -70, -104), (66, 60, 70), "Batu", 3.0, 18, 12, 0.14)
    for k in range(9):
        w = own.uniform(0, TAU)
        q = int(w / TAU * n) % n
        p = np.array((rx[q] * c[q] * 0.9, ry[q] * d[q] * 0.9, -22.0))
        out = np.array((c[q], d[q], 0))
        long = own.uniform(30, 74)
        m.tube([p, p + out * 14 + (0, 0, -long * 0.3), p + out * 16 + (own.uniform(-8, 8), own.uniform(-8, 8), -long)], [2.6, 1.9, 0.5], "Kulit_Kayu", 6)
    m.build(0)


def batang():
    """Batang pohon rebah sepanjang 200 di sumbu X, berputar di porosnya."""
    own = np.random.default_rng(5)
    m = Model("SM_BatangGuling")
    part = m.begin(kind="sheet", size=0)
    m.parts[part]["halus"] = True
    n, xs = 40, np.linspace(-100, 100, 46)

    def r(x, a):
        return 46 + 2.2 * math.sin(a * 9 + 0.9 * math.sin(x / 26)) + 1.6 * math.sin(a * 17 - x / 40) + 3 * math.sin(x / 41 + 2 * a)

    def at(i, k):
        a = TAU * (k % n) / n
        q = r(xs[i], a)
        return (xs[i], q * math.cos(a), q * math.sin(a))
    for i in range(len(xs) - 1):
        for k in range(n):
            m.poly([at(i, k), at(i, k + 1), at(i + 1, k + 1), at(i + 1, k)][::-1], "Kulit_Kayu", part)
    for i, s in ((0, -1), (len(xs) - 1, 1)):
        ring = [at(i, k) for k in range(n)]
        m.poly(ring if s < 0 else ring[::-1], "Kayu_Muda")
    for k in range(6):
        x, a = own.uniform(-80, 80), TAU * k / 6 + own.uniform(-0.3, 0.3)
        out = np.array((own.uniform(-0.3, 0.3), math.cos(a), math.sin(a)))
        p = np.array((x, 0, 0)) + out * 38
        m.tube([p, p + out * 16, p + out * own.uniform(24, 34) + (own.uniform(-6, 6), 0, 0)], [7, 5, 3.4], "Kulit_Kayu", 9)
    for k in range(5):
        x, a = own.uniform(-90, 90), own.uniform(0, TAU)
        m.blob((x, 45 * math.cos(a), 45 * math.sin(a)), (17, 12, 12), "Lumut", 2.4, 12, 7, 0.2)
    m.build(0)


def akar(name, hidup):
    """Tunggul yang akarnya melengkung keluar dari tanah. Titik asal di lengkung tempat kaitnya menancap. Yang hidup masih berdaun, yang kering pucat dan patah."""
    own = np.random.default_rng(8 if hidup else 9)
    m = Model(name)
    kulit = "Kulit_Kayu" if hidup else "Karung"

    def lengkung(pts, r0, r1, n=12, sides=10):
        pts = np.array(pts, float)
        t, u = np.linspace(0, 1, len(pts)), np.linspace(0, 1, n)
        path = np.stack([np.interp(u, t, pts[:, k]) for k in range(3)], 1)
        for _ in range(3):
            path[1:-1] = (path[:-2] + 2 * path[1:-1] + path[2:]) / 4
        m.tube(list(path), list((r0 + (r1 - r0) * u) * (1 + own.uniform(-0.09, 0.09, n))), kulit, sides)
        return path
    # Lengkung utamanya, setinggi titik asal, dengan kaki di kiri dan kanannya.
    lengkung([(-86, 10, -170), (-62, 4, -60), (-20, 0, -4), (20, 0, 0), (62, -6, -52), (92, -10, -170)], 17 if hidup else 11, 13 if hidup else 8, 18, 12)
    lengkung([(30, 6, -190), (26, 10, -90), (8, 24, 10), (-14, 40, 96)], 30 if hidup else 20, 19 if hidup else 9, 14, 14)
    for k in range(5):
        a = TAU * k / 5 + 0.5
        lengkung([(22, 10, -120), (22 + 50 * math.cos(a), 10 + 50 * math.sin(a), -140), (22 + 100 * math.cos(a), 10 + 96 * math.sin(a), -200)], 12, 3, 9, 8)
    if hidup:
        for k in range(30):
            p = np.array((-10, 34, 70)) + own.normal(0, 1, 3) * (26, 22, 26)
            tip = p + np.array((own.uniform(-1, 1), own.uniform(-1, 1), own.uniform(0.2, 1.2))) * 40
            m.tube([(-10, 36, 78), tuple((np.array((-10, 36, 78)) + tip) / 2 + (0, 0, 6)), tuple(tip)], [3, 2, 1], kulit, 6)
            leaf_cluster(m, tuple(tip), own.uniform(16, 26), 12, "Daun" if k % 2 else "Daun_Terang")
        for x in (-46, 0, 44):
            leaf_cluster(m, (x, 2, 12 - abs(x) * 0.4), 13, 7, "Daun_Terang")
    else:
        for k in range(4):
            a = own.uniform(0, TAU)
            m.tube([(-14, 40, 92), (-14 + 18 * math.cos(a), 40 + 18 * math.sin(a), 112), (-14 + 30 * math.cos(a), 40 + 30 * math.sin(a), 106 + own.uniform(0, 30))], [4, 2.6, 0.7], kulit, 7)
    m.build(0)


def kait():
    """Kait besi Kakek, ukuran sungguhan untuk Kirana: gagang payung yang bengkok, talinya diikat di lubangnya. Titik asal di simpulnya, menggantung ke -Z."""
    m = Model("SM_KaitPayung")
    m.tube([(0, 0, 2), (0, 0, -40)], [2.2, 2.0], "Besi", 14)
    hook = [(0, 14 - 14 * math.cos(t), -40 - 15 * math.sin(t)) for t in np.linspace(0, math.pi * 1.12, 16)]
    m.tube(hook, list(np.linspace(2.0, 1.5, 15)) + [0.4], "Besi", 14)
    m.lathe([(0, 3.4), (3.6, 2.2), (4.0, -1), (3.2, -9), (2.4, -12)], "Kayu", 18)
    for k in range(5):
        m.tube([(3.5 * math.cos(a), 3.5 * math.sin(a), -4 - 1.7 * k) for a in np.linspace(0, TAU, 17)], 0.9, "Rafia", 6)
    m.build(0)


def batu():
    m = Model("SM_BatuGelinding")
    m.blob((0, 0, 0), (54, 50, 51), "Batu", 2.5, 40, 26, 0.05)
    for k in range(5):
        a = rng.normal(0, 1, 3)
        a /= np.linalg.norm(a)
        m.blob(tuple(a * 42), (17, 15, 12), "Tanah_Gelap" if k % 2 else "Lumut", 2.4, 12, 8, 0.2)
    m.build(0)


MADE = {"tanah": tanah, "batang": batang, "kait": kait, "batu": batu,
        "gumpal": lambda: (gumpal("SM_Bongkah_Diam", 3, batu=True, rumput=0.42, tebal=96), gumpal("SM_Bongkah_Lunak", 11, rumput=0.24), gumpal("SM_Bongkah_Retak", 21, retak=True, tebal=58)),
        "akar": lambda: (akar("SM_AkarHidup", True), akar("SM_AkarKering", False))}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
