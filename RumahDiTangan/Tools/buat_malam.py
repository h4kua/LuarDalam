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
    # Bus malam: badan kotak, moncong tumpul ke +X, lampu dalamnya masih menyala.
    m = Model("SM_Bus")
    m.box((-380, -118, 62), (372, 118, 150), "Cat_Biru", grain=0), m.box((-382, -120, 96), (374, 120, 108), "Cat_Putih", grain=0)
    m.box((-380, -118, 236), (366, 118, 262), "Cat_Biru", grain=0), m.blob((-8, 0, 262), (372, 112, 12), "Cat_Putih", 7, 28, 8)
    m.box((-370, -112, 150), (356, 112, 236), "Lampion_Nyala", grain=0)
    for k in range(9):
        x = -374 + k * 90.5
        for s in (-1, 1):
            m.box((x, 111 * s - 5, 148), (x + 13, 111 * s + 5, 238), "Cat_Biru", grain=0)
    # Kaca belakang dan depan, pintu di sisi kiri dekat depan.
    m.box((-378, -92, 150), (-368, 92, 156), "Cat_Biru", grain=0), m.box((-378, -5, 150), (-368, 5, 236), "Cat_Biru", grain=0)
    m.box((356, -112, 146), (368, 112, 154), "Cat_Putih", grain=0), m.box((356, -4, 150), (366, 4, 236), "Hitam", grain=0)
    m.box((250, 117, 58), (330, 122, 234), "Cat_Putih", grain=0), m.box((258, 121, 142), (286, 124, 226), "Lampion_Nyala", grain=0), m.box((294, 121, 142), (322, 124, 226), "Lampion_Nyala", grain=0)
    m.box((-392, -112, 56), (-378, 112, 76), "Logam", grain=0), m.box((370, -112, 56), (386, 112, 78), "Logam", grain=0)
    for s in (-1, 1):
        m.ball((-383, 92 * s, 122), (4, 13, 9), "Cat_Merah", 14, 8), m.ball((376, 84 * s, 122), (6, 15, 15), "Lampion_Nyala", 18, 10)
        for x in (-236, 226):
            m.tube([(x, 84 * s, 46), (x, 116 * s, 46)], 46, "Hitam", 26)
            m.tube([(x, 114 * s, 46), (x, 119 * s, 46)], 22, "Logam", 18)
    # Barang di atap, diikat.
    for x, y, w, h, mat in ((-250, -30, 60, 34, "Kardus"), (-170, 40, 48, 42, "Kain_Merah"), (-90, -20, 66, 30, "Kardus"), (0, 30, 50, 38, "Kain_Hijau")):
        m.box((x - w / 2, y - w / 2, 270), (x + w / 2, y + w / 2, 270 + h), mat, grain=0)
    m.tube([(-290, -60, 274), (-170, 0, 318), (-60, 0, 312), (40, 50, 274)], 1.6, "Kayu", 6)
    m.build(2.0)


MADE = {"bus": bus, "halaman": halaman, "seberang": seberang, "jurang": jurang, "jembatan": jembatan, "titian": titian, "genteng": genteng, "keranjang": keranjang, "kecil": kecil}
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
