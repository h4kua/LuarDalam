"""Halaman Nenek di malam pembuka: tanah di ujung tebing, jurang di tiga sisinya, jembatan gantung ke jalan bus, dan barang kecilnya.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_malam.py -- semua
Koordinatnya cm dunia Luar, sama dengan yard() di Tools/unreal/level.py. Angka jembatan dan titiannya sama dengan RdtNightRules.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model, export, make_object, ramp
from buat_halaman import noise, path_y

rng = np.random.default_rng(303)
TAU = 2 * math.pi
# Tepi halaman, dan tepi seberang tempat bus berhenti.
HALAMAN = (-1040.0, 2650.0, -3600.0, 1040.0)
SEBERANG = (-12500.0, -5580.0, -7000.0, 2400.0)
DALAM = 3600.0


def tinggi_halaman(x, y):
    """Datar di halaman, naik jadi bukit gelap di belakang rumah."""
    far = np.maximum(-900 - y, 0)
    return 1500 * (1 - np.exp(-(far / 2300) ** 1.5)) * (1 + 0.25 * noise(x, y, 2600, 3)) + 6 * noise(x, y, 420, 8) * ramp(0, 300, far)


def tinggi_seberang(x, y):
    far = np.maximum(np.maximum(-8200 - x, np.abs(y + 200) - 1700), 0)
    return 260 * (1 - np.exp(-(far / 2600) ** 1.5)) * (1 + 0.7 * noise(x, y, 3300, 13)) + 5 * noise(x, y, 400, 14) * ramp(0, 400, far)


def lengkung(box, r):
    """Jarak bertanda ke tepi persegi yang sudutnya tumpul: negatif di dalam."""
    x0, x1, y0, y1 = box
    def jarak(x, y):
        dx, dy = np.abs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, np.abs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
        return np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0) - r
    return jarak


def keliling(box, r, step):
    """Titik di sepanjang tepinya, dengan arah keluarnya."""
    x0, x1, y0, y1 = box
    out = []
    corners = ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270))
    for k, (cx, cy, a0) in enumerate(corners):
        for i in range(9):
            a = math.radians(a0 + 90 * i / 8)
            out.append((cx + r * math.cos(a), cy + r * math.sin(a)))
        nx, ny, n0 = corners[(k + 1) % 4]
        a = math.radians(n0)
        out.append((nx + r * math.cos(a), ny + r * math.sin(a)))
    pts = np.array(out + out[:1])
    keep = np.concatenate([[True], np.hypot(*np.diff(pts, axis=0).T) > 1])
    pts = pts[keep]
    s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(pts, axis=0).T))])
    t = np.linspace(0, s[-1], int(s[-1] / step) + 1)
    p = np.stack([np.interp(t, s, pts[:, 0]), np.interp(t, s, pts[:, 1])], 1)
    d = np.roll(p[:-1], -1, 0) - np.roll(p[:-1], 1, 0)
    n = np.stack([d[:, 1], -d[:, 0]], 1)
    n /= np.linalg.norm(n, axis=1)[:, None]
    return p, np.concatenate([n, n[:1]]), t


def lantai(name, box, r, tinggi, step, jalan):
    x0, x1, y0, y1 = box
    xs, ys = np.linspace(x0, x1, int((x1 - x0) / step) + 1), np.linspace(y0, y1, int((y1 - y0) / step) + 1)
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    # Titik yang keluar dari sudut tumpulnya ditarik ke tepinya, jadi tidak ada petak yang menggantung.
    jarak = lengkung(box, r)
    for _ in range(3):
        d = jarak(gx, gy)
        ex, ey = jarak(gx + 1, gy) - d, jarak(gx, gy + 1) - d
        push = np.maximum(d, 0)
        gx, gy = gx - ex * push, gy - ey * push
    points = np.stack([gx, gy, tinggi(gx, gy)], -1).reshape(-1, 3)
    n, m = len(xs), len(ys)
    a = (np.arange(n - 1)[:, None] * m + np.arange(m - 1)).ravel()
    faces = np.stack([a, a + 1, a + m + 1, a + m], 1)
    p = points[faces]
    area = np.abs(np.cross(p[:, 2, :2] - p[:, 0, :2], p[:, 3, :2] - p[:, 1, :2]))
    faces = faces[area > 40]
    corner = faces.ravel()
    path = jalan(points[:, 0], points[:, 1])
    export(make_object(name, points, faces, "Rumput", points[corner][:, :2] * 0.01, np.stack([np.zeros(len(corner)), path[corner]], 1)))


def halaman():
    def jalan(x, y):
        edge = np.abs(y - path_y(x)) + 16 * noise(x, y, 170, 21) + 9 * noise(x, y, 60, 22)
        return ramp(118, 70, edge) * ramp(2420, 2300, x)
    lantai("SM_TanahMalam", HALAMAN, 260.0, tinggi_halaman, 60, jalan)


def seberang():
    def jalan(x, y):
        bus = np.abs(x + 7050 - 160 * np.sin(y * 0.0009)) + 26 * noise(x, y, 260, 31)
        ke = np.abs(y - 30 * np.sin(x * 0.004)) + 16 * noise(x, y, 170, 32)
        return np.maximum(ramp(300, 215, bus), ramp(120, 74, ke) * ramp(-7100, -7000, x))
    lantai("SM_TanahMalamSeberang", SEBERANG, 900.0, tinggi_seberang, 130, jalan)


def dinding(m, box, r, tinggi, step):
    """Tebing yang turun dari tepi tanahnya: bertingkat, bergerigi, dan melebar ke bawah."""
    p, n, t = keliling(box, r, step)
    depth = np.concatenate([[-3, 14, 60, 150], np.linspace(280, DALAM, 17)])
    grid = np.zeros((len(p), len(depth), 3))
    for j, d in enumerate(depth):
        # Rak batu: beberapa kedalaman menonjol, sela di antaranya masuk ke dalam.
        k = min(d / 400, 1)
        shelf = 95 * noise(p[:, 0] * 1.0, p[:, 1] * 1.0 + d * 1.7, 900, 41) + 60 * noise(p[:, 0] + d * 0.8, p[:, 1], 380, 42)
        out = 10 * min(d / 14, 1) + k * (60 + 0.24 * d + shelf)
        if j == 0:
            out = np.full(len(p), -34.0)
        q = p + n * np.asarray(out)[:, None]
        grid[:, j, :2] = q
        grid[:, j, 2] = tinggi(p[:, 0], p[:, 1]) - d + (0 if j < 2 else 30 * k * noise(p[:, 0], p[:, 1] + d, 500, 43))
    grid[-1] = grid[0]
    parts = {}
    for mat in ("Batu", "Rumput"):
        parts[mat] = m.begin(kind="sheet", size=0)
        m.parts[parts[mat]]["halus"] = True
    for i in range(len(p) - 1):
        for j in range(len(depth) - 1):
            quad = [grid[i, j], grid[i, j + 1], grid[i + 1, j + 1], grid[i + 1, j]]
            c = np.cross(quad[1] - quad[0], quad[2] - quad[0])
            face = -c / (np.linalg.norm(c) + 1e-9)
            if face @ np.array((*n[i], 0.4)) < 0:
                quad, face = quad[::-1], -face
            mat = "Rumput" if j == 0 or (j < 3 and noise(p[i, 0], p[i, 1], 260, 44) > -0.1) or face[2] > 0.72 else "Batu"
            m.poly([tuple(q) for q in quad], mat, parts[mat])


def jurang():
    m = Model("SM_JurangHalaman")
    dinding(m, HALAMAN, 260.0, tinggi_halaman, 110)
    m.build(0)
    m = Model("SM_JurangSeberang")
    dinding(m, SEBERANG, 900.0, tinggi_seberang, 210)
    m.build(0)


# Dasar lembah di bawah jembatan gantung. Dalamnya cukup untuk membuat ngeri, tetapi masih kelihatan ada apa di bawah.
DASAR = -1500.0


def alur(y):
    """Tengah sungainya di dasar lembah."""
    return -3300 + 520 * np.sin(np.asarray(y) / 1900 + 0.6) + 190 * np.sin(np.asarray(y) / 730)


def tinggi_lembah(x, y):
    jauh = np.abs(x - alur(y))
    tepi = np.maximum(jauh - 330, 0)
    return DASAR - 70 * (1 - ramp(210, 420, jauh)) + 300 * (1 - np.exp(-(tepi / 1100) ** 1.7)) + ramp(0, 500, tepi) * (90 * noise(x, y, 900, 61) + 30 * noise(x, y, 320, 62))


def lembah():
    box = (-5900.0, -700.0, -9000.0, 9000.0)
    lantai("SM_TanahLembah", box, 300.0, tinggi_lembah, 110, lambda x, y: 0.75 * (1 - ramp(260, 520, np.abs(x - alur(y)))))
    m = Model("SM_AirLembah")
    part = m.begin(kind="sheet", size=0)
    ys = np.linspace(-9000, 9000, 91)
    for a, b in zip(ys, ys[1:]):
        for s, e in ((-330, -110), (-110, 110), (110, 330)):
            m.poly([(alur(a) + s, a, DASAR - 24), (alur(a) + e, a, DASAR - 24), (alur(b) + e, b, DASAR - 24), (alur(b) + s, b, DASAR - 24)], "M_Air", part)
    m.build(0)

    # Tiang batu yang ditinggal sungai waktu lembahnya terkikis. Puncaknya masih ditumbuhi.
    for name, seed, r, high in (("SM_TiangBatu_A", 71, 210, 1500), ("SM_TiangBatu_B", 72, 150, 1080)):
        m = Model(name)
        for mat in ("Batu", "Rumput"):
            m.parts[m.begin(kind="sheet", size=0)]["halus"] = True
        n, k = 30, 22
        g = np.zeros((n + 1, k + 1, 3))
        for i in range(n):
            a = TAU * i / n
            for j in range(k + 1):
                t = j / k
                # Berpinggang: lapisan yang lunak lebih habis.
                w = r * (1.5 - 1.05 * t + 0.42 * t ** 3) * (1 + 0.16 * noise(math.cos(a) * 500, math.sin(a) * 500 + t * high, 420, seed)) + 22 * noise(t * high, 0.0, 95, seed + 9)
                g[i, j] = (w * math.cos(a), w * math.sin(a), high * t)
        g[n] = g[0]
        for i in range(n):
            for j in range(k):
                m.poly([tuple(g[i, j]), tuple(g[i + 1, j]), tuple(g[i + 1, j + 1]), tuple(g[i, j + 1])], "Batu", 0)
            top = g[:, k]
            mid = ((top[i][0] + top[i + 1][0]) * 0.25, (top[i][1] + top[i + 1][1]) * 0.25, high + 26)
            m.poly([tuple(top[i]), tuple(top[i + 1]), mid], "Rumput", 1)
            next_mid = ((top[(i + 1) % n][0] + top[(i + 2) % n][0]) * 0.25, (top[(i + 1) % n][1] + top[(i + 2) % n][1]) * 0.25, high + 26)
            m.poly([mid, tuple(top[i + 1]), next_mid], "Rumput", 1)
            m.poly([mid, next_mid, (0, 0, high + 34)], "Rumput", 1)
        m.build(0)

    # Air terjun dari tebing halaman ke sungainya.
    m = Model("SM_AirTerjunLembah")
    part = m.begin(kind="sheet", size=0)
    prof = [(0, 6), (-60, 0), (-120, -60), (-190, -260), (-250, -560), (-300, -900), (-335, -1250), (-350, -1560)]
    ys = np.linspace(-1, 1, 11)
    for q, ((x0, z0), (x1, z1)) in enumerate(zip(prof, prof[1:])):
        w0, w1 = 70 + 14 * q, 70 + 14 * (q + 1)
        for c, d in zip(ys, ys[1:]):
            bow = lambda v: 34 * (1 - v * v)
            m.poly([(x1 - bow(c), c * w1, z1), (x1 - bow(d), d * w1, z1), (x0 - bow(d), d * w0, z0), (x0 - bow(c), c * w0, z0)], "M_Air", part)
    m.build(0)


def papan_bergurat(m, x, wide, long, z=0.0, tilt=0.0, mat="Kayu"):
    m.tint = float(rng.uniform(0, 1))
    m.box((x - wide / 2, -long / 2, z - 2.2), (x + wide / 2, long / 2, z + 2.2), mat, turn=None, grain=1)


def jembatan():
    # Satu ruas 150 cm: tiga papan di atas dua tali. Nolnya di permukaan papan.
    for name, seed in (("SM_PapanGantung_A", 1), ("SM_PapanGantung_B", 2)):
        m = Model(name)
        own = np.random.default_rng(seed)
        for k in range(3):
            x = -50 + k * 50 + own.uniform(-2, 2)
            m.tint = float(own.uniform(0, 1))
            long = own.uniform(134, 146)
            m.box((x - 21, -long / 2, -4.6), (x + 21, long / 2, 0), "Kayu", grain=1)
        for y in (-52, 52):
            m.tube([(-75, y, -7), (75, y, -7)], 2.4, "Rotan", 7)
        m.hulls.append(((-74, -70, -14), (74, 70, 0)))
        m.build(0.8)
    # Papan lapuk: satu retak, satu tinggal separuh. Kelihatan beda sebelum diinjak.
    m = Model("SM_PapanLapuk")
    for x, a, b in ((-50, -68, 66), (0, -70, 22), (50, -40, 69)):
        m.tint = 0.05
        m.box((x - 20, a, -4.0), (x + 20, b, 0), "Kulit_Kayu", grain=1)
    for x, y, yaw in ((-55, 10, 0.5), (4, -20, -0.4), (46, 24, 0.7)):
        m.tint = 0.0
        c, s = math.cos(yaw), math.sin(yaw)
        m.beam((x - 16 * c, y - 16 * s, 0.4), (x + 16 * c, y + 16 * s, 0.4), 1.6, 0.8, "Hitam")
    for y in (-52, 52):
        m.tube([(-75, y, -7), (75, y, -7)], 2.0, "Rotan", 7)
    m.hulls.append(((-74, -70, -14), (74, 70, 0)))
    m.build(0.6)
    # Pegangan tali satu ruas, dan tali bawah untuk ruas yang papannya sudah tidak ada.
    m = Model("SM_TaliGantung")
    for y in (-72, 72):
        s = 1 if y > 0 else -1
        m.tube([(-75, y, 92), (-38, y, 88.5), (0, y, 87.5), (38, y, 88.5), (75, y, 92)], 2.1, "Rotan", 7)
        for x in (-75, 0):
            m.tube([(x, y, 91 if x else 87.5), (x + 1, y - s * 8, 40), (x, y - s * 18, -7)], 1.1, "Rotan", 5)
    m.build(0)
    m = Model("SM_TaliBawah")
    for y in (-52, 52):
        m.tube([(-75, y, -7), (-20, y, -9), (30, y, -8), (75, y, -7)], 2.2, "Rotan", 7)
    m.build(0)
    # Tiang di kedua ujungnya. Menghadap +X ke arah halaman.
    m = Model("SM_TiangGantung")
    for y in (-88, 88):
        m.tube([(0, y, -60), (2, y * 1.0, 110), (0, y * 0.97, 252)], [11, 10, 9], "Kulit_Kayu", 12)
        m.tube([(0, y, 150), (120, y * 1.15, -6)], 2.4, "Rotan", 7)
        for z in (92, 100, 108):
            m.tube([(12.5 * math.cos(a), y + 12.5 * math.sin(a), z + 2 * a / TAU) for a in np.linspace(0, TAU, 13)], 1.5, "Rotan", 5)
    m.beam((0, -118, 236), (0, 118, 236), 15, 13, "Kayu")
    m.tube([(0, 0, 230), (0, 0, 206)], 0.7, "Besi", 5)
    m.lathe([(0, 206), (9, 203), (10.5, 199), (10.5, 197)], "Besi", 16)
    m.lathe([(7.5, 197), (8.5, 188), (7, 178), (0, 177)], "Lampion_Nyala", 16)
    m.box((-7, 78, -40), (7, 98, 200), "Kulit_Kayu", skip=("x+", "x-", "y+", "y-", "z+", "z-"))
    m.build(0.8)
    # Sesudah putus: dua tali atas masih menyeberang kendur, dan papannya menjuntai di tebing halaman.
    m = Model("SM_JembatanPutus")
    for y, sag in ((-72, 820), (72, 1090)):
        t = np.linspace(0, 1, 40)
        m.tube([(-4500 * a, y + 40 * math.sin(a * 9), 92 - 4 * sag * a * (1 - a)) for a in t], 2.3, "Rotan", 6)
    for y, reach in ((-52, 640), (52, 760)):
        m.tube([(0, y, -7), (-20, y, -40), (-46, y + 6, -200), (-40 - reach * 0.07, y - 10, -reach)], 2.2, "Rotan", 6)
    for k in range(11):
        if k in (4, 7):
            continue
        z = -52 - 58 * k
        x, swing = -30 - 5.2 * k + rng.uniform(-3, 3), rng.uniform(-0.25, 0.25)
        m.tint = float(rng.uniform(0, 1))
        half = 66 if k != 8 else 30
        m.beam((x, -half, z - half * swing), (x, half * (1 if k != 9 else 0.3), z + half * swing), 5, 40, "Kayu", up=(-1, 0, 0))
    m.build(0.6)


def titian():
    """Titian tukang dari tanah ke pinggir genteng. Nol di kakinya, naik ke +X."""
    m = Model("SM_TitianAtap")
    long, high = 476.0, 372.0
    a, b = np.array((0.0, 0, 0)), np.array((long + 26, 0, high + 20))
    d = (b - a) / np.linalg.norm(b - a)
    for y in (-34, 34):
        m.tint = 0.3
        m.tube([tuple(a + (0, y, -7)), tuple((a + b) / 2 + (0, y, -9)), tuple(b + (0, y, -7))], [6, 5.6, 5.0], "Bambu", 12)
    for y in (-28, 0, 28):
        m.tint = float(rng.uniform(0, 1))
        m.beam(tuple(a + (0, y, 0)), tuple(b + (0, y, 0)), 25, 3.6, "Kayu")
    steps = 15
    for k in range(steps):
        c = a + (b - a) * (k + 0.6) / steps
        m.tint = float(rng.uniform(0, 1))
        m.beam(tuple(c + (-2.3, -44, 3.4)), tuple(c + (-2.3, 44, 3.4)), 6, 3.4, "Kayu_Muda", up=tuple(np.cross(d, (0, 1, 0)) * -1))
    # Penyangga di tengahnya.
    c = a + (b - a) * 0.56
    for y in (-46, 46):
        m.tube([(c[0], y * 0.9, c[2] - 8), (c[0] + 26, y * 1.2, 0)], 4.6, "Bambu", 10)
    m.build(0.8)


def genteng():
    """Genteng yang geser: lubang gelap dengan dua keping miring. Nolnya di permukaan atap, +X ke bawah lereng."""
    m = Model("SM_GentengGeser")
    m.box((-22, -20, 1.0), (24, 20, 5.2), "Hitam")
    def keping(x, y, z, yaw, pitch, tint):
        m.tint = tint
        c, s = math.cos(yaw), math.sin(yaw)
        part = m.begin(grain=0, size=0.01)
        rows = []
        for i in range(9):
            q = i / 8
            across = (q - 0.5) * 30
            bump = 7.0 * max(0, math.sin(q * math.pi * 1.45 - 0.25))
            rows.append([(x + u * c - across * s, y + u * s + across * c, z + bump + (u + 18) * pitch) for u in (-18, 18)])
        for r0, r1 in zip(rows, rows[1:]):
            quad = [r0[0], r1[0], r1[1], r0[1]]
            m.poly(quad, "Genteng", part)
            low = [(p[0], p[1], p[2] - 2.6) for p in quad]
            m.poly(low[::-1], "Genteng", part)
            m.poly([quad[3], quad[2], low[2], low[3]], "Genteng", part)
    keping(27, -14, 7, 0.55, -0.06, 0.1)
    keping(20, 17, 8, -0.4, 0.05, 0.8)
    m.build(0)
    m = Model("SM_GentengRapi")
    for y in (-13, 13):
        keping(0, y, 7.2, 0.0, 0.0, 1.0)
    m.build(0)
    m = Model("SM_TumpukGenteng")
    for k in range(6):
        keping(rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), 3 + k * 4.6, rng.uniform(-0.07, 0.07), 0.0, float(rng.uniform(0, 1)))
    m.build(0)


def keranjang():
    """Keranjang gantung Kakek: cukup buat dua orang. Nol di roda katrolnya, kabel sepanjang X."""
    m = Model("SM_KeranjangGantung")
    for y in (-3.2, 3.2):
        m.tint = 0.2
        m.box((-26, y - 0.8, -9), (26, y + 0.8, 3), "Besi")
    for x in (-19, 19):
        ring = [(x + 8 * math.cos(a), 0, 7 + 8 * math.sin(a)) for a in np.linspace(0, TAU, 17)]
        m.tube(ring, 2.0, "Besi", 7)
    for x in (-66, 66):
        for y in (-52, 52):
            m.tube([(x * 0.12, 0, -8), (x * 0.94, y * 0.94, -128)], 1.5, "Rotan", 6)
    # Badan keranjangnya dianyam: rusuk tegak dan lilitan mendatar.
    def tepi(z, k=1.0):
        return [(70 * k * np.sign(math.cos(a)) * abs(math.cos(a)) ** 0.55, 56 * k * np.sign(math.sin(a)) * abs(math.sin(a)) ** 0.55, z) for a in np.linspace(0, TAU, 45)]
    for i in range(13):
        z = -214 + i * 7.2
        m.tint = float(rng.uniform(0, 1))
        m.tube(tepi(z, 0.9 + 0.1 * i / 12), 3.7, "Rotan", 6)
    m.tube(tepi(-124, 1.02), 5.0, "Kayu_Muda", 8)
    for a, b in zip(tepi(-217, 0.9)[::4], tepi(-124, 1.0)[::4]):
        m.tube([a, b], 3.0, "Kayu_Muda", 6)
    m.box((-62, -49, -221), (62, 49, -215), "Kayu", grain=0)
    for k, mat in ((0, "Kain_Merah"), (1, "Batik")):
        m.tint = 0.5
        m.ball((-16 + 30 * k, -6 + 10 * k, -210 + 2 * k), (30, 24, 7), mat, 18, 10)
    m.build(0.6)
    m = Model("SM_TiangKeranjang")
    for y in (-70, 70):
        m.tube([(0, y, -50), (0, y * 0.45, 170), (0, 0, 330)], [10, 9, 8], "Kulit_Kayu", 12)
    m.beam((0, -52, 150), (0, 52, 150), 10, 9, "Kayu")
    m.tube([(0, 0, 326), (0, 0, 300)], 3.0, "Besi", 8)
    m.build(0.8)
    m = Model("SM_KabelKeranjang")
    t = np.linspace(0, 1, 30)
    m.tube([(-4700 * a, 0, -900 * a * (1 - a)) for a in t], 1.7, "Besi", 6)
    m.build(0)


def kecil():
    m = Model("SM_LipatanBaju")
    z = 0.0
    for mat, w, d, h in (("Kain_Biru", 40, 30, 6), ("Kain_Putih", 38, 29, 5), ("Batik", 39, 30, 7), ("Kain_Hijau", 36, 28, 5), ("Kain_Merah", 34, 27, 4)):
        m.tint = float(rng.uniform(0, 1))
        m.blob((rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), z + h / 2), (w / 2, d / 2, h * 0.62), mat, 5, 24, 8)
        z += h
    m.build(0)
    m = Model("SM_TasKirana")
    m.tint = 0.4
    m.blob((0, 0, 20), (25, 13, 20), "Kain_Biru", 3.4, 22, 12)
    m.tube([(-15, 0, 36), (-10, 2, 58), (10, 2, 58), (15, 0, 36)], 1.8, "Kain_Merah", 8)
    m.box((-10, 12.2, 10), (10, 14.4, 25), "Batik")
    m.build(0.8)
    # Pintu kamar Nenek: tertutup, digembok, dan masih ada gantungan bunganya.
    m = Model("SM_PintuKamar")
    m.box((-50, -4, 0), (-42, 8, 212), "Kayu"), m.box((42, -4, 0), (50, 8, 212), "Kayu"), m.box((-50, -4, 204), (50, 8, 214), "Kayu")
    for k in range(4):
        m.tint = float(rng.uniform(0, 1))
        m.box((-41 + k * 20.6, 0, 2), (-41 + k * 20.6 + 20, 4, 203), "Cat_Hijau", grain=2)
    for z in (40, 160):
        m.box((-40, 4, z), (40, 7, z + 12), "Cat_Hijau", grain=0)
    m.box((26, 7, 98), (40, 9, 112), "Besi")
    m.tube([(30, 9, 104), (30, 12, 112), (36, 12, 112), (36, 9, 104)], 1.0, "Besi", 7)
    m.box((27.5, 8, 90), (38.5, 14, 104), "Logam")
    for i in range(9):
        a = TAU * i / 9
        m.ball((11 * math.cos(a), 8.5, 150 + 11 * math.sin(a)), (3.6, 2.2, 3.6), ("Bunga_Kuning", "Bunga_Merah", "Bunga_Putih")[i % 3], 10, 6)
    m.build(0.6)
    m = Model("SM_AlbumFoto")
    m.box((-21, -15, 0), (21, 15, 1.2), "Kain_Merah"), m.box((-20, -14, 1.2), (20, 14, 4.2), "Kertas"), m.box((-21, -15, 4.2), (21, 15, 5.6), "Kain_Merah")
    m.box((-9, -5, 5.6), (9, 5, 6.0), "Kain_Emas")
    m.build(0.4)
    # Gerimis: garis tipis di dalam kotak 1200 x 1200 x 900.
    m = Model("SM_Gerimis")
    for _ in range(230):
        x, y, z = rng.uniform(-600, 600), rng.uniform(-600, 600), rng.uniform(-450, 450)
        a = rng.uniform(0, math.pi)
        long = rng.uniform(14, 26)
        for turn in (a, a + math.pi):
            c, s = 0.28 * math.cos(turn), 0.28 * math.sin(turn)
            m.poly([(x - c, y - s, z), (x + c, y + s, z), (x + c + 1.2, y + s, z + long), (x - c + 1.2, y - s, z + long)], "Percik")
    m.build(0)
    # Hujan yang sebenarnya: lebih panjang, lebih tipis, dan jauh lebih rapat daripada gerimis di awal cerita.
    m = Model("SM_Hujan")
    for _ in range(760):
        x, y, z = rng.uniform(-600, 600), rng.uniform(-600, 600), rng.uniform(-450, 450)
        a = rng.uniform(0, math.pi)
        long = rng.uniform(26, 58)
        for turn in (a, a + math.pi):
            c, s = 0.2 * math.cos(turn), 0.2 * math.sin(turn)
            m.poly([(x - c, y - s, z), (x + c, y + s, z), (x + c + 2.6, y + s, z + long), (x - c + 2.6, y - s, z + long)], "Percik")
    m.build(0)
    # Cipratan kecil waktu tetesnya sampai di tanah.
    m = Model("SM_PercikHujan")
    for i in range(6):
        a = i * math.tau / 6 + rng.uniform(-0.3, 0.3)
        far, high = rng.uniform(3, 6), rng.uniform(4, 9)
        for turn in (a, a + math.pi):
            c, s = 0.35 * math.sin(turn), 0.35 * math.cos(turn)
            m.poly([(c, s, 0), (-c, -s, 0), (far * math.cos(a) - c, far * math.sin(a) - s, high), (far * math.cos(a) + c, far * math.sin(a) + s, high)], "Percik")
    m.build(0)


def bus():
    """Bus malam menghadap +X, pintunya di kiri. Atapnya di Z=262, dan kabinnya kelihatan dari jendela: jok, gorden, dan penumpang yang tidur."""
    from buat_balai import alur, bulat, kulit, prisma
    m = Model("SM_Bus")
    tau, ring = math.tau, lambda pts: pts + pts[:2]
    atas = [(-385, 190), (-379, 240), (-362, 258), (-340, 262), (296, 262), (336, 258), (358, 242), (372, 160), (378, 126), (383, 96)]
    bawah = [(-385, 96), (-380, 68), (-366, 58), (362, 58), (377, 66), (383, 86)]
    lebar = lambda x: 118 - 15 * max(0, (x - 326) / 57) ** 2.4 - 11 * max(0, (-x - 338) / 47) ** 2.6
    rapat = lambda z: 1 - 0.075 * max(0, (z - 130) / 132) ** 1.5 - 0.045 * max(0, (84 - z) / 26) ** 2

    def sisi(x, z):
        lo, hi = alur(x, bawah), alur(x, atas)
        t = np.clip((z - (lo + hi) / 2) / max((hi - lo) / 2, 1), -1, 1)
        return lebar(x) * (1 - abs(t) ** 9) ** (1 / 9) * rapat(z)

    muka = lambda y, z, out=0.0: (max([x for x in np.linspace(330, 383, 80) if sisi(x, z) >= abs(y)] or [330]) + out, y, z)
    kaca = [bulat(-354 + k * 98, -266 + k * 98, 148, 232, 13) for k in range(6)]
    pintu, sopir = bulat(250, 334, 66, 236, 12), bulat(246, 322, 146, 232, 13)
    xs = np.unique(np.concatenate([np.linspace(-385, -340, 12), np.linspace(-340, 300, 24), np.linspace(300, 383, 26)]))
    cuts = [prisma(o, -160, 160, 1) for o in kaca] + [prisma(pintu, -160, -60, 1), prisma(sopir, 60, 160, 1)]
    cuts += [prisma([(x + 57 * math.cos(a), 46 + 57 * math.sin(a)) for a in np.linspace(0, tau, 44, endpoint=False)], -160, 160, 1) for x in (-236, 214)]
    cuts += [prisma(bulat(-96, 96, 140, 238, 16), 320, 420, 0), prisma(bulat(-84, 84, 156, 228, 16), -430, -330, 0)]
    m.extra.append(kulit(xs, atas, bawah, lebar, rapat, cuts, "Cat_Biru"))
    for s in (-1, 1):
        lubang = kaca + ([pintu] if s < 0 else [sopir])
        for o in lubang:
            m.tube(ring([(x, s * (sisi(x, z) - 0.6), z) for x, z in o]), 2.1, "Hitam", 8)
        # Kaca geser: satu rel tegak di tengah tiap jendela.
        for k in range(6):
            x = -310 + k * 98
            m.tube([(x, s * (sisi(x, z) - 2.4), z) for z in np.linspace(149, 231, 6)], 1.3, "Logam", 8)
        # Pita krem lebar yang menukik ke moncong, dan dua garis merah.
        line = np.linspace(-378, 372, 76)
        parts = [line[line < 247], line[line > 337]] if s < 0 else [line]
        for run in parts:
            for z0, z1, mat in ((106, 124, "Cat_Putih"), (100, 103.5, "Cat_Merah"), (127, 129, "Cat_Merah")):
                m.sheet([[(x, s * (sisi(x, z) + 0.5), z) for x in (run if s < 0 else run[::-1])] for z in np.linspace(z0, z1, 3)], mat)
        # Pintu bagasi di bawah: celahnya, engsel, dan gagang cekung.
        for x0, x1 in ((-160, -66), (-60, 34), (40, 134)):
            m.tube(ring([(x, s * (sisi(x, z) + 0.05), z) for x, z in bulat(x0, x1, 66, 96, 5, 3)]), 0.6, "Hitam", 6)
            m.box(((x0 + x1) / 2 - 7, s * sisi(0, 88) - 1.2, 86), ((x0 + x1) / 2 + 7, s * sisi(0, 88) + 1.2, 90), "Logam", grain=0)
        # Bibir ceruk roda, talang, lampu samping, dan penahan lumpur.
        for x in (-236, 214):
            m.tube([(x + 58 * math.cos(a), s * (sisi(x, 90) + 0.8), 46 + 58 * math.sin(a)) for a in np.linspace(0.2, math.pi - 0.2, 26)], 3.2, "Hitam", 9)
            m.sheet([[(x - 62, s * 92 + y, z) for y in (-18, 0, 18)] for z in (52, 32, 12)], "Hitam")
        m.tube([(x, s * (sisi(x, 244) + 0.5), 244) for x in np.linspace(-350, 330, 30)], 1.5, "Logam", 7)
        for x in (-330, -120, 90, 300):
            m.blob((x, s * (sisi(x, 252) + 0.6), 252), (5, 2.2, 2.4), "Jeruk", 3, 14, 8)
    # Kolong, lantai, plafon, dan lampu kabin yang hangat.
    m.box((-360, -84, 40), (350, 84, 58), "Besi", grain=0), m.box((-366, -106, 84), (340, 106, 90), "Papan", grain=0)
    m.box((-360, -96, 246), (330, 96, 250), "Cat_Putih", grain=0)
    for y in (-34, 34):
        m.box((-330, y - 5, 243), (290, y + 5, 246.4), "Lampion_Nyala", grain=0)
    seed = np.random.default_rng(8)
    for k in range(7):
        x = -318 + k * 82
        for y in (-86, -46, 46, 86):
            m.blob((x, y, 118), (22, 18, 8), "Kain_Merah", 4, 20, 9), m.blob((x - 20, y, 152), (7, 18, 36), "Kain_Merah", 4, 20, 14)
            m.blob((x - 19, y, 184), (7.6, 14, 9), "Kain_Putih", 3.6, 18, 9)
            if abs(y) > 60 and seed.random() < 0.55:
                # Penumpang yang tidur bersandar ke jendela.
                lean = 5 * np.sign(y)
                m.blob((x - 4, y, 146), (13, 17, 26), ("Kain_Biru", "Kain_Hijau", "Sarung_Tua", "Gorden")[k % 4], 2.6, 20, 12)
                m.ball((x, y + lean, 183), (12, 11.5, 13), "Kulit", 20, 13), m.ball((x - 3, y + lean, 187), (12.4, 12.4, 12.6), "Rambut", 20, 12)
    # Gorden yang digeser ke tepi tiap jendela, dengan lipatannya.
    for s in (-1, 1):
        for k in range(6):
            for x0, way in ((-352 + k * 98, 1), (-268 + k * 98, -1)):
                rows = []
                for z in np.linspace(236, 150, 9):
                    tie = 1 - 0.42 * math.exp(-((z - 176) / 16) ** 2)
                    rows.append([(x0 + way * 24 * u * tie, s * (sisi(x0, z) - 9 + 2.4 * math.sin(u * 19)), z) for u in np.linspace(0, 1, 17)])
                m.sheet(rows, "Gorden")
    # Pintu lipat: dua daun yang menjorok sedikit ke dalam, dengan pegangan.
    for x0, x1 in ((252, 291), (293, 332)):
        y = -(sisi(300, 150) - 7)
        m.box((x0, y, 68), (x1, y + 4, 142), "Cat_Biru", grain=0)
        for a, b in (((x0, 142), (x0 + 5, 234)), ((x1 - 5, 142), (x1, 234)), ((x0, 228), (x1, 234))):
            m.box((a[0], y, a[1]), (b[0], y + 4, b[1]), "Cat_Biru", grain=0)
        m.box((x0 + 5, y + 1.4, 142), (x1 - 5, y + 2.4, 228), "Kaca", grain=0)
    m.tube([(289, y - 1, 104), (287, y - 5, 108), (287, y - 5, 134), (289, y - 1, 138)], 1.3, "Logam", 8)
    m.box((250, -118, 58), (334, -86, 64), "Logam", grain=0)
    # Kaca depan: karet, tiang tengah, penyeka, papan jurusan, dasbor, setir, dan sopir.
    m.tube(ring([muka(y, z, 0.2) for y, z in bulat(-96, 96, 140, 238, 16)]), 2.6, "Hitam", 9)
    m.tube([muka(0, z, -1.5) for z in np.linspace(141, 237, 8)], 1.8, "Hitam", 8)
    for y in (-52, 22):
        m.tube([muka(y, 138, 2.4), muka(y + 14, 152, 2.6), muka(y + 40, 172, 2.2)], 1.0, "Hitam", 7)
    m.box((338, -46, 214), (344, 46, 232), "Jendela_Senja", grain=0)
    m.box((312, -98, 100), (352, 98, 136), "Hitam", grain=0)
    m.tube([(306 + 7 * math.sin(a), 52 + 21 * math.cos(a), 148 + 18 * math.sin(a)) for a in np.linspace(0, tau, 30)], 1.8, "Hitam", 8), m.tube([(306, 52, 148), (330, 52, 122)], 2.4, "Hitam", 8)
    m.blob((262, 52, 122), (24, 23, 9), "Kain_Merah", 4, 20, 9), m.blob((240, 52, 158), (8, 22, 36), "Kain_Merah", 4, 20, 14)
    m.blob((262, 52, 150), (14, 19, 27), "Kain_Biru", 2.6, 22, 13), m.ball((268, 52, 188), (12, 11.5, 13), "Kulit", 20, 13), m.ball((264, 52, 193), (13.4, 12.8, 11), "Rambut", 20, 12)
    for s in (-1, 1):
        m.tube([(264, 52 + 18 * s, 164), (280, 52 + 22 * s, 146), (300, 52 + 16 * s, 152)], [5.4, 4.6, 3.6], "Kain_Biru", 11), m.ball((303, 52 + 16 * s, 153), (4.4, 4, 4), "Kulit", 12, 8)
    # Kaca belakang, tangga ke atap, dan lampu merah berbingkai.
    buntut = lambda y, z, out=0.0: (min([x for x in np.linspace(-385, -330, 80) if sisi(x, z) >= abs(y)] or [-385]) - out, y, z)
    m.tube(ring([buntut(y, z, 0.2) for y, z in bulat(-84, 84, 156, 228, 16)]), 2.4, "Hitam", 9)
    for y in (58, 82):
        m.tube([(-388, y, 74), (-393, y, 90), (-393, y, 236), (-384, y, 266), (-352, y, 280)], 1.9, "Logam", 9)
    for z in np.linspace(92, 236, 7):
        m.tube([(-393, 58, z), (-393, 82, z)], 1.5, "Logam", 8)
    for s in (-1, 1):
        for z, r, mat in ((134, 9.5, "Cat_Merah"), (112, 8.0, "Jeruk"), (92, 8.0, "Cat_Merah")):
            x, y = buntut(95 * s, z)[0], 92 * s
            m.tube([(x + 7, y, z), (x - 3.2, y, z)], r + 2.0, "Logam", 24), m.ball((x - 3.0, y, z), (3.0, r, r), mat, 22, 10)
    # Muka: kisi krom, lampu ganda, lampu kabut, dan lambang.
    m.box((366, -56, 82), (379, 56, 122), "Hitam", grain=0)
    for z in np.linspace(87, 117, 6):
        m.tube([muka(y, z, 1.4) for y in np.linspace(-55, 55, 13)], 1.3, "Logam", 8)
    m.tube(ring([muka(y, z, 1.6) for y, z in bulat(-58, 58, 81, 123, 10)]), 2.2, "Logam", 9)
    m.blob(muka(0, 102, 3.0), (2.0, 11, 8), "Cat_Merah", 2, 22, 12)
    for s in (-1, 1):
        for y, r in ((71, 9.6), (91, 8.4)):
            x = muka(y, 104)[0]
            m.tube([(x - 8, s * y, 104), (x + 2.2, s * y, 104)], r + 2.0, "Logam", 26), m.ball((x + 1.6, s * y, 104), (3.4, r, r), "Jendela_Senja", 24, 11)
        m.blob((muka(82, 86)[0] + 0.6, 82 * s, 86), (2.4, 15, 4.2), "Jeruk", 3.4, 18, 8)
        # Spion besar yang menggantung di depan, seperti tanduk.
        m.tube([(340, 96 * s, 246), (372, 108 * s, 250), (394, 118 * s, 238), (396, 120 * s, 222)], 1.9, "Hitam", 9)
        m.blob((396, 120 * s, 202), (5, 10, 19), "Hitam", 3.6, 20, 12), m.blob((391.8, 120 * s, 202), (1.4, 8.4, 17), "Logam", 3.6, 18, 10)
    # Bemper yang membelok ke samping, pelat nomor, dan knalpot.
    for end, sign in ((390, 1), (-392, -1)):
        for z in (62, 72):
            m.tube([(end - sign * (0 if abs(y) < 78 else 34 * ((abs(y) - 78) / 38) ** 1.8), y, z) for y in np.linspace(-116, 116, 27)], 6.0, "Logam", 12)
        a, b = sorted((end + sign * 5.4, end + sign * 7.0))
        m.box((a, -23, 59), (b, 23, 75), "Hitam", grain=0), m.box((a + sign * 0.5, -21.5, 60.5), (b + sign * 0.5, 21.5, 73.5), "Cat_Putih", grain=0)
        for y in np.linspace(-15.5, 15.5, 7):
            m.box((a + sign, y - 1.8, 63), (b + sign * 0.9, y + 1.8, 71), "Hitam", grain=0)
    m.tube([(-300, 62, 44), (-380, 62, 42), (-402, 62, 40)], 4.4, "Besi", 14)
    # Roda: ban berkembang, pelek dengan lubang, dan mur. Yang belakang ganda.
    for x in (-236, 214):
        for s in (-1, 1):
            for inner in ((0, 27) if x < 0 else (0,)):
                y = s * (101 - inner)
                m.lathe([(0, -10), (25, -10), (28, -12.5), (38, -13), (44, -10.5), (46, -6), (46, 6), (44, 10.5), (38, 13), (28, 12.5), (25, 10), (0, 10)], "Hitam", 44, (x, y, 46), 1)
                for k in range(30):
                    a = tau * k / 30
                    for dy, d in ((-6.5, 0.05), (0, -0.05), (6.5, 0.05)):
                        c, e = math.cos(a + d), math.sin(a + d)
                        m.beam((x + 45 * c, y + dy - 2.6, 46 + 45 * e), (x + 45 * c, y + dy + 2.6, 46 + 45 * e), 5.6, 3.6, "Hitam", (c, 0, e))
            y = s * 101
            m.lathe([(0, 6 * s), (22, 6 * s), (25, 11.5 * s), (24, 12.6 * s), (20, 9.5 * s), (11, 9.0 * s), (9.5, 14 * s), (6, 15.4 * s), (0, 15.8 * s)][::s], "Logam", 32, (x, y, 46), 1)
            for k in range(8):
                a = tau * k / 8
                m.ball((x + 15.5 * math.cos(a), y + 9.8 * s, 46 + 15.5 * math.sin(a)), (3.4, 1.0, 3.4), "Hitam", 12, 7), m.ball((x + 9.6 * math.cos(a + 0.4), y + 11 * s, 46 + 9.6 * math.sin(a + 0.4)), (1.5, 2.2, 1.5), "Besi", 8, 6)
    # Rak atap dan barang penumpang: koper, karung, kardus, dan terpal yang diikat.
    for z, w in ((272, 1.5), (282, 2.2)):
        m.tube(ring([(x, y, z) for x, y in bulat(-340, 120, -92, 92, 16, 5)]), w, "Logam", 9)
    for x in np.linspace(-324, 104, 6):
        for y in (-92, 92):
            m.tube([(x, y * 0.95, 256), (x, y, 282)], 1.8, "Logam", 8)
        m.tube([(x, -92, 272), (x, 92, 272)], 1.4, "Logam", 8)
    for x, y, a, b, h, mat in ((-292, -40, 30, 40, 38, "Kardus"), (-296, 44, 26, 36, 30, "Kain_Merah"), (-60, -46, 34, 32, 34, "Kardus"), (-70, 38, 38, 34, 28, "Kayu")):
        m.blob((x, y, 274 + h / 2), (a, b, h / 2), mat, 9, 30, 14)
        for d in (-0.45, 0.45):
            m.tube(ring([(x + a * d, y + u, 274 + h / 2 + v) for u, v in bulat(-b - 0.6, b + 0.6, -h / 2 - 0.6, h / 2 + 0.6, 4, 3)]), 0.8, "Rafia", 7)
    for x, y, r in ((-6, 10, 30), (40, -34, 28), (44, 42, 30)):
        m.blob((x, y, 274 + r * 0.55), (r, r * 0.86, r * 0.62), "Karung", 2.5, 28, 14, 0.25), m.blob((x + r * 0.92, y, 274 + r * 0.72), (6, 5, 6), "Karung", 2, 12, 8), m.tube(ring([(x + r * 0.84, y + 5 * math.cos(a), 274 + r * 0.7 + 5 * math.sin(a)) for a in np.linspace(0, tau, 14)]), 0.9, "Rafia", 6)
    rows = []
    for u in np.linspace(-1, 1, 19):
        row = []
        for v in np.linspace(-1, 1, 23):
            z = 274 + 44 * (1 - abs(u) ** 5) * (1 - abs(v) ** 5) + 2.6 * math.sin(u * 7 + v * 3) * (1 - v * v) + 1.8 * math.sin(v * 11 - u * 4) + 3
            row.append((-180 + 62 * u, 84 * v, z))
        rows.append(row)
    m.sheet(rows, "Terpal")
    for x in (-222, -180, -138):
        m.tube([(x, 92, 274)] + [(x + 3 * math.sin(v * 4), 84 * v, 274 + 44 * (1 - abs((x + 180) / 62) ** 5) * (1 - abs(v) ** 5) + 6.5) for v in np.linspace(1, -1, 15)] + [(x, -92, 274)], 1.1, "Rafia", 7)
    m.build(1.0)


MADE = {"bus": bus, "halaman": halaman, "seberang": seberang, "jurang": jurang, "lembah": lembah, "jembatan": jembatan, "titian": titian, "genteng": genteng, "keranjang": keranjang, "kecil": kecil}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    scene = list(bentuk.bpy.context.scene.objects)
    tiny = [o for o in scene if max(o.dimensions) < 12]
    if tiny:
        x = 0
        for obj in scene:
            obj.hide_render = obj not in tiny
        for obj in tiny:
            wide = max(obj.dimensions.x, obj.dimensions.y, 0.5)
            obj.location = (x + wide / 2, 0, 0)
            x += wide + 0.5
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_malam.png"), [], (x * 50, x * 62, x * 24), (x * 50, 0, 60), 40, (2200, 700))
    print("SELESAI")
