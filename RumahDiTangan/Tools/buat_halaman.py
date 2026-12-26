"""Membuat halaman Nenek: tanah berbukit, pohon, semak, rumput, bunga, jemuran, dan kotak surat.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_halaman.py -- tanah|tanaman|barang
"""
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model, make_object, export, ramp, select

rng = np.random.default_rng(11)


def noise(x, y, size, seed):
    """Gelombang acak yang halus, cukup untuk bukit dan warna tanah."""
    r = np.random.default_rng(seed)
    out = 0
    for k in range(5):
        a, p = r.uniform(0, 2 * math.pi), r.uniform(0, 2 * math.pi, 2)
        f = 2 * math.pi / size * r.uniform(0.7, 1.5)
        out = out + np.sin((x * math.cos(a) + y * math.sin(a)) * f + p[0] + 1.3 * np.sin((x * math.sin(a) - y * math.cos(a)) * f * 0.6 + p[1]))
    return out / 5


def path_y(x):
    return 26 * np.sin(x * 0.0042 + 0.6) * ramp(-300, 100, x) * ramp(2300, 1900, x)


def height(x, y):
    """Datar di tempat bermain, naik menjadi bukit di sekelilingnya."""
    # Lembah di selatan mendorong kaki bukitnya mundur.
    band = ramp(-150, 220, x) * ramp(3050, 2700, x)
    out_y = np.maximum(np.maximum(-y - 900 - 2380 * band, y - denah.DATAR_Y), 0)
    out_x = np.maximum(np.maximum(-900 - x, x - 3300), 0)
    far = np.hypot(out_x, out_y)
    hill = 900 * (1 - np.exp(-(far / 3800) ** 1.6)) * (1.0 + 0.55 * noise(x, y, 7000, 3)) + 110 * noise(x, y, 2100, 5) * ramp(0, 1500, far)
    return hill + 5 * noise(x, y, 420, 8) * ramp(0, 300, far)


def kisi():
    """Garis kisi tanah: rapat di tengah, renggang di kejauhan."""
    line = lambda a, b, fine, wide: np.concatenate([a - np.cumsum(wide)[::-1], np.arange(a, b + 1, fine), b + np.cumsum(wide)])
    wide = 60 * 1.13 ** np.arange(1, 32)
    # Rapat sampai lereng di luar gerbang, karena adegan penutup melihatnya dari dekat.
    # Lereng atas agak rapat juga: di sana ada pohon oranye yang jadi tujuan seluruh permainan.
    xs = line(-900, 5200, 42, wide)
    # Jalan kampung dan sawahnya juga butuh kisi yang tidak terlalu renggang.
    xs = np.concatenate([-5920 - np.cumsum(wide)[::-1], np.arange(-5920, -920, 80), xs[(xs > -921) & (xs <= 5200)], np.arange(5290, denah.PUNCAK[0] + 900, 90), denah.PUNCAK[0] + 900 + np.cumsum(wide)])
    ys = np.concatenate([-5712 - np.cumsum(wide)[::-1], np.arange(-5712, -3312, 100), np.arange(-3312, denah.DATAR_Y + 1, 36), np.arange(denah.DATAR_Y + 90, 5700, 100), 5700 + np.cumsum(wide)])
    return xs, ys


def tanah():
    xs, ys = kisi()
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    z = height(gx, gy) + np.vectorize(denah.tinggi_lembah)(gx, gy)
    points = np.stack([gx, gy, z], -1).reshape(-1, 3)
    n, m = len(xs), len(ys)
    a = (np.arange(n - 1)[:, None] * m + np.arange(m - 1)).ravel()
    faces = np.stack([a, a + 1, a + m + 1, a + m], 1)
    x, y = points[:, 0], points[:, 1]
    edge = np.abs(y - path_y(x)) + 16 * noise(x, y, 170, 21) + 9 * noise(x, y, 60, 22)
    # Jalannya berakhir di tanah lapang kecil di bawah pohon oranye.
    top, east = np.hypot(x - denah.PUNCAK[0], y - denah.PUNCAK[1]) + 30 * noise(x, y, 260, 25), denah.PUNCAK[0]
    path = np.maximum(ramp(118, 70, edge) * ramp(-700, -560, x) * ramp(east + 90, east - 90, x), ramp(430, 330, top))
    # Jalan kampung menyambung dari ujung barat jalan setapak sampai pelataran balai.
    side = np.array([denah.ke_jalan_kampung(a, b) for a, b in zip(x, y)]) + 20 * noise(x, y, 210, 26) + 9 * noise(x, y, 70, 27)
    path = np.maximum(path, np.maximum(ramp(150, 84, side) * ramp(-600, -720, x), ramp(620, 470, np.hypot(x - denah.BALAI[0], y - denah.BALAI[1]) + 40 * noise(x, y, 260, 28))))
    side = np.array([denah.ke_cabang(a, b) for a, b in zip(x, y)]) + 14 * noise(x, y, 150, 23) + 8 * noise(x, y, 60, 24)
    path = np.maximum(path, ramp(96, 54, side))
    side = np.array([denah.ke_jalan_lembah(a, b) for a, b in zip(x, y)]) + 14 * noise(x, y, 150, 23) + 8 * noise(x, y, 60, 24)
    path = np.maximum(path, ramp(96, 54, side))
    # Dasar sungai dan tebingnya yang curam tidak berumput.
    path = np.maximum(path, np.array([denah.sungai(a, b) if denah.di_lembah(a, b) else 0.0 for a, b in zip(x, y)]))
    # Tinggi lereng di luar gerbang untuk level.py: petak 50 cm mulai dari BUKIT di denah.py.
    x0, x1, y0, y1 = denah.BUKIT
    hx, hy = np.meshgrid(np.arange(x0, x1 + 1, 50), np.arange(y0, y1 + 1, 50), indexing="ij")
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "bukit.json"), "w") as file:
        json.dump(np.round(height(hx, hy), 1).tolist(), file)
    corner = faces.ravel()
    uv0 = points[corner][:, :2] * 0.01
    uv1 = np.stack([np.zeros(len(corner)), path[corner]], 1)
    export(make_object("SM_Tanah", points, faces, "Rumput", uv0, uv1))

    # Bekas tempat rumah: tanah gembur dengan bibir yang terangkat.
    q = np.linspace(-1, 1, 61)
    r = np.linspace(-1, 1, 31)
    gx, gy = np.meshgrid(q * 640, r * 292, indexing="ij")
    edge = np.minimum(640 - np.abs(gx), 292 - np.abs(gy))
    z = 1.2 + 15 * np.exp(-((edge - 34) / 20) ** 2) * (1 + 0.5 * noise(gx, gy, 90, 31)) + 2.5 * noise(gx, gy, 60, 33) * ramp(20, 60, edge) - 6 * ramp(16, 0, edge)
    points = np.stack([gx, gy, z], -1).reshape(-1, 3)
    a = (np.arange(60)[:, None] * 31 + np.arange(30)).ravel()
    faces = np.stack([a, a + 1, a + 32, a + 31], 1)
    uv = points[faces.ravel()][:, :2] * 0.01
    export(make_object("SM_Bekas", points, faces, "Tanah", uv, np.zeros_like(uv)))


def foliage(name, centers, long, count, mats, trunk=None, blossoms=0):
    """Mahkota daun: gumpalan gelap di dalam, helai daun di luar."""
    m = Model(name)
    if trunk:
        trunk(m)
    for c, r in centers:
        m.tint = 0.0
        m.blob(c, np.array(r) * 0.66, "Daun_Gelap", 2.2, 14, 9, 0.35)
    solid = m.build(bevel=0, save=False)
    pts, faces, slots, uv0, uv1 = [], [], [], [], []
    weight = np.array([np.prod(r) ** (2 / 3) for _, r in centers])
    for (c, r), share in zip(centers, weight / weight.sum()):
        c, r = np.array(c, float), np.array(r, float)
        for _ in range(int(count * share)):
            d = rng.normal(size=3)
            d /= np.linalg.norm(d)
            root = c + d * r * rng.uniform(0.62, 1.0)
            if any(np.linalg.norm((root - np.array(o)) / np.array(s)) < 0.60 for o, s in centers):
                continue
            aim = d + rng.normal(0, 0.55, 3) + (0, 0, -0.15)
            aim /= np.linalg.norm(aim)
            side = np.cross(aim, d + rng.normal(0, 0.35, 3))
            side /= np.linalg.norm(side)
            up = np.cross(side, aim)
            up *= np.sign(up @ d) or 1
            l = long * rng.uniform(0.7, 1.25)
            w = l * 0.27
            base = len(pts)
            pts += [root, root + aim * l * 0.42 + side * w + up * l * 0.02, root + aim * l * 0.42 + up * l * 0.10, root + aim * l * 0.42 - side * w + up * l * 0.02, root + aim * l - up * l * 0.10]
            tone = float(np.clip(0.30 + 0.45 * d[2] + rng.normal(0, 0.18), 0, 1))
            quads = [(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3)]
            tex = [(0.5, 0), (1, 0.42), (0.5, 0.42), (0, 0.42), (0.5, 1)]
            # Satu muka saja: bahannya dua sisi.
            for q in quads:
                faces.append(tuple(base + i for i in q))
                slots.append(mats[0])
                uv0 += [(tex[i][0] * 0.25, tex[i][1] * 0.5) for i in q]
                uv1 += [(0, tone)] * 3
    obj = make_object(name + "_daun", pts, faces, slots, uv0, uv1)
    extra = [solid, obj]
    if blossoms:
        f = Model("bunga")
        for _ in range(blossoms):
            c, r = centers[rng.integers(len(centers))]
            d = rng.normal(size=3)
            d[2] = abs(d[2]) * 0.8
            d /= np.linalg.norm(d)
            p = np.array(c) + np.array(r) * d * 1.02
            flower_head(f, p, d, rng.uniform(4, 6), mats[1], 5)
        extra.append(f.build(bevel=0, save=False))
    select(extra, solid)
    bentuk.bpy.ops.object.join()
    solid.name = name
    export(solid, [((-18, -18, 0), (18, 18, 230))] if trunk else [])
    return solid


def flower_head(m, at, normal, size, mat, petals=8, middle="Jepit"):
    n = np.array(normal, float)
    n /= np.linalg.norm(n)
    u = np.cross(n, (0.3, 0.2, 0.9))
    u /= np.linalg.norm(u)
    v = np.cross(n, u)
    turn = rng.uniform(0, 6)
    for i in range(petals):
        a = 2 * math.pi * i / petals + turn
        d = math.cos(a) * u + math.sin(a) * v
        s = np.cross(n, d)
        w = size * 1.9 / petals
        root, mid, tip = at + d * size * 0.15, at + d * size * 0.65 + n * size * 0.16, at + d * size * 1.05 + n * size * 0.05
        m.tint = rng.random()
        for order in ((root, mid + s * w, tip, mid - s * w),):
            m.poly([tuple(p) for p in order], mat, m.begin(grain=0, size=0.01))
            m.poly([tuple(p) for p in order[::-1]], mat, m.begin(grain=0, size=0.01))
    m.ball(tuple(at + n * size * 0.08), (size * 0.24,) * 3, middle, 10, 6)


def trunk(high, lean, thick):
    def make(m):
        top = np.array((lean, lean * 0.4, high))
        path = [np.array((0, 0, -12.0))]
        for t in np.linspace(0.08, 1, 8):
            path.append(top * t + (9 * math.sin(t * 5), 7 * math.sin(t * 4 + 1), 0))
        m.tube(path, thick * np.array([1.7, 1.25, 1.02, 0.95, 0.9, 0.84, 0.78, 0.7, 0.55]), "Kulit_Kayu", 16)
        for k in range(6):
            a = 2 * math.pi * k / 6 + 0.4
            d = np.array((math.cos(a), math.sin(a), 0))
            m.tube([path[1] + d * thick * 0.5 + (0, 0, 16), d * thick * 1.6 + (0, 0, 4), d * thick * 2.7 + (0, 0, -6)], [thick * 0.45, thick * 0.38, thick * 0.14], "Kulit_Kayu", 9)
            b = path[4 + k % 4]
            m.tube([b, b + d * high * 0.16 + (0, 0, high * 0.12), b + d * high * 0.32 + (0, 0, high * 0.30)], [thick * 0.42, thick * 0.3, thick * 0.12], "Kulit_Kayu", 9)
    return make


def tuft(name, blades, high, spread, seed_heads=0):
    """Rumpun rumput dari bilah melengkung."""
    pts, faces, uv0, uv1, slots = [], [], [], [], []
    for i in range(blades):
        a, d = rng.uniform(0, 2 * math.pi), rng.uniform(0, 1) ** 0.6 * spread
        root = np.array((math.cos(a) * d, math.sin(a) * d, -1.5))
        lean = a + rng.normal(0, 0.8)
        out = np.array((math.cos(lean), math.sin(lean), 0))
        side = np.array((-out[1], out[0], 0))
        h, bend, w = high * rng.uniform(0.55, 1.1), rng.uniform(0.15, 0.75), rng.uniform(0.7, 1.15)
        tone = rng.random()
        base = len(pts)
        for t, k in ((0, 1.0), (0.35, 0.95), (0.7, 0.62)):
            p = root + out * bend * h * t * t + (0, 0, h * t * (1 - 0.22 * bend * t))
            pts += [p - side * w * k, p + side * w * k]
        pts.append(root + out * bend * h + (0, 0, h * (1 - 0.22 * bend)))
        for f in ((0, 1, 3, 2), (2, 3, 5, 4), (4, 5, 6)):
            faces.append(tuple(base + q for q in f))
            slots.append("Rumput_Bilah")
            uv0 += [((q % 2) * 0.05, (q // 2) * 0.3) for q in f]
            # V = gelap di pangkal, terang di ujung.
            uv1 += [(0, np.clip((q // 2) / 3 * 0.8 + 0.25 * tone - 0.05, 0, 1)) for q in f]
    export(make_object(name, pts, faces, slots, uv0, uv1))


def flower(name, mat, count, high, size, petals):
    m = Model(name)
    for _ in range(count):
        a, d = rng.uniform(0, 6.28), rng.uniform(0, 11)
        root = np.array((math.cos(a) * d, math.sin(a) * d, -1.0))
        h = high * rng.uniform(0.7, 1.15)
        tip = root + (rng.normal(0, 4), rng.normal(0, 4), h)
        m.tint = 0.5
        m.tube([root, (root + tip) / 2 + (1.5, 0, 0), tip], [0.5, 0.42, 0.36], "Daun", 6)
        for s in (0.3, 0.5):
            p = root + (tip - root) * s
            b = rng.uniform(0, 6.28)
            q = p + (math.cos(b) * 7, math.sin(b) * 7, 4)
            side = np.array((-math.sin(b), math.cos(b), 0)) * 1.5
            mid = (p + q) / 2 + (0, 0, 1.5)
            for order in ((p, mid + side, q, mid - side), (mid - side, q, mid + side, p)):
                m.poly([tuple(o) for o in order], "Daun", m.begin(grain=0, size=0.01))
        flower_head(m, tip, (rng.normal(-0.2, 0.3), rng.normal(-0.2, 0.3), 1), size * rng.uniform(0.85, 1.15), mat, petals)
    m.build(bevel=0)


def rock(name, seed, flat):
    s = bentuk.Soft((-60, -60, -26), (60, 60, 60), 2.0)
    r = np.random.default_rng(seed)
    s.ellipsoid((0, 0, 8), (38, 33, 26 * flat), 0)
    for _ in range(4):
        a = r.uniform(0, 6.28)
        s.ellipsoid((math.cos(a) * 18, math.sin(a) * 16, 4 + r.uniform(0, 9) * flat), (r.uniform(16, 26), r.uniform(16, 26), r.uniform(12, 22) * flat), 6)
    for _ in range(9):
        n = r.normal(size=3)
        n[2] = abs(n[2])
        n /= np.linalg.norm(n)
        far = r.uniform(24, 33) * (flat if n[2] > 0.8 else 1)
        s.custom(lambda p, n=n, far=far: p @ n - far, 3.0, "cut")
    s.custom(lambda p: -14 - p[..., 2], 1, "cut")
    obj = s.object(name, "Batu", tint=lambda p: ramp(2, 18, p[:, 2]) * 0.4)
    export(obj)


def tanaman():
    foliage("SM_Pohon_A", [((10, 0, 360), (150, 140, 115)), ((-95, 50, 300), (105, 100, 82)), ((105, -45, 310), (110, 100, 85)), ((25, 95, 290), (100, 92, 78)), ((5, -90, 420), (95, 90, 78))],
            27, 8200, ("Daun_Pohon",), trunk(300, 14, 19))
    foliage("SM_Pohon_B", [((0, 0, 300), (120, 118, 100)), ((20, 10, 420), (98, 96, 92)), ((-10, 5, 530), (68, 66, 78))], 25, 6500, ("Daun_Jingga",), trunk(330, -10, 15))
    foliage("SM_Semak_A", [((0, 0, 34), (62, 54, 44)), ((46, 18, 26), (42, 40, 33)), ((-44, -14, 26), (44, 40, 33))], 14, 2300, ("Daun_Semak",))
    foliage("SM_Semak_B", [((0, 0, 40), (54, 54, 48)), ((34, -20, 28), (38, 36, 34))], 13, 1700, ("Daun_Semak", "Bunga_Merah"), None, 34)
    tuft("SM_Rumput_A", 46, 26, 17)
    tuft("SM_Rumput_B", 40, 15, 19)
    tuft("SM_Rumput_C", 34, 46, 13)
    flower("SM_Bunga_A", "Bunga_Putih", 5, 30, 4.6, 11)
    flower("SM_Bunga_B", "Bunga_Merah", 4, 36, 5.4, 5)
    flower("SM_Bunga_C", "Bunga_Ungu", 7, 24, 3.4, 6)


def barang():
    rock("SM_Batu_A", 3, 1.0)
    rock("SM_Batu_B", 8, 0.75)
    # Batu pijakan di jalan setapak.
    m = Model("SM_Pijakan")
    m.blob((0, 0, 1.0), (34, 27, 4.4), "Batu", 3.0, 18, 8, 0.12)
    m.build(bevel=0)

    # Jemuran: kain Nenek yang belum diangkat.
    m = Model("SM_Jemuran")
    for x in (-190, 190):
        m.box((x - 5, -5, -20), (x + 5, 5, 210), "Kayu")
        m.box((x - 4, -46, 188), (x + 4, 46, 197), "Kayu")
        m.beam((x, 0, 160), (x, 34, 190), 5, 5, "Kayu", (1, 0, 0))
        m.beam((x, 0, 160), (x, -34, 190), 5, 5, "Kayu", (1, 0, 0))
    for y in (-38, 38):
        line = lambda x, y=y: 197 - 15 * (1 - (x / 190) ** 2)
        m.tube([(x, y, line(x)) for x in np.linspace(-190, 190, 25)], 0.7, "Kain_Putih", 6)
        items = ((-120, 62, 92, "Kain_Putih"), (-20, 40, 78, "Kain_Merah"), (95, 66, 100, "Gorden")) if y > 0 else ((-90, 48, 84, "Gorden"), (40, 70, 96, "Kain_Putih"))
        for x0, half, drop, mat in items:
            rows = []
            for i in range(17):
                t = i / 16
                rows.append([(x, y + 9 * t * math.sin(x * 0.05 + 2.2 * t + y) + 5 * t * math.sin(x * 0.11), line(x) - drop * t + 2 * math.sin(x * 0.07) * t) for x in np.linspace(x0 - half, x0 + half, 33)])
            m.sheet(rows, mat)
            for x in (x0 - half + 5, x0, x0 + half - 5):
                m.box((x - 1, y - 1.6, line(x) - 6), (x + 1, y + 1.6, line(x) + 3), "Kayu_Muda")
    m.hull((-197, -46, 0), (-183, 46, 200))
    m.hull((183, -46, 0), (197, 46, 200))
    m.build(0.8)

    # Kotak surat di dekat jalan.
    m = Model("SM_KotakSurat")
    m.box((-5, -5, -20), (5, 5, 100), "Kayu")
    m.beam((0, 0, 70), (22, 0, 96), 5, 5, "Kayu", (0, 1, 0))
    m.box((-26, -16, 100), (30, 16, 104), "Kayu")
    arch = [(-14, 104), (14, 104), (14, 122), (10.5, 131), (4, 135.5), (-4, 135.5), (-10.5, 131), (-14, 122)]
    m.prism(arch, 0, -24, 26, "Cat_Merah")
    m.prism([(y * 1.08, 104 + (z - 104) * 1.05) for y, z in arch], 0, -27, -24, "Cat_Merah")
    m.ball((-28.5, 0, 126), (1.6, 2.4, 1.6), "Logam", 12, 8)
    m.box((6, 14, 112), (9, 16.5, 142), "Logam")
    m.box((6, 14.2, 132), (22, 16.2, 142), "Jepit")
    m.hull((-26, -16, 0), (30, 16, 136))
    m.build(0.8)

    # Kaleng penyiram dan pot.
    m = Model("SM_Pot")
    m.lathe([(0, 0), (13, 0), (18, 28), (20.5, 28), (20.5, 34), (17.5, 34), (17, 29)], "Genteng", 28)
    m.lathe([(17, 30), (0, 31)], "Tanah", 24)
    for i in range(26):
        a, r = rng.uniform(0, 6.28), rng.uniform(0, 13)
        root = np.array((math.cos(a) * r, math.sin(a) * r, 30))
        tip = root + (math.cos(a) * r * 0.8, math.sin(a) * r * 0.8, rng.uniform(16, 32))
        m.tint = rng.random()
        m.tube([root, (root + tip) / 2, tip], [0.6, 0.5, 0.4], "Daun", 6)
        flower_head(m, tip, tip - root + (0, 0, 10), rng.uniform(4.5, 6), ("Bunga_Merah", "Bunga_Kuning", "Bunga_Ungu")[i % 3], 7)
    m.build(bevel=0)


GROUPS = {"tanah": tanah, "tanaman": tanaman, "barang": barang}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    GROUPS[which]()
    if which != "tanah":
        x = 0
        for obj in list(bentuk.bpy.context.scene.objects):
            wide = max(obj.dimensions.x, 0.5)
            obj.location = (x + wide / 2, 0, 0)
            x += wide + 0.4
        far = x * 50 * 1.5
        bentuk.preview(os.path.join(bentuk.OUT, f"pratinjau_{which}.png"), [], (x * 50, far, far * 0.35), (x * 50, 0, 120), 40, (1800, 700))
    print("SELESAI")
