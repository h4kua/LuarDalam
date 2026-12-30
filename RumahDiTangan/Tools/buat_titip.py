"""Membuat semua benda bagian Titipan Tetangga: rak titipan dan papan jemuran di ruang Kirana, tiga barang pinjaman, pematang sawah, dan pagar jalan. Warganya dibuat buat_warga.py.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_titip.py -- semua   (atau nama fungsinya, dipisah koma)
Letaknya ada di denah.py (TITIP_*) dan RdtTitipRules.h. Tulisannya dari buat_papan_titip.py.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model
from buat_kampung import muka, tanah_di

rng = np.random.default_rng(2026)
TAU = 2 * math.pi


def rect(name, trim=3):
    x, y, w, h = denah.TITIP_TULISAN[name]
    # Petaknya dihitung dari atas gambar, sedangkan V di Blender dihitung dari bawah.
    return ((x + trim) / 2048, 1 - (y + h - trim) / 1024, (x + w - trim) / 2048, 1 - (y + trim) / 1024)


# ---- di ruang Kirana ----

def rak():
    """Rak kecil titipan Nenek di dinding kiri. Titik asalnya di lantai, di tengah sisi yang menempel dinding (X -600, Y 88)."""
    m = Model("SM_RakTitipan")
    for x in (3, 37):
        for y in (-24, 24):
            m.lathe([(1.6, 0), (2.5, 3), (2.1, 8), (2.1, 60)], "Kayu", 12, (x, y, 0))
    m.box((0, -25.5, 9), (39, 25.5, 11.8), "Kayu_Muda")
    m.box((0, -26, 59), (39.5, 26, 62), "Kayu_Muda")
    m.box((1, -24, 12), (2.4, 24, 59), "Papan")
    # Kain alas berenda di atasnya.
    rows = [[(39.8 - 0.5 * math.sin(j * 0.9), y, 62.4 - 6.5 * t - (1.4 * abs(math.sin(j * 0.75)) if t == 1 else 0)) for j, y in enumerate(np.linspace(-24, 24, 33))] for t in (0, 0.5, 1)]
    m.sheet(rows, "Kain_Putih")
    m.box((3, -24, 62), (39.8, 24, 62.5), "Kain_Putih")
    # Papan nama, menggantung di bibir raknya.
    m.box((39.2, -25, 41), (40.8, 25, 54.2), "Kayu", grain=1)
    m.picture((40.95, 0, 47.6), (0, -24, 0), (0, 0, 6.2), (1, 0, 0), "Titip", rect("rak"))
    # Kaleng biskuit isi benang di sudut bawah: rak Nenek tidak pernah kosong.
    m.lathe([(7, 11.8), (7, 21), (7.3, 21), (7.3, 23.4), (0, 24)], "Kaleng", 24, (12, -15, 0))
    m.hull((-4, -27, 0), (41, 27, 62))
    m.build(0.6)


def papan():
    """Papan jemuran di jendela dapur: bagian tetap di ambang, dan daun yang berayun naik di engselnya. Titik asal di engsel, sisi atas papan di Z 0."""
    m = Model("SM_PapanAmbang")
    for y in (-15, -5, 5, 15):
        m.box((-62, y - 4.7, -3.4), (-2.5, y + 4.7, 0), "Kayu_Muda", grain=0)
    for x in (-52, -12):
        m.box((x - 3, -20, -7), (x + 3, 20, -3.4), "Kayu")
    for s in (-1, 1):
        m.box((-62, s * 19.2 - 1, -3.4), (-2.5, s * 19.2 + 1, 2.6), "Kayu", grain=0)
        m.tube([(-0.5, s * 13 - 5, -1.6), (-0.5, s * 13 + 5, -1.6)], 1.5, "Besi", 10)
    m.build(0.5)
    m = Model("SM_PapanJemur")
    lip = lambda x: 3.5 * max(0.0, (x - 178) / 20) ** 2
    xs = [1.5, 60, 120, 178, 184, 190, 198]
    for i, y in enumerate((-15, -5, 5, 15)):
        m.tint = i * 0.23
        for a, b in zip(xs, xs[1:]):
            part = m.begin(grain=0, size=0)
            top = lambda x, q: (x, y + q, lip(x))
            low = lambda x, q: (x, y + q, lip(x) - 3.4)
            for pts, out in (((top(a, -4.7), top(b, -4.7), top(b, 4.7), top(a, 4.7)), (0, 0, 1)), ((low(a, -4.7), low(b, -4.7), low(b, 4.7), low(a, 4.7)), (0, 0, -1)),
                             ((top(a, 4.7), top(b, 4.7), low(b, 4.7), low(a, 4.7)), (0, 1, 0)), ((top(a, -4.7), top(b, -4.7), low(b, -4.7), low(a, -4.7)), (0, -1, 0))):
                muka(m, pts, out, "Kayu_Muda", part)
            if a == xs[0]:
                muka(m, (top(a, -4.7), top(a, 4.7), low(a, 4.7), low(a, -4.7)), (-1, 0, 0), "Kayu_Muda", part)
            if b == xs[-1]:
                muka(m, (top(b, -4.7), top(b, 4.7), low(b, 4.7), low(b, -4.7)), (1, 0, 0), "Kayu_Muda", part)
    m.tint = 0
    for x in (22, 100, 172):
        m.box((x - 3, -20, -7), (x + 3, 20, -3.4), "Kayu")
    for s in (-1, 1):
        for a, b in zip(xs, xs[1:]):
            m.beam((a, s * 19.2, lip(a) - 0.4), (b, s * 19.2, lip(b) - 0.4), 2, 6, "Kayu")
        # Jepit jemuran yang lupa diambil.
        for x in ((34, 41, 88) if s > 0 else (58, 131, 138)):
            for q in (-0.8, 0.8):
                m.box((x - 1.3, s * 19.2 + q - 0.5, -1.4), (x + 1.3, s * 19.2 + q + 0.5, 8.4), "Kain_Merah" if x % 2 else "Kain_Biru", turn=(0, q * 5), pivot=(x, s * 19.2, 3))
    m.build(0.5)


def barang():
    """Tiga barang titipan dalam ukuran sebenarnya."""
    # Rantang susun tiga. Titik asal di alasnya.
    m = Model("SM_Rantang")
    for i in range(3):
        z = i * 8.6
        m.lathe([(0, z + 0.2), (10.6, z + 0.2), (11.4, z + 1.2), (11.4, z + 7.6), (12, z + 8.2), (12, z + 8.8), (10.4, z + 8.8)], "Blirik", 32)
    m.lathe([(12.1, 25.6), (12.1, 27), (10.4, 28.6), (4, 30.2), (0, 30.4)], "Blirik", 32)
    m.ball((0, 0, 31.6), (1.8, 1.8, 1.5), "Kain_Merah", 14, 9)
    for s in (-1, 1):
        m.box((-1.4, s * 12.2 - 0.5, 1), (1.4, s * 12.2 + 0.5, 34), "Logam")
        for z in (8, 17, 25):
            m.box((-2, s * 11.9 - 0.8, z - 0.8), (2, s * 11.9 + 0.9, z + 0.8), "Logam")
    m.tube([(0, 12.2 * math.cos(a), 34 + 7 * math.sin(a)) for a in np.linspace(0, math.pi, 13)], 0.9, "Logam", 10)
    m.tube([(0, 5 * math.cos(a), 34 + 7.1) for a in np.linspace(0, math.pi, 2)], 1.7, "Kayu", 12)
    m.picture((12.35, 0, 13.0), (0, -5.2, 0), (0, 0, 2.7), (1, 0, 0), "Titip", rect("minah"))
    m.build(0.3)
    # Kentongan kecil, rebah sepanjang Y. Titik asal di porosnya, jadi menggelindingnya tinggal diputar.
    m = Model("SM_Kentongan")
    m.lathe([(0, -19), (6.4, -19), (7.8, -16), (7.8, 14), (6, 18), (3, 19.6), (0, 19.6)], "Kayu", 24, (0, 0, 0), 1)
    for y in (-15.4, 13.4):
        m.lathe([(8.05, y - 1.1), (8.25, y), (8.05, y + 1.1)], "Rotan", 24, (0, 0, 0), 1)
    m.box((6.4, -11, -1.1), (7.98, 10, 1.1), "Hitam")
    m.tube([(0, 19.2, 0), (3, 23, 1.4), (0.5, 26.4, 2.2), (-3, 23, 0.8), (0, 19.2, 0)], 0.7, "Rotan", 7)
    m.picture((0, 1, -8.32), (0, -5.2, 0), (2.7, 0, 0), (0, 0, -1), "Titip", rect("ronda"))
    m.build(0.4)
    # Layangan Ucup. Titik asal di simpul talinya, mukanya menghadap X-. Di punggungnya ada tulisan Kirana.
    m = Model("SM_LayanganUcup")
    top, low, left, right, mid = (np.array(p, float) for p in ((0, 0, 44), (0, 0, -38), (4, -36, 12), (4, 36, 12), (-2, 0, 12)))
    for tri, mat in (((top, left, mid), "Kain_Biru"), ((top, mid, right), "Kain_Emas"), ((mid, left, low), "Kain_Emas"), ((mid, low, right), "Kain_Biru")):
        for order in (tri, tri[::-1]):
            m.poly([tuple(p) for p in order], mat, m.begin(size=0))
    m.tube([top, mid, low], 0.8, "Bambu", 7)
    m.tube([left, mid, right], 0.7, "Bambu", 7)
    m.picture((3.9, 0, 8), (0, -12.6, 0), (0, 0, 12.5), (1, 0, 0), "Titip", rect("janji"))
    for y, z in ((-10, 21), (10, 21), (0, -3)):
        m.box((3.8, y - 2, z - 1), (4.15, y + 2, z + 1), "Lakban")
    tail = [np.array((3 * math.sin(t * 7), 6 * math.sin(t * 9), -38 - 58 * t)) for t in np.linspace(0, 1, 20)]
    m.tube(tail, 0.6, "Rotan", 6)
    for i, p in enumerate(tail[3::4]):
        m.sheet([[tuple(p + (0, -7, 2)), tuple(p), tuple(p + (0, 7, 2))], [tuple(p + (0, -7, -4)), tuple(p + (0, 0, -1)), tuple(p + (0, 7, -4))]], ("Kain_Merah", "Kain_Putih", "Kain_Emas")[i % 3])
    m.build(0)


def surat():
    """Kertas dari tutup rantang dan papan daftar jaga."""
    m = Model("SM_SuratMinah")
    m.box((-0.25, -14, 0), (0.05, 14, 29), "Kertas")
    m.picture((0.15, 0, 14.5), (0, -13.8, 0), (0, 0, 14.3), (1, 0, 0), "Titip", rect("surat"))
    m.build(0)
    m = Model("SM_CatatanKunci")
    m.box((-0.2, -13, 0), (0.05, 13, 20.2), "Kertas")
    m.picture((0.12, 0, 10.1), (0, -12.8, 0), (0, 0, 9.95), (1, 0, 0), "Titip", rect("kunci"))
    m.build(0)
    m = Model("SM_PapanJaga")
    m.box((-2, -49, -33), (0.6, 49, 33), "Kayu")
    m.picture((0.8, 0, 0), (0, -45, 0), (0, 0, 29.2), (1, 0, 0), "Titip", rect("jaga"))
    m.lathe([(1.2, -4), (1.2, 4)], "Putih", 10, (3, 30, -31), 1)
    m.box((0.6, 20, -33.6), (5, 40, -32.2), "Kayu")
    m.build(0.4)


# ---- di kampung ----

def daun_pagar():
    """Satu daun pintu pagar barat, sebelum lebar 58. Titik asal di engselnya, daunnya ke arah Y+. Daun seberangnya diputar setengah lingkaran."""
    m = Model("SM_DaunPagar")
    for i in range(5):
        y = 6 + i * 11.4
        high = 104 + 7 * math.sin(math.pi * (i + 0.5) / 5)
        m.tint = i * 0.17
        m.box((-1.4, y - 4, 9), (1.4, y + 4, high), "Cat_Putih", grain=2)
        m.prism([(high, -1.4), (high, 1.4), (high + 5, 0.4), (high + 5, -0.4)], 1, y - 4, y + 4, "Cat_Putih")
    m.tint = 0
    for z in (28, 84):
        m.box((-4, 1, z - 4), (-1.4, 56, z + 4), "Cat_Putih", grain=1)
        m.box((-5.2, -3, z - 1.6), (-4, 16, z + 1.6), "Besi")
        m.lathe([(2, z - 5), (2, z + 5)], "Besi", 12, (0, -1.5, 0))
    m.beam((-2.8, 5, 30), (-2.8, 53, 82), 7, 2, "Cat_Putih", (1, 0, 0))
    m.build(0.6)
    m = Model("SM_Selot")
    # Palang kayu yang melintang di kedua daun. Titik asal di tengahnya.
    m.box((-2, -26, -3.4), (2, 26, 3.4), "Kayu", grain=1)
    for y in (-17, 17):
        m.tube([(3, y, -6), (-4.6, y, -6), (-4.6, y, 6), (3, y, 6)], 0.9, "Besi", 8)
    m.build(0.5)


def tikar():
    """Tikar pandan di pos ronda. Titik asal di tengah alasnya."""
    m = Model("SM_TikarRonda")
    n = 14
    for i in range(n):
        x0, x1 = -52 + i * 104 / n, -52 + (i + 1) * 104 / n
        m.box((x0, -78, 0), (x1 - 0.4, 78, 1.0), ("Rotan", "Rotan", "Kain_Merah", "Rotan", "Rotan", "Bambu")[i % 6], grain=1)
    for s in (-1, 1):
        for i in range(26):
            x = -50 + i * 4
            m.tube([(x, s * 77, 0.7), (x + rng.uniform(-1, 1), s * 82, 0.4)], 0.5, "Rotan", 5)
    m.build(0.2)


def palang():
    """Palang ronda merah putih di ujung jalan: malam ini kampungnya ditutup. Titik asal di jalan, melintang sepanjang Y."""
    m = Model("SM_PalangRonda")
    for y in (-150, 150):
        m.box((-6, y - 6, -40), (6, y + 6, 92), "Bambu")
        m.box((-9, y - 9, 92), (9, y + 9, 97), "Kayu")
    n = 10
    for i in range(n):
        a, b = -168 + i * 336 / n, -168 + (i + 1) * 336 / n
        m.lathe([(5.2, a), (5.2, b)], "Kain_Merah" if i % 2 else "Cat_Putih", 14, (-11, 0, 76), 1)
    m.lathe([(0, 168), (5.2, 168)][::-1], "Cat_Putih", 14, (-11, 0, 76), 1)
    m.lathe([(0, -168), (5.2, -168)], "Kain_Merah", 14, (-11, 0, 76), 1)
    m.lathe([(0, 0), (7, 0), (8.5, 3), (8.5, 15), (6, 19), (0, 20)], "Jendela_Senja", 14, (0, 150, 97))
    m.lathe([(9.4, 18), (3, 26), (0, 26.6)], "Besi", 14, (0, 150, 97))
    m.hull((-14, -170, -40), (10, 170, 120))
    m.build(0.6)


def pagar_jalur():
    """Pagar bambu rendah di kiri kanan jalan yang boleh dilewati, mengikuti tinggi tanahnya. Koordinat dunia, titik asal di asal dunia."""
    m = Model("SM_PagarJalur")
    wide, step = 38.0, 74.0
    count = 0
    for k, (ax, ay, bx, by, r) in enumerate(denah.TITIP_JALUR[:10]):
        ring = r + wide
        long, turn = math.hypot(bx - ax, by - ay), math.atan2(by - ay, bx - ax)
        path = []
        for t in np.arange(0, long, 12):
            path.append((ax + math.cos(turn) * t + math.sin(turn) * ring, ay + math.sin(turn) * t - math.cos(turn) * ring))
        for a in np.arange(-90, 90, math.degrees(12 / ring)):
            path.append((bx + math.cos(turn + math.radians(a)) * ring, by + math.sin(turn + math.radians(a)) * ring))
        for t in np.arange(0, long, 12):
            path.append((bx - math.cos(turn) * t - math.sin(turn) * ring, by - math.sin(turn) * t + math.cos(turn) * ring))
        for a in np.arange(90, 270, math.degrees(12 / ring)):
            path.append((ax + math.cos(turn + math.radians(a)) * ring, ay + math.sin(turn + math.radians(a)) * ring))

        def free(x, y):
            for j, (cx, cy, dx, dy, q) in enumerate(denah.TITIP_JALUR):
                t = min(max(((x - cx) * (dx - cx) + (y - cy) * (dy - cy)) / ((dx - cx) ** 2 + (dy - cy) ** 2), 0), 1)
                if j != k and math.hypot(x - cx - (dx - cx) * t, y - cy - (dy - cy) * t) < q + wide - 3:
                    return False
            if x > -916 and y < 775 or x < -1735:
                # Ujung jalan ditutup palang ronda. Di sebelah sawah, yang menahan bibir pematangnya.
                return x < -1735 and y < -300 and not (-2070 < x < -1780 and y < -900)
            if math.hypot(x - denah.TITIP_BANGKU[0], y - denah.TITIP_BANGKU[1]) < 175 or (-1650 < x < -1335 and -330 < y < 0):
                return False
            # Tiang gapura sudah menjadi pagarnya sendiri.
            return not (abs(x - denah.GAPURA[0]) < 46 and abs(abs(y - denah.GAPURA[1]) - 205) < 46)

        run = []
        for q in path + [None]:
            if q is not None and free(*q):
                run.append(np.array(q))
                continue
            if len(run) * 12 > 50:
                gone = np.concatenate([[0], np.cumsum([np.linalg.norm(b - a) for a, b in zip(run, run[1:])])])
                n = max(1, round(gone[-1] / step))
                spots = [np.array([np.interp(d, gone, [p[c] for p in run]) for c in (0, 1)]) for d in np.linspace(0, gone[-1], n + 1)]
                feet = [np.array((*p, tanah_di(*p))) for p in spots]
                for i, f in enumerate(feet):
                    m.tint = rng.random()
                    top = f + (rng.uniform(-2, 2), rng.uniform(-2, 2), 50 + rng.uniform(-3, 5))
                    m.tube([f - (0, 0, 22), top], 3.3, "Bambu", 9)
                    m.lathe([(3.5, -1), (3.9, 0), (3.5, 1)], "Bambu", 9, tuple(f + (top - f) * 0.62))
                    count += 1
                for a, b in zip(feet, feet[1:]):
                    way = (b - a) / max(1.0, np.linalg.norm(b - a))
                    for z in (18, 38):
                        m.tint = rng.random()
                        m.tube([a - way * 6 + (0, 0, z + rng.uniform(-2, 2)), (a + b) / 2 + (0, 0, z - 1), b + way * 6 + (0, 0, z + rng.uniform(-2, 2))], 2.2, "Bambu", 8)
                    if rng.random() < 0.22:
                        p = a + (b - a) * 0.5
                        m.sheet([[tuple(p + (0, 0, 40) + way * u) for u in (-9, 0, 9)], [tuple(p + (rng.uniform(1, 3), rng.uniform(1, 3), 27) + way * u) for u in (-8, 0, 8)], [tuple(p + (2, 2, 14) + way * u) for u in (-9, 0, 9)]], ("Kain_Merah", "Kain_Putih", "Batik")[int(rng.integers(3))])
            run = []
    m.tint = 0
    print("PAGAR", count, "tiang")
    m.build(0)


def sawah():
    """Pematang yang bisa dilompati dan petak lumpur di antaranya. Koordinat dunia, titik asal di asal dunia. Memberi titik padi ke denah lewat titip_padi.json."""
    import json
    m = Model("SM_SawahTitip")
    y0, y1 = denah.TITIP_PETAK
    mid, half = denah.TITIP_Y, denah.TITIP_LEBAR
    # Air dan lumpurnya, lalu galengan di keempat tepi tiap petak.
    for index, (x0, x1, top) in enumerate(denah.TITIP_LUMPUR):
        part = m.begin(size=0)
        xs, ys = np.linspace(x0, x1, 9), np.linspace(y0, y1, 9)
        for i in range(8):
            for j in range(8):
                muka(m, ((xs[i], ys[j], top), (xs[i + 1], ys[j], top), (xs[i + 1], ys[j + 1], top), (xs[i], ys[j + 1], top)), (0, 0, 1), "Sawah_Air", part)
        for y, s in ((y0, -1), (y1, 1)):
            wall = m.begin(size=0)
            line = np.linspace(x0, x1, 10)
            for a, b in zip(line, line[1:]):
                bump = lambda x: top + 11 + 2.4 * math.sin(x * 0.031 + index)
                deep = lambda x: min(tanah_di(x, y + s * 44), tanah_di(x, y)) - 30
                muka(m, ((a, y - s * 6, top - 5), (b, y - s * 6, top - 5), (b, y, bump(b)), (a, y, bump(a))), (0, -s, 0.5), "Tanah_Gelap", wall)
                muka(m, ((a, y, bump(a)), (b, y, bump(b)), (b, y + s * 22, bump(b)), (a, y + s * 22, bump(a))), (0, 0, 1), "Rumput_Galengan", wall)
                muka(m, ((a, y + s * 22, bump(a)), (b, y + s * 22, bump(b)), (b, y + s * 40, deep(b)), (a, y + s * 40, deep(a))), (0, s, 0.3), "Rumput_Galengan", wall)
    edges = [(denah.TITIP_LUMPUR[0][0], None, denah.TITIP_LUMPUR[0][2])] + [(b[0], a[2], b[2]) for a, b in zip(denah.TITIP_LUMPUR, denah.TITIP_LUMPUR[1:])] + [(denah.TITIP_LUMPUR[-1][1], denah.TITIP_LUMPUR[-1][2], None)]
    for x, west, east in edges:
        wall = m.begin(size=0)
        top = max(west or 0, east or 0) + 11
        line = np.linspace(y0 - 22, y1 + 22, 12)
        for a, b in zip(line, line[1:]):
            low = lambda y, side, wet: (wet - 6) if wet is not None else tanah_di(x + side * 40, y) - 30
            for side, wet in ((-1, west), (1, east)):
                foot = 9 if wet is not None else 34
                muka(m, ((x + side * 13, a, top), (x + side * 13, b, top), (x + side * (13 + foot), b, low(b, side, wet)), (x + side * (13 + foot), a, low(a, side, wet))), (side, 0, 0.4), "Rumput_Galengan" if wet is None else "Tanah_Gelap", wall)
            muka(m, ((x - 13, a, top), (x + 13, a, top), (x + 13, b, top), (x - 13, b, top)), (0, 0, 1), "Rumput_Galengan", wall)
        for y, s in ((line[0], -1), (line[-1], 1)):
            low = min(tanah_di(x, y), tanah_di(x, y + s * 20)) - 30
            foot = y + s * 18 * (top - low) / (top - low + 1)
            muka(m, ((x - 13, y, top), (x + 13, y, top), (x + 18, foot, low), (x - 18, foot, low)), (0, s, 0.3), "Rumput_Galengan", wall)
            for side in (-1, 1):
                muka(m, ((x + side * 13, y, top), (x + side * 18, foot, low), (x + side * 13, y - s * 22, low), (x + side * 13, y - s * 22, top)), (side, 0, 0.1), "Rumput_Galengan", wall)

    def mound(xa, xb, ya, yb, top, deep, seed):
        """Gundukan tanah berumput: sisi atasnya rata, sisinya melebar ke bawah."""
        own = np.random.default_rng(seed)
        n, k = 26, 4
        cx, cy, hx, hy = (xa + xb) / 2, (ya + yb) / 2, (xb - xa) / 2, (yb - ya) / 2
        ring = []
        for i in range(n * 4):
            a = TAU * i / (n * 4)
            c, s = math.cos(a), math.sin(a)
            # Persegi panjang bersudut bulat.
            u = 1 / max(abs(c) ** 7 + abs(s) ** 7, 1e-9) ** (1 / 7)
            ring.append((c * u, s * u))
        wob = own.uniform(0, TAU, 4)
        rows = []
        for t in np.linspace(0, 1, k + 1):
            grow = 1.5 + 17 * t ** 0.8
            z = top - 1.2 * (t > 0) - (top - deep) * t
            # Rumputnya menjuntai tidak rata melewati bibir tanah.
            hang = lambda i: (7 * math.sin(i * 1.13 + wob[2]) + 5 * math.sin(i * 2.71 + wob[3]) + 3 * math.sin(i * 5.3)) * (0.9 if 0.2 < t < 0.3 else 0.0)
            rows.append([(cx + q * hx + np.sign(q) * abs(q) ** 3 * (grow + 2.6 * math.sin(i * 0.7 + wob[0]) * t), cy + p * hy + np.sign(p) * abs(p) ** 3 * (grow + 2.6 * math.sin(i * 0.9 + wob[1]) * t), z + hang(i)) for i, (q, p) in enumerate(ring)])
        side, cap = m.begin(size=0), m.begin(size=0)
        for j in range(k):
            for i in range(len(ring)):
                e = (i + 1) % len(ring)
                q, p = ring[i]
                muka(m, (rows[j][i], rows[j][e], rows[j + 1][e], rows[j + 1][i]), (q / hx, p / hy, 0.004), "Rumput_Galengan" if j == 0 else "Tanah", side)
        for i in range(len(ring)):
            e = (i + 1) % len(ring)
            muka(m, (rows[0][i], rows[0][e], (cx, cy, top)), (0, 0, 1), "Rumput_Galengan", cap)
        for _ in range(int((hx + hy) / 16)):
            a = own.uniform(0, TAU)
            i = int(a / TAU * len(ring))
            q = np.array(rows[2][i])
            r = own.uniform(5, 11)
            m.blob(tuple(q), (r, r * 0.9, r * 0.7), "Batu", jitter=0.2)
        m.hull((xa, ya, deep), (xb, yb, top))

    level = lambda x: min([w for a, b, w in denah.TITIP_LUMPUR if a - 5 <= x < b] or [tanah_di(x, mid) - 20])
    for i, (xa, xb, top) in enumerate(denah.TITIP_PEMATANG):
        deep = min(level(xa + 1), level(xb - 1), level((xa + xb) / 2)) - 24
        mound(xa, xb, mid - half, mid + half, top, deep, 70 + i)
        # Patok bambu berbendera di tepi timurnya: ke sinilah lompatannya.
        if i < 4:
            m.tube([(xb - 14, mid + half - 8, top - 10), (xb - 12, mid + half - 7, top + 62)], 1.8, "Bambu", 8)
            m.sheet([[(xb - 12, mid + half - 7, top + 60), (xb + 6, mid + half - 6, top + 55)], [(xb - 12, mid + half - 7, top + 47), (xb + 5, mid + half - 5, top + 50)]], "Kain_Merah" if i < 2 else "Kain_Emas")
    # Dua undakan dari jalan ke pematang pertama.
    for k, (a, b, top) in enumerate(((-912, -868, 112), (-957, -908, 139))):
        mound(-1968, -1846, a, b, top, 60, 90 + k)
    # Dasar lumpur, kalau-kalau ada yang lolos dari aturannya.
    for x0, x1, top in denah.TITIP_LUMPUR:
        m.hull((x0, y0, top - 90), (x1, y1, top - 40))
        for y, s in ((y0, -1), (y1, 1)):
            m.hull((x0, min(y - s * 4, y + s * 26), top - 90), (x1, max(y - s * 4, y + s * 26), top + 10))
    m.build(0)
    rice = []
    own = np.random.default_rng(31)
    for x0, x1, top in denah.TITIP_LUMPUR:
        for x in np.arange(x0 + 78, x1 - 60, 122):
            for y in (y0 + 62, y1 - 62):
                rice.append((round(float(x + own.uniform(-10, 10)), 1), round(float(y + own.uniform(-4, 4)), 1), top))
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "titip_padi.json"), "w") as file:
        json.dump(rice, file)


MADE = (rak, papan, barang, surat, daun_pagar, tikar, palang, pagar_jalur, sawah)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for f in MADE:
        if which == "semua" or f.__name__ in which.split(","):
            f()
    x = 0
    for obj in list(bentuk.bpy.context.scene.collection.objects):
        if obj.name in ("SM_PagarJalur", "SM_SawahTitip") and which not in ("sawah", "pagar_jalur"):
            bentuk.bpy.data.objects.remove(obj)
            continue
        wide = max(obj.dimensions.x, 0.3)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        obj.location = (x + wide / 2 - off, 0, 0)
        x += wide + 0.35
    if x:
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_titip.png"), [], (x * 50 + 160, x * 62 + 100, x * 26 + 120), (x * 50, 0, 50), 42, (2000, 800))
    print("SELESAI")
