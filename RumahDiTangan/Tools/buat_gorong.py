"""Gorong-gorong kampung: pipa beton berlumpur, celah batu, sumbat akar, dan lorong rumah yang ikut berguling.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_gorong.py -- semua
Pipa memakai cm dari sumbu pipanya, X ke arah jalan keluar. Lorong memakai cm rumah dari sumbunya, sisi 0 lantai, 1 dinding kanan, 2 langit-langit, 3 dinding kiri. Samakan ukurannya dengan RdtPipeRules.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model

rng = np.random.default_rng(77)
TAU = 2 * math.pi
RUAS, R, LUMPUR = 400.0, 84.0, -42.0
H, L = 190.0, 400.0
KACA = (-215.0, 60.0, 250.0, 40.0)


def muka(m, pts, normal, mat, part):
    """Bidang yang menghadap ke normal."""
    a, b, c = (np.array(p, float) for p in pts[:3])
    if np.dot(np.cross(b - a, c - b), normal) > 0:
        pts = pts[::-1]
    m.poly([tuple(p) for p in pts], mat, part)


def dinding(m, lubang):
    """Kulit dalam pipa: beton bergelombang, sambungan tiap 200 cm, lumut di atas garis lumpurnya."""
    nx, na = 40, 44
    parts = {}
    for mat in ("Plester", "Batu_Gelap"):
        parts[mat] = m.begin(kind="sheet", size=0)
        m.parts[parts[mat]]["halus"] = True

    def titik(i, k):
        x, a = RUAS * i / nx, TAU * k / na
        u = x / RUAS * TAU
        r = R + 0.9 * math.sin(3 * u + 2 * a) + 0.7 * math.sin(5 * a - 2 * u) + 0.5 * math.sin(9 * a + 4 * u)
        near = min(abs(x - s) for s in (0, 200, 400))
        r += -3.2 if 9 < near < 13 else (2.6 if near < 9 else 0)
        return (x, r * math.cos(a), r * math.sin(a))
    for i in range(nx):
        for k in range(na):
            p = [titik(i, k), titik(i + 1, k), titik(i + 1, k + 1), titik(i, k + 1)]
            c = np.mean(p, 0)
            if c[2] < LUMPUR - 14 or (lubang and 160 < c[0] < 240 and c[2] > 0 and abs(c[1]) < 40):
                continue
            mat = "Batu_Gelap" if c[2] < LUMPUR + 25 else "Plester"
            muka(m, p, (0, -c[1], -c[2]), mat, parts[mat])


def dasar(m):
    """Lumpur kering di kedua tepi, dan aliran kecil di tengahnya."""
    nx, ny = 40, 26
    tanah = m.begin(kind="sheet", size=0)
    m.parts[tanah]["halus"] = True
    wide = 76.0

    def titik(i, j):
        x, y = RUAS * i / nx, -wide + 2 * wide * j / ny
        u = x / RUAS * TAU
        mid = 7 * math.sin(u) + 3 * math.sin(2 * u + 1)
        z = LUMPUR - 6.5 * math.exp(-((y - mid) / 15) ** 2) + 0.06 * abs(y) + 0.9 * math.sin(4 * u + y * 0.13) + 0.6 * math.sin(7 * u - y * 0.21)
        return (x, y, z)
    for i in range(nx):
        for j in range(ny):
            muka(m, [titik(i, j), titik(i + 1, j), titik(i + 1, j + 1), titik(i, j + 1)], (0, 0, 1), "Tanah_Gelap", tanah)


def gorong(name="SM_Gorong", lubang=False):
    m = Model(name)
    dinding(m, lubang)
    dasar(m)
    # Akar rambut yang tembus lewat sambungan, dan pecahan beton di lumpurnya.
    for s in (0, 200):
        for _ in range(7):
            a = rng.choice((rng.uniform(0.12, 0.36), rng.uniform(0.64, 0.88))) * math.pi
            y, z = (R - 2) * math.cos(a), (R - 2) * math.sin(a)
            long, bend = rng.uniform(9, 26), rng.uniform(0, TAU)
            pts = [(s + 4 + 2.4 * math.sin(bend + 0.9 * t), y * (1 - 0.012 * t) + 1.6 * math.sin(bend + 1.3 * t), z - long * t / 9) for t in range(10)]
            m.tube(pts, [0.9 * (1 - t / 10.5) for t in range(10)], "Kulit_Kayu", 6)
    for _ in range(9):
        side = rng.choice((-1, 1))
        m.tint = rng.random()
        m.blob((rng.uniform(20, 380), side * rng.uniform(42, 66), LUMPUR + 2), tuple(rng.uniform(3, 8, 3)), "Batu", 3.0, 9, 6, 0.3)
    m.tint = 0
    if lubang:
        # Lubang kontrol: sumur bata pendek dengan anak tangga besi dan jeruji di atasnya.
        for k in range(16):
            a, b = TAU * k / 16, TAU * (k + 1) / 16
            for i in range(9):
                z0, z1 = 66 + i * 14.0, 66 + (i + 1) * 14.0 - 1.2
                m.tint = rng.random()
                part = m.begin(kind="sheet", size=0)
                r = 40 + rng.uniform(-0.8, 0.8)
                muka(m, [(200 + r * math.cos(a), r * math.sin(a), z0), (200 + r * math.cos(b), r * math.sin(b), z0), (200 + r * math.cos(b), r * math.sin(b), z1), (200 + r * math.cos(a), r * math.sin(a), z1)],
                     (-math.cos(a), -math.sin(a), 0), "Bata", part)
        m.tint = 0
        for i in range(4):
            z = 84 + i * 26
            m.tube([(236, -13, z), (227, -13, z), (227, 13, z), (236, 13, z)], 1.4, "Besi", 7)
        for y in range(-32, 33, 16):
            m.tube([(200 - math.sqrt(40 ** 2 - y * y), y, 190), (200 + math.sqrt(40 ** 2 - y * y), y, 190)], 1.8, "Besi", 7)
    m.build(0)


def air():
    """Aliran kecil di tengah lumpurnya."""
    m = Model("SM_AirSungaiGorong")
    part = m.begin(kind="sheet", size=0)
    for i in range(20):
        pts = []
        for k in (i, i + 1):
            u = k / 20 * TAU
            mid = 7 * math.sin(u) + 3 * math.sin(2 * u + 1)
            pts.append([(RUAS * k / 20, mid + s * 17, LUMPUR - 3.2) for s in (-1, 0, 1)])
        for e in range(2):
            muka(m, [pts[0][e], pts[0][e + 1], pts[1][e + 1], pts[1][e]], (0, 0, 1), "M_Air", part)
    m.build(0)


def celah():
    """Tiga bongkah beton yang ambruk, menyisakan celah di atas untuk atap rumahnya. Titik nolnya sumbu rumah."""
    m = Model("SM_CelahGorong")
    for ang, near in ((-90, 21), (0, 19), (180, 19)):
        a = math.radians(ang)
        for k in range(4):
            m.tint = rng.random()
            r = near + 17 + 13 * k
            t = rng.uniform(-6, 6)
            y, z = r * math.cos(a) - t * math.sin(a), r * math.sin(a) + t * math.cos(a)
            m.blob((rng.uniform(-5, 5), y, z), (rng.uniform(13, 19), 17 + 2 * k, 17 + 2 * k), "Batu" if k % 2 else "Plester", 3.6, 14, 10, 0.16)
    # Pojok bawahnya juga tertutup, supaya jelas cuma satu arah yang kosong.
    for ang in (-45, -135):
        a = math.radians(ang)
        m.tint = rng.random()
        m.blob((0, 47 * math.cos(a), 47 * math.sin(a)), (15, 19, 19), "Batu", 3.4, 14, 10, 0.16)
    m.tint = 0
    # Besi tulangan yang bengkok keluar dari pecahannya.
    for y, z, dy, dz in ((-30, 12, -4, 22), (31, 10, 5, 24), (-38, 4, 6, 26), (37, 2, -3, 20)):
        pts = [(rng.uniform(-4, 4), y + dy * t + 2 * math.sin(3 * t), z + dz * t) for t in np.linspace(0, 1, 5)]
        m.tube(pts, 1.0, "Besi", 7)
    m.build(0)


def pipa():
    """Pipa besi yang menonjol dari dinding kanan sampai hampir menyentuh rumahnya. Titik nolnya sumbu rumah."""
    m = Model("SM_PipaMenonjol")
    m.tube([(0, 27, 2), (0, 96, 2)], 8.5, "Besi", 18)
    m.tube([(0, 27, 2), (0, 32, 2)], 11.5, "Besi", 18)
    m.tube([(0, 25.5, 2), (0, 27.2, 2)], 6.6, "Hitam", 16)
    for k in range(8):
        a = TAU * k / 8
        m.ball((9.6 * math.cos(a), 26.6, 2 + 9.6 * math.sin(a)), (1.1, 1.1, 1.1), "Logam", 8, 5)
    m.build(0.3)


def sumbat():
    """Sumbat akar di ujungnya: akar melilit lumpur, dengan ceruk sebesar rumah di tengah."""
    m = Model("SM_SumbatAkar")
    for k in range(26):
        a = TAU * k / 26 + rng.uniform(-0.1, 0.1)
        r = rng.uniform(38, 66)
        m.tint = rng.random()
        m.blob((22 + rng.uniform(-6, 8), r * math.cos(a), r * math.sin(a)), (22, 17, 17), "Tanah_Gelap", 2.6, 12, 8, 0.25)
    m.tint = 0
    m.blob((52, 0, 0), (20, 60, 60), "Tanah_Gelap", 2.4, 22, 12, 0.18)
    for k in range(17):
        a0, turn = rng.uniform(0, TAU), rng.choice((-1, 1)) * rng.uniform(1.1, 2.5)
        r0, r1 = rng.uniform(62, 78), rng.uniform(29, 48)
        thick = rng.uniform(2.2, 5.6)
        pts, rad = [], []
        for t in np.linspace(0, 1, 15):
            r, a = r0 + (r1 - r0) * math.sin(math.pi * t), a0 + turn * t
            pts.append((2 + 5 * math.sin(6 * t + k) + 7 * math.sin(math.pi * t) * (k % 3 - 1) * 0.5, r * math.cos(a), r * math.sin(a)))
            rad.append(thick * (0.55 + 0.6 * math.sin(math.pi * t)) * (1 + 0.1 * math.sin(11 * t + k)))
        m.tube(pts, rad, "Kulit_Kayu", 9)
    m.build(0)


def simpul():
    """Simpul akar di luar jendela, dalam cm rumah. Z ke dalam ruangan."""
    m = Model("SM_SimpulBesar")
    for k in range(4):
        w = rng.uniform(0.7, 1.1)
        pts, rad = [], []
        for t in np.linspace(0, 1, 26):
            a = TAU * t * 1.25 + k * TAU / 4
            r = 19 + 9 * math.sin(3 * a + k)
            pts.append((r * math.cos(a) * 1.15, r * math.sin(a), 8 * math.sin(2 * a + k) + 4 * k - 6))
            rad.append(8.5 * w * (1 + 0.12 * math.sin(9 * t + k)))
        m.tube(pts, rad, "Kulit_Kayu", 11)
    for s in (-1, 1):
        pts = [(s * (14 + 26 * t), s * 10 * math.sin(2.4 * t), -6 - 10 * t * t) for t in np.linspace(0, 4.4, 9)]
        m.tube(pts, [11, 11.5, 10.5, 11, 12, 12.5, 13, 14, 15], "Kulit_Kayu", 11)
    m.build(0)


# ---- Lorong ----
def sisi(k):
    """Dari koordinat sisi (x, t mendatar, h ke dalam ruangan) ke koordinat lorong."""
    n = ((0, -1), (1, 0), (0, 1), (-1, 0))[k]
    t = (-n[1], n[0])
    return lambda x, s, h: (x, n[0] * (H - h) + t[0] * s, n[1] * (H - h) + t[1] * s)


def kotak(m, k, x0, x1, s0, s1, h0, h1, mat):
    f = sisi(k)
    a, b = f(x0, s0, h0), f(x1, s1, h1)
    m.box(tuple(min(p, q) for p, q in zip(a, b)), tuple(max(p, q) for p, q in zip(a, b)), mat)


def bidang(m, k, mat, wide, tebal=0.8, along=True):
    """Satu sisi dari papan-papan, berlubang di jendelanya."""
    w0, w1 = KACA[k] - 55, KACA[k] + 55
    n = round(2 * H / wide)
    for i in range(n):
        s0, s1 = -H + i * wide, -H + (i + 1) * wide - (0.7 if along else 0)
        m.tint = rng.random()
        h = rng.uniform(0, tebal)
        if s1 > -55 and s0 < 55:
            for a, b in ((-L, w0), (w1, L)):
                kotak(m, k, a, b, s0, s1, -7, h, mat)
        else:
            cut = rng.uniform(-L * 0.6, L * 0.6)
            kotak(m, k, -L, cut - 0.3, s0, s1, -7, h, mat)
            m.tint = rng.random()
            kotak(m, k, cut + 0.3, L, s0, s1, -7, rng.uniform(0, tebal), mat)
    m.tint = 0


def jendela(m, k):
    x, r = KACA[k], 55
    for a in (-1, 1):
        kotak(m, k, x + a * (r + 4) - 7, x + a * (r + 4) + 7, -r - 11, r + 11, -9, 4.5, "Kayu")
        kotak(m, k, x - r, x + r, a * (r + 4) - 7, a * (r + 4) + 7, -9, 4.5, "Kayu")
    f = sisi(k)
    if k == 1:
        # Jendela yang kacanya pecah: tinggal pecahan di pojok dan gorden sobek di kedua tepinya.
        for a, b in ((-1, -1), (1, -1), (1, 1)):
            part = m.begin(kind="sheet", size=0)
            muka(m, [f(x + a * r, b * r, -6), f(x + a * (r - 24), b * r, -6), f(x + a * r, b * (r - 33), -6)], (-1, 0, 0), "Kaca", part)
        for a in (-1, 1):
            for i in range(5):
                m.tint = i * 0.2
                kotak(m, k, x + a * (r + 9) + a * i * 5 - 2.7, x + a * (r + 9) + a * i * 5 + 2.7, -58 + 9 * (i % 3), 62, 6 + 2.2 * (i % 2), 8 + 2.2 * (i % 2), "Kain_Merah")
        m.tint = 0
        kotak(m, k, x - r - 38, x + r + 38, 60, 64, 7, 11, "Kayu_Muda")
    else:
        kotak(m, k, x - 2, x + 2, -r, r, -8, -4, "Kayu")
        kotak(m, k, x - r, x + r, -2, 2, -8, -4, "Kayu")
        part = m.begin(kind="sheet", size=0)
        centre = np.array(f(x, 0, 0))
        muka(m, [f(x - r, -r, -6), f(x + r, -r, -6), f(x + r, r, -6), f(x - r, r, -6)], (0, -centre[1], -centre[2]), "Kaca", part)
    # Dudukan palang di kedua tepinya.
    for a in (-1, 1):
        kotak(m, k, x + a * 66 - 5, x + a * 66 + 5, -13, -8, 4, 15, "Besi")
        kotak(m, k, x + a * 66 - 5, x + a * 66 + 5, 8, 13, 4, 15, "Besi")
    # Dinding pipa yang gelap di luar kacanya.
    kotak(m, k, x - r - 30, x + r + 30, -r - 30, r + 30, -62, -50, "Batu_Gelap")


def lorong():
    m = Model("SM_LorongGuling")
    bidang(m, 0, "Papan", 19)
    bidang(m, 1, "Cat_Putih", 38, 0.3)
    bidang(m, 2, "Kayu_Muda", 27.15, 0.8)
    bidang(m, 3, "Cat_Hijau", 38, 0.3)
    for k in range(4):
        jendela(m, k)
    # Lis di keempat rusuknya.
    for k in range(4):
        kotak(m, k, -L, L, -H, -H + 8, 0, 8, "Kayu")
    # Lantai: karpet, dan peti Kakek yang disekrup melintang.
    for i in range(9):
        m.tint = i * 0.11
        kotak(m, 0, 10 + i * 22, 32 + i * 22 - 0.4, -62, 62, 0.8, 2.0, "Karpet")
    m.tint = 0.3
    kotak(m, 0, -118, -52, -H + 3, H - 3, 0, 40, "Kayu")
    kotak(m, 0, -122, -48, -H + 1, H - 1, 40, 46, "Kayu_Muda")
    for s in (-120, -40, 40, 120):
        for x in (-119.5, -50.5):
            kotak(m, 0, x - 1.6, x + 1.6, s - 7, s + 7, 0, 41, "Besi")
    # Dinding kanan: rak buku yang menempel dari lantai sampai plafon.
    for h in (0, 70):
        kotak(m, 1, 150, 225, -H + 3, H - 3, h, h + 4, "Bufet")
    for s in np.linspace(-H + 5, H - 5, 7):
        kotak(m, 1, 150, 225, s - 2, s + 2, 4, 70, "Bufet")
    for i in range(6):
        s = -H + 9 + i * 61.7
        while s < -H + 9 + i * 61.7 + 48:
            w = rng.uniform(4.5, 9)
            m.tint = rng.random()
            kotak(m, 1, 155 + rng.uniform(0, 8), 220, s, s + w - 0.6, 6, rng.uniform(44, 64), ("Kain_Merah", "Kain_Biru", "Kain_Hijau", "Kain_Emas", "Kertas")[rng.integers(5)])
            s += w
    m.tint = 0
    kotak(m, 1, 149, 152, -H + 3, H - 3, 58, 66, "Bufet_Pintu")
    # Langit-langit: dua balok melintang.
    for x in (-60, 125):
        kotak(m, 2, x, x + 30, -H + 3, H - 3, 0, 34, "Kayu")
    # Dinding kiri: lemari pakaian yang dipaku rebah ke tembok.
    kotak(m, 3, 142, 234, -H + 3, H - 3, 0, 86, "Bufet")
    kotak(m, 3, 138, 238, -H + 1, H - 1, 86, 92, "Kayu")
    for s in (-125, -42, 42, 125):
        kotak(m, 3, 139.5, 142.5, s - 38, s + 38, 8, 80, "Bufet_Pintu")
        f = sisi(3)
        m.ball(f(137.5, s + 28, 44), (3.0, 3.0, 3.0), "Logam", 12, 8)
    # Bingkai foto dan jam, supaya tiap dinding dikenali waktu jadi lantai.
    for k, x, s, w, t in ((3, 310, 40, 44, 34), (3, 320, -70, 30, 38), (3, -150, 30, 40, 50), (3, -270, -30, 34, 42), (1, 300, 50, 46, 36), (1, 320, -60, 32, 32), (1, -130, 20, 40, 46), (1, -250, 40, 44, 34)):
        kotak(m, k, x - w, x + w, s - t, s + t, 0, 4, "Kayu")
        kotak(m, k, x - w + 6, x + w - 6, s - t + 6, s + t - 6, 3, 4.8, "Lukisan" if k == 3 else "Kertas")
    # Ujung depan: tembok dan pintunya.
    m.box((L, -H, -H), (L + 8, H, H), "Cat_Putih")
    m.box((L - 5, -62, -H), (L + 1, 62, 82), "Kayu")
    m.box((L - 8, -52, -H), (L - 2, 52, 72), "Bufet_Pintu")
    m.ball((L - 12, 40, -60), (4, 4, 4), "Logam", 14, 9)
    m.build(0.6)


def palang():
    m = Model("SM_PalangTingkap")
    m.box((-78, -7, 0), (78, 7, 8), "Kayu_Muda")
    for x in (-52, 52):
        m.box((x - 3, -8, -0.6), (x + 3, 8, 8.8), "Besi")
    m.build(0.8)


def genangan():
    """Muka air di dalam lorong, seukuran lorongnya di pose miring sekalipun."""
    m = Model("SM_AirSungaiLorong")
    part = m.begin(kind="sheet", size=0)
    for i in range(16):
        for j in range(12):
            x0, x1, y0, y1 = -L + i * 50, -L + (i + 1) * 50, -1 + j / 6, -1 + (j + 1) / 6
            muka(m, [(x0, y0 * 100, 0), (x1, y0 * 100, 0), (x1, y1 * 100, 0), (x0, y1 * 100, 0)], (0, 0, 1), "M_Air", part)
    m.build(0)


MADE = {"gorong": gorong, "lubang": lambda: gorong("SM_GorongLubang", True), "air": air, "celah": celah, "pipa": pipa, "sumbat": sumbat, "simpul": simpul, "lorong": lorong, "palang": palang, "genangan": genangan}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
