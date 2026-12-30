"""Tangga Air: tiga bak batu bertingkat bekas Kakek, pintu papannya, engkolnya, dan rakit gedebok pisang.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_bak.py -- semua
Dalam cm dari titik nol tempatnya, X ke arah kampung. Samakan ukurannya dengan RdtBakRules.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model, ramp
from buat_balai import bambu, kisi

rng = np.random.default_rng(415)
TAU = 2 * math.pi
AWAL, PANJANG, NAIK, LEBAR = 500.0, 460.0, 150.0, 150.0
PINTU = [AWAL + PANJANG * k for k in range(4)]
TEPI = [30.0, 180.0, 330.0, 480.0]


def tepi(x):
    """Tinggi tanah di samping bak."""
    return TEPI[0] if x < PINTU[0] else TEPI[1] if x < PINTU[1] else TEPI[2] if x < PINTU[2] else TEPI[3]


def dasar(x):
    """Tinggi dasar airnya."""
    return -70.0 if x < PINTU[1] else 80.0 if x < PINTU[2] else 230.0 if x < PINTU[3] else 380.0


def tanah():
    m = Model("SM_TanahBak")
    near = np.arange(-300, 4300, 46)
    near = near[[min(abs(x - g) for g in PINTU) > 26 for x in near]]
    xs = np.unique(np.concatenate([[-9000, -6000, -4000, -2600, -1700, -1100, -700, -480], near, [g + d for g in PINTU for d in (-22, -9, 9, 22)], [20, 60, 100], [4500, 4900, 5800, 7200, 9500, 13000]]).astype(float))
    half = np.array([0, 60, 120, 187, 197, 230, 270, 310, 350, 390, 430, 480, 540, 610, 700, 820, 980, 1200, 1500, 1900, 2500, 3400, 4800, 7000, 10000], float)
    ys = np.concatenate([-half[:0:-1], half])
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    left, right = np.maximum(-gy - 430, 0), np.maximum(gy - 430, 0)
    out = left + right
    # Undakannya terus ke samping jadi teras sawah, makin jauh makin berkelok.
    sway = (150 * np.sin(gy / 520 + 0.7) + 70 * np.sin(gy / 190)) * ramp(60, 900, out)
    bank = np.full_like(gx, TEPI[0])
    for k, g in enumerate(PINTU[:3]):
        bank = bank + (TEPI[k + 1] - TEPI[k]) * np.clip((gx - sway - g + 9) / 18, 0, 1)
    bank = bank + 0.05 * np.maximum(gx - 3700, 0) - 0.10 * np.maximum(-gx - 300, 0)
    z = bank + 1500 * (1 - np.exp(-(left / 2300) ** 1.25)) - 1100 * (1 - np.exp(-(right / 2100) ** 1.35))
    z = z + (46 * np.sin(gx / 640 + gy / 810) + 24 * np.sin(gx / 260 - gy / 390)) * ramp(300, 1600, out) + 2.4 * np.sin(gx / 71) * np.cos(gy / 64)
    bed = np.vectorize(dasar)(gx)
    trench = (np.abs(gy) < 190) & (gx > 40) & (gx < 3300)
    z = np.where(trench, bed + 6 * np.sin(gx / 37 + gy / 29), z)
    # Jalan setapaknya di kedua tepi, tanah basah yang gundul.
    path = np.abs(np.abs(gy) - 285 - 22 * np.sin(gx / 210)) - 74 + 20 * np.sin(gx / 88 + gy / 60)
    start = np.hypot((gx + 40) / 1.3, gy / 1.2) - 330 + 34 * np.sin(gx / 90 + gy / 70)
    last = np.hypot((gx - 3440) / 0.75, gy / 1.75) - 185 + 22 * np.sin(gx / 60 + gy / 80)
    # Sesudah saluran kedua tepinya bertemu jadi satu jalan yang berkelok.
    path = np.where(gx > 3330, np.abs(gy - 260 * np.sin((gx - 3400) / 760)) - 104 + 18 * np.sin(gx / 88 + gy / 60), path)
    wet = np.minimum(np.minimum(path, start), last)
    wet = np.where(trench, -50, wet)
    kisi(m, xs, ys, z, wet, "Tanah", "Rumput")
    m.build(0)


def batu(m, x, y, z, rx, ry, rz, mat="Batu", jitter=0.07):
    m.blob((x, y, z), (rx, ry, rz), mat, 4.6, 12, 6, jitter)


def dinding_x(m, x0, x1, y, z0, z1, face):
    """Susunan batu kali di sepanjang X. face = arah mukanya."""
    z = z0
    row = 0
    while z < z1 - 8:
        high = min(rng.uniform(26, 34), z1 - z)
        x = x0 - (rng.uniform(4, 26) if row % 2 else 0)
        while x < x1 - 6:
            wide = min(rng.uniform(40, 68), x1 - x + 4)
            if x1 - x - wide < 16:
                wide = x1 - x
            batu(m, x + wide / 2, y - face * rng.uniform(8, 13), z + high / 2, wide / 2 - 0.6, 19, high / 2 - 0.4, "Batu_Gelap" if z < z0 + 78 else "Batu")
            x += wide
        z += high
        row += 1


def dinding_y(m, x, y0, y1, z0, z1):
    """Susunan batu melintang, mukanya ke -X."""
    z, row = z0, 0
    while z < z1 - 8:
        high = min(rng.uniform(26, 34), z1 - z)
        y = y0 - (rng.uniform(4, 26) if row % 2 else 0)
        while y < y1 - 6:
            wide = min(rng.uniform(40, 66), y1 - y + 4)
            if y1 - y - wide < 16:
                wide = y1 - y
            batu(m, x + rng.uniform(8, 13), y + wide / 2, z + high / 2, 19, wide / 2 - 0.6, high / 2 - 0.4)
            y += wide
        z += high
        row += 1


def bak():
    """Semua pasangan batunya: dinding bak, bibirnya, ambang tiap pintu, dan muka tiap undakan."""
    m = Model("SM_BatuBak")
    ruas = [(60, PINTU[0]), (PINTU[0], PINTU[1]), (PINTU[1], PINTU[2]), (PINTU[2], PINTU[3]), (PINTU[3], 3300)]
    for a, b in ruas:
        lo, hi = dasar(a + 5) + 2, tepi(a + 5)
        for s in (-1, 1):
            dinding_x(m, a, b, s * (LEBAR + 3), lo, hi - 7, -s)
            x = a
            while x < b - 4:
                wide = min(rng.uniform(52, 84), b - x)
                if b - x - wide < 24:
                    wide = b - x
                batu(m, x + wide / 2, s * (LEBAR + 21 + rng.uniform(-2, 2)), hi - 2 + rng.uniform(-1, 1), wide / 2 - 0.8, 25, 9, "Batu", 0.04)
                x += wide
            # Garis lumut setinggi air waktu baknya penuh.
            x = a + 8
            top = hi - 30
            while x < b - 20 and hi - lo > 120:
                w = rng.uniform(16, 44)
                m.blob((x + w / 2, s * (LEBAR + 1.5), top - rng.uniform(2, 14)), (w / 2, 3.4, rng.uniform(5, 13)), "Daun_Gelap", 2.4, 10, 6, 0.5)
                x += w + rng.uniform(-4, 9)
    for y in np.linspace(-150, 150, 6):
        batu(m, 46, y, 22, 24, 31, 12, "Batu", 0.04)
        batu(m, 62, y, -14, 16, 32, 26, "Batu_Gelap", 0.06)
        batu(m, 2620, y, 424, 34, 31, 14, "Batu_Gelap", 0.08)
    # Hulu salurannya: dinding batu tempat airnya keluar dari bawah tanah.
    dinding_y(m, 3292, -LEBAR - 40, LEBAR + 40, 382, 476)
    for y in np.linspace(-150, 150, 6):
        batu(m, 3308, y, 478, 26, 31, 9, "Batu", 0.04)
    for k, g in enumerate(PINTU):
        lo = dasar(g - 5) + 2
        if k:
            dinding_y(m, g, -LEBAR, LEBAR, lo, NAIK * k - 40)
            for y in np.linspace(-122, 122, 5):
                batu(m, g + 14, y, NAIK * k - 43, 26, 30, 6, "Batu", 0.03)
        if k < 3:
            for s in (-1, 1):
                a, b = sorted((s * 190, s * 440))
                dinding_y(m, g - 12, a, b, tepi(g - 20) - 6, tepi(g + 20) - 2)
    m.build(0)


def loncat():
    """Batu undakan: dua kali lompat sampai ke tepi atas. Titik asal di tanah."""
    m = Model("SM_BatuLoncat")
    batu(m, 0, 0, 24, 46, 52, 27, "Batu", 0.09)
    batu(m, 3, 2, 60, 41, 46, 16, "Batu", 0.07)
    m.blob((-30, -34, 74), (15, 11, 3), "Daun_Gelap", 2.4, 12, 6, 0.5)
    m.build(0)


def pintu():
    # Gawangan: dua tiang di tepi atas dan palang tempat dua kerek pintunya. Titik asal di ambang, tengah pintu. Tepi atasnya 190 cm di atas ambang.
    # Tiangnya di luar titian, jadi Damar bisa menyeberang lewat atas pintu yang tertutup tanpa menembusnya.
    m = Model("SM_KusenBak")
    for s in (-1, 1):
        m.beam((0, s * 226, 158), (0, s * 218, 418), 15, 15, "Kulit_Kayu", (1, 0, 0))
        m.beam((0, s * 221, 330), (0, s * 168, 404), 8, 8, "Kayu", (1, 0, 0))
        for x in (-20, 20):
            m.beam((x, s * 222, 184), (0, s * 221, 262), 8, 8, "Kayu", (0, 1, 0))
        m.tube([(9.5 * math.cos(a), s * 218 + 10 * math.sin(a), 398 + a * 0.6) for a in np.linspace(0, TAU * 4, 60)], 1.3, "Rotan", 6)
        # Alur papannya di dinding bak.
        for x in (-13, 13):
            m.box((x - 4, s * 148 - 5, -40), (x + 4, s * 148 + 5, 178), "Kayu", grain=2)
    m.beam((0, -246, 414), (0, 246, 414), 16, 19, "Kulit_Kayu", (0, 0, 1))
    for y in (-70, 70):
        m.lathe([(0, -4), (11, -4), (12, -3), (8, -1), (8, 1), (12, 3), (11, 4), (0, 4)], "Kayu", 24, (0, y, 392), 0)
        for x in (-6, 6):
            m.beam((x, y, 389), (x, y, 408), 2, 5, "Besi", (1, 0, 0))
    m.build(0)
    # Daun pintu: papan melintang, dan titian di atasnya. Titik asal di ambang; puncaknya 190 cm, rata dengan tepi bak.
    m = Model("SM_DaunBak")
    z = -36.0
    k = 0
    while z < 176:
        h = min(rng.uniform(24, 31), 178 - z)
        m.box((-5 + 0.6 * (k % 2), -154, z), (5 + 0.6 * (k % 2), 154, z + h - 1.0), "Papan" if k % 3 else "Kayu", grain=1)
        z += h
        k += 1
    for y in (-96, 0, 96):
        m.box((-12, y - 8, -34), (-5, y + 8, 176), "Kayu", grain=2)
        for h in np.arange(-20, 170, 38):
            m.ball((-12.4, y, h), (1.5, 2.2, 2.2), "Besi", 10, 6)
    for k, y in enumerate(np.linspace(-138, 138, 10)):
        m.box((-27 + rng.uniform(-1.5, 1.5), y - 14.6, 180), (27 + rng.uniform(-1.5, 1.5), y + 14.6, 188 + rng.uniform(-0.5, 0.5)), "Papan", grain=0)
    for x in (-16, 16):
        m.box((x - 4, -152, 174), (x + 4, 152, 180), "Kayu", grain=1)
    for y in (-70, 70):
        m.tube([(8 * math.cos(a), y, 194 + 8 * math.sin(a)) for a in np.linspace(0, TAU, 17)], 1.6, "Besi", 8)
    m.build(0)


def engkol():
    """Tiang engkol di tepi bak. Titik asal di tanah, porosnya di 104 cm sepanjang Y, dan pemutarnya berdiri di -X."""
    m = Model("SM_EngkolBak")
    for s in (-1, 1):
        m.beam((-20, s * 30, -14), (0, s * 30, 116), 10, 9, "Kulit_Kayu", (0, 1, 0))
        m.beam((22, s * 30, -14), (2, s * 30, 116), 10, 9, "Kulit_Kayu", (0, 1, 0))
        m.box((-15, s * 30 - 5, 40), (15, s * 30 + 5, 47), "Kayu")
        m.tube([(9 * math.cos(a), s * 30 + 7 * math.sin(a), 106 + a * 0.5) for a in np.linspace(0, TAU * 3, 40)], 1.3, "Rotan", 6)
    m.box((-26, -38, -6), (28, 38, 3), "Batu", grain=1)
    m.build(0)
    # Gulungannya. Titik asal di poros, gagangnya di kedua ujung.
    m = Model("SM_EngkolBakRoda")
    m.lathe([(0, -46), (3.4, -46), (3.4, -24), (9.5, -23), (9.5, 23), (3.4, 24), (3.4, 46), (0, 46)], "Kayu", 22, (0, 0, 0), 1)
    m.tube([(10.6 * math.cos(a), -17 + a * 0.74, 10.6 * math.sin(a)) for a in np.linspace(0, TAU * 7, 120)], 1.3, "Rotan", 6)
    for s in (-1, 1):
        m.lathe([(0, s * 24 - 2), (17, s * 24 - 2), (17, s * 24 + 2), (0, s * 24 + 2)] if s > 0 else [(0, -26), (17, -26), (17, -22), (0, -22)], "Kayu_Muda", 24, (0, 0, 0), 1)
        for k in range(14):
            a = TAU * k / 14
            m.box((15, s * 24 - 1.8, -2.1), (20.5, s * 24 + 1.8, 2.1), "Kayu", turn=(1, math.degrees(a)), pivot=(0, s * 24, 0), grain=0)
    m.beam((0, -43, 0), (0, -43, 22), 5, 6, "Kayu", (0, 1, 0))
    m.tube([(0, -43, 20), (0, -58, 20), (0, -76, 20)], 2.6, "Kayu_Muda", 12)
    m.build(0)


def rakit():
    """Rakit gedebok pisang. Titik asal di tengah, permukaan air di nol."""
    m = Model("SM_RakitGedebok")
    for k in range(7):
        y = -51 + k * 17
        r = 8.6 + 0.8 * math.sin(k * 2.1)
        a, b = -68 + rng.uniform(-6, 6), 68 + rng.uniform(-6, 6)
        pts = [(a + (b - a) * t, y + 0.8 * math.sin(t * 7 + k), 0.9 * math.sin(t * 5 + 2 * k)) for t in np.linspace(0, 1, 14)]
        m.tube(pts, [r * (1.06 - 0.1 * t) for t in np.linspace(0, 1, 14)], "Batang_Pisang", 18)
        for x, s in ((a, -1), (b, 1)):
            # Penampang gedeboknya berlapis seperti bawang.
            for q in (0.98, 0.7, 0.42):
                m.lathe([(0, 0.4 * s), (r * q, 0.4 * s), (r * q, (1.6 + (1 - q) * 3) * s), (0, (1.6 + (1 - q) * 3) * s)] if s > 0 else [(0, -(1.6 + (1 - q) * 3)), (r * q, -(1.6 + (1 - q) * 3)), (r * q, -0.4), (0, -0.4)], ("Gedebok_Muda", "Batang_Pisang", "Gedebok_Muda")[int(q * 3) % 3], 18, (x, y, 0), 0)
    for x in (-46, 0, 46):
        bambu(m, (x, -64, 9.8), (x, 64, 9.8), 3.0)
        for k in range(7):
            y = -51 + k * 17
            m.tube([(x + 4.6 * math.cos(a), y, 4.5 + 9.4 * math.sin(a)) for a in np.linspace(0, TAU, 17)], 0.8, "Rotan", 6)
    for s in (-1, 1):
        bambu(m, (-60, s * 44, 14.4), (60, s * 44, 14.4), 2.6)
    # Gelang tali di haluannya.
    m.tube([(66 + 6 * math.cos(a), 6 * math.sin(a), 15) for a in np.linspace(0, TAU, 21)], 1.7, "Rotan", 8)
    m.build(0)


def jembatan():
    """Jembatan bambu rendah melintang di saluran atas. Titik asal di tengah, sisi bawahnya di nol."""
    m = Model("SM_JembatanRendah")
    for x in (-24, 24):
        bambu(m, (x, -238, 5), (x, 238, 5), 5.4)
    for k in range(30):
        y = -222 + k * 15.3
        bambu(m, (-34 + rng.uniform(-3, 3), y, 13.4), (34 + rng.uniform(-3, 3), y + rng.uniform(-1.4, 1.4), 13.4), 3.6)
    for s in (-1, 1):
        for y in (-205, 205):
            bambu(m, (s * 33, y, -30), (s * 33, y, 88), 3.6)
        m.tube([(s * 33, -205 + 410 * t, 80 - 15 * math.sin(math.pi * t)) for t in np.linspace(0, 1, 22)], 1.5, "Rotan", 8)
    # Kain merah penanda, supaya orang yang lewat naik rakit menunduk.
    for k in range(5):
        y = -80 + k * 40
        rows = [[(-39, y - 9 + 18 * j / 4 + 0.6 * i, 3 - 6 * i + 1.2 * math.sin(j * 2 + i)) for j in range(5)] for i in range(5)]
        m.sheet(rows, ("Kain_Merah", "Kain_Putih")[k % 2])
    m.build(0)


def air():
    """Permukaan airnya. Tiap bak satu lembar yang naik turun, kolam bawah dan saluran atas diam."""
    def lembar(name, x0, x1, half, step=46):
        w = Model(name)
        part = w.begin(kind="sheet", size=0)
        xs, ys = np.linspace(x0, x1, max(2, int((x1 - x0) / step)) + 1), np.linspace(-half, half, 8)
        for a, b in zip(xs, xs[1:]):
            for c, d in zip(ys, ys[1:]):
                w.poly([(a, c, 0), (a, d, 0), (b, d, 0), (b, c, 0)], "M_Air", part)
        w.build(0)
    lembar("SM_AirSungaiBak", 0, PANJANG, LEBAR + 6)
    lembar("SM_AirSungaiBakBawah", 40, PINTU[0], LEBAR + 6)
    lembar("SM_AirSungaiBakAtas", PINTU[3], 3300, LEBAR + 6)
    # Air terjunnya lewat ambang: melengkung ke bawah, lebarnya mengikuti pintu. Titik asal di bibir ambang, tinggi satu satuan 100 cm.
    w = Model("SM_AirSungaiBakJatuh")
    part = w.begin(kind="sheet", size=0)
    n = 14
    prof = [(20 - 14 * min(1, t * 4) - 34 * t ** 0.75, 4 - 104 * t ** 1.7) for t in np.linspace(0, 1, n)]
    ys = np.linspace(-138, 138, 15)
    for (a, h), (b, l) in zip(prof, prof[1:]):
        for c, d in zip(ys, ys[1:]):
            w.poly([(b, c, l), (b, d, l), (a, d, h), (a, c, h)], "M_Air", part)
    w.build(0)


def perkakas():
    # Gayung batok kelapa bergagang bambu. Titik asal di gagang.
    m = Model("SM_GayungBatok")
    m.lathe([(0, -9), (5, -8.4), (8.6, -5.4), (10, 0), (9.2, 0.3), (7.8, -5), (4.6, -7.6), (0, -8.2)], "Kulit_Kayu", 26, (27, 0, 0), 2)
    bambu(m, (-9, 0, -1.6), (19, 0, -1.6), 1.6)
    m.build(0)
    # Lubang pintu kucing di dinding belakang dapur. Titik asal di lantai, menghadap +Y.
    m = Model("SM_LubangKucing")
    m.box((-19, 0, 3), (19, 1.2, 43), "Hitam", skip=("y-",), grain=2)
    for lo, hi in (((-24, 0, 0), (-18, 5, 47)), ((18, 0, 0), (24, 5, 47)), ((-26, 0, 43), (26, 6, 50)), ((-24, 0, 0), (24, 6, 4))):
        m.box(lo, hi, "Cat_Hijau")
    m.build(0)


MADE = {"tanah": tanah, "bak": bak, "loncat": loncat, "pintu": pintu, "engkol": engkol, "rakit": rakit, "jembatan": jembatan, "air": air, "perkakas": perkakas}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
