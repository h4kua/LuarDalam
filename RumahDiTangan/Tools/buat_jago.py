"""Pak Jago: ayam seng penunjuk arah di atap, tokoh yang memberi petunjuk.

Badannya dibuat terpisah per sendi, seperti mainan seng berpaku keling, supaya di permainan ia bisa berjalan, mengepak,
mengangguk, berkedip, dan membuka paruh. Semua ukuran cm, menghadap X+, telapak kaki di z = 0.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_jago.py -- semua|model|potret|lihat
Hasil: model/SM_Jago*.fbx, model/SM_AyamAtap.fbx, dan tekstur/mentah/potret_jago_<n>.png untuk buat_ui.py.
Letak sendi harus sama dengan RdtJago.cpp.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import potret
from bentuk import Model, Soft, ramp

HIP = np.array((0.0, 0.0, 36.0))
NECK = np.array((11.0, 0.0, 60.0))
TAIL = np.array((-19.0, 0.0, 58.0))
WING = np.array((7.0, 19.5, 58.0))
LEG = np.array((0.0, 9.0, 36.0))
JAW = np.array((26.0, 0.0, 81.0))


def feather(m, root, tip, width, mat, rise=0.0, side=(0, 1, 0), thick=1.1, blunt=0.55, rows=9):
    """Sehelai bulu tebal: ramping di pangkal, melebar, lalu membulat di ujung. rise melengkungkannya ke arah tegak lurus."""
    root, tip, side = np.array(root, float), np.array(tip, float), np.array(side, float)
    along = tip - root
    side = side - along * (side @ along) / (along @ along)
    side /= np.linalg.norm(side)
    up = np.cross(along / np.linalg.norm(along), side)
    across = np.linspace(-1, 1, 7)
    top, low = [], []
    for t in np.linspace(0, 1, rows):
        wide = width * (0.34 + 0.66 * math.sin(min(1.0, t / blunt) * math.pi / 2)) * (1.0 if t < blunt else math.sqrt(max(0.0, 1 - ((t - blunt) / (1 - blunt)) ** 2)))
        middle = root + along * t + up * rise * math.sin(t * math.pi * 0.75)
        lift = thick * (0.6 + 0.4 * math.sin(t * math.pi))
        # Tulang tengahnya sedikit menonjol, seperti seng yang ditekuk.
        top.append([tuple(middle + side * wide * s + up * (lift * (1 - s * s) + 0.5 * max(0, 1 - abs(s) * 4))) for s in across])
        low.append([tuple(middle + side * wide * s - up * lift * 0.6 * (1 - s * s)) for s in across])
    for points, flip in ((top, False), (low, True)):
        part = m.begin(kind="sheet", size=0)
        for i in range(rows - 1):
            for j in range(len(across) - 1):
                face = [points[i][j], points[i][j + 1], points[i + 1][j + 1], points[i + 1][j]]
                m.poly(face[::-1] if flip else face, mat, part)


def rivet(m, at, r=2.0):
    m.ball(at, (r, r, r), "Logam", 14, 8)


def shifted(obj, pivot):
    """Titik asal dipindah ke sendinya."""
    for v in obj.data.vertices:
        v.co.x -= pivot[0] / 100
        v.co.y += pivot[1] / 100
        v.co.z -= pivot[2] / 100
    return obj


def finish(m, pivot, name, bevel=0.3):
    obj = m.build(bevel, save=False)
    obj.name = obj.data.name = name
    return shifted(obj, pivot)


def body():
    m = Model("SM_JagoBadan")
    s = Soft((-34, -28, 24), (34, 28, 82), 0.9)
    s.ellipsoid((-3, 0, 50), (26, 21, 19.5))
    s.ellipsoid((10, 0, 51), (18, 19.5, 18.5), 8)
    s.ellipsoid((-17, 0, 56), (11, 11, 11), 9)
    s.capsule((9, 0, 56), (13, 0, 68), 13, 10.5, 6)
    m.extra.append(s.object("badan", lambda p: np.where(p[:, 0] > 9 - (p[:, 2] - 50) * 0.35, "Jago_Dada", "Jago_Badan"), keep=0.22))
    # Bulu punggung bersusun ke belakang.
    for row, (x, z, length) in enumerate(((-4, 69.5, 17), (-10, 68.0, 17), (-15, 65.0, 15))):
        for i in range(-2, 3):
            a = i * 0.42
            y = 12.5 * math.sin(a)
            feather(m, (x + 4, y, z - 5.5 * (1 - math.cos(a)) - 1.0), (x - length + 4, y * 1.15, z - 5.0 - 5.5 * (1 - math.cos(a))), 4.6, "Jago_Leher" if row % 2 == 0 else "Jago_Badan", 1.6, blunt=0.6)
    # Celemek dada: tiga baris sisik seng.
    for row in range(3):
        for i in range(-2 + row % 2, 3):
            a = (i - 0.5 * (row % 2)) * 0.36
            z = 58 - row * 7.0
            x = 27.6 - row * 1.1 - 9 * (1 - math.cos(a)) * 1.9
            y = (18.5 - row * 2.6) * math.sin(a)
            feather(m, (x - 0.6, y, z), (x - 0.4 - row * 1.4, y * 1.03, z - 10.5), 4.4, "Jago_Dada" if row % 2 else "Jago_Leher", 0.7, side=(-math.sin(a), math.cos(a), 0), thick=0.8)
    # Paha.
    for y in (-9, 9):
        m.ball((0, y, 36), (9.5, 8.0, 9.0), "Jago_Badan", 24, 14)
        rivet(m, (0.5, y * 1.9, 37.0), 1.8)
    # Sarung kotak-kotak tersampir di leher, disimpul di samping seperti bapak-bapak ronda.
    ring = [(11.5 + 16.5 * math.cos(a), 17.0 * math.sin(a), 64.5 + 3.6 * math.cos(a + 2.6)) for a in np.linspace(0, 2 * math.pi, 30)]
    for k, mat in enumerate(("Sarung_Tua", "Sarung_Muda", "Sarung_Tua")):
        m.tube([(p[0], p[1], p[2] + (k - 1) * 3.0) for p in ring], 2.5, mat, 10)
    m.ball((22, 14.5, 61.5), (5, 4.5, 5), "Sarung_Tua", 18, 12)
    for k, (dx, dz) in enumerate(((3.5, -17), (-3.0, -15))):
        feather(m, (22 + dx * 0.3, 16.5, 60), (24 + dx, 21.0, 60 + dz), 4.4, ("Sarung_Tua", "Sarung_Muda")[k], 1.4, side=(1, 0.3, 0), blunt=0.9, thick=1.0)
    return finish(m, HIP, "SM_JagoBadan")


def tail():
    m = Model("SM_JagoEkor")
    m.ball(TAIL + (1, 0, 0), (8, 7.5, 8), "Jago_Badan", 20, 12)
    # Bulu sabit yang melengkung tinggi lalu jatuh ke belakang.
    for i in range(7):
        side = (i - 3) / 3
        a0, long, sweep = 1.72 + abs(side) * 0.10, 62 - abs(side) * 13, 2.05 + 0.15 * abs(side)
        points, width = [], []
        x, z, a = TAIL[0], TAIL[2] + 2, a0
        for k in range(13):
            t = k / 12
            points.append((x, side * (4 + 19 * t), z))
            a = a0 + sweep * t ** 1.25
            x += math.cos(a) * long / 12 * 1.25
            z += math.sin(a) * long / 12 * 1.25
            width.append(0.7 + 5.0 * math.sin(min(1, t * 1.6) * math.pi / 2) * math.sqrt(max(0, 1 - t ** 2.4)))
        ribbon(m, points, width, ("Jago_Ekor", "Jago_Ekor_Biru")[i % 2])
    for i in range(-2, 3):
        feather(m, TAIL + (0, i * 2.6, 2), TAIL + (-25, i * 6.0, -7 - abs(i)), 4.2, "Jago_Leher", 3.0)
    return finish(m, TAIL, "SM_JagoEkor")


def ribbon(m, points, width, mat, thick=1.2):
    """Bulu panjang sepanjang jalur di bidang tegak. Lebarnya ke samping dan sedikit ke atas."""
    points = [np.array(p, float) for p in points]
    across = np.linspace(-1, 1, 5)
    top, low = [], []
    for i, p in enumerate(points):
        d = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
        d /= np.linalg.norm(d)
        flat = np.cross(d, (0, 1, 0))
        flat /= np.linalg.norm(flat)
        out = np.cross(d, flat)
        # Bilahnya berdiri di bidang ekor, jadi dari samping terlihat lebar.
        top.append([tuple(p + flat * width[i] * s + out * thick * (1 - s * s)) for s in across])
        low.append([tuple(p + flat * width[i] * s - out * thick * (1 - s * s)) for s in across])
    for grid, flip in ((top, True), (low, False)):
        part = m.begin(kind="sheet", size=0)
        for i in range(len(points) - 1):
            for j in range(4):
                face = [grid[i][j], grid[i][j + 1], grid[i + 1][j + 1], grid[i + 1][j]]
                m.poly(face if flip else face[::-1], mat, part)


HEAD = np.array((17.0, 0.0, 84.0))


def head(mood="biasa", blink=False):
    m = Model("SM_JagoKepala")
    s = Soft((-6, -24, 50), (44, 24, 112), 0.8)
    s.capsule(NECK + (0, 0, -1), HEAD - (0, 0, 6), 12.5, 11, 4)
    s.ellipsoid(HEAD, (16.5, 15.5, 15.5), 5)
    s.ellipsoid(HEAD + (6, 0, -5), (12, 13.5, 9), 5)
    m.extra.append(s.object("kepala", "Jago_Leher", keep=0.22))
    # Kerah bulu leher, dua baris, menutup sambungan dengan badan.
    for row, (count, z0, z1, r0, r1, mat) in enumerate(((14, 75, 61, 12.0, 15.0, "Jago_Dada"), (13, 81, 63, 13.0, 18.0, "Jago_Leher"), (12, 87, 71, 14.0, 16.2, "Jago_Dada"))):
        for i in range(count):
            a = 2 * math.pi * (i + 0.5 * row) / count
            c, d = math.cos(a), math.sin(a)
            cx = 13.0
            feather(m, (cx + r0 * c, r0 * d, z0), (cx - 1 + r1 * c, r1 * d, z1), 4.9, mat, -2.2, side=(-d, c, 0), thick=0.9, blunt=0.5)
    # Jengger lima jari dari satu lempeng seng.
    comb = [(-2, 93)]
    for x, z, w in ((3.5, 104, 4.4), (11, 110, 5.0), (19, 110.5, 4.8), (26.5, 105.5, 4.0), (32, 98.5, 3.0)):
        comb += [(x - w * 0.98, z - 7.5), (x - w * 0.8, z - 2.5), (x - w * 0.35, z + 0.8), (x + w * 0.35, z + 0.8), (x + w * 0.8, z - 2.5), (x + w * 0.96, z - 7.0)]
    plate(m, comb, 2.6, "Jago_Jengger")
    # Paruh atas.
    m.lathe([(6.6, 0), (6.1, 4), (3.9, 9), (1.5, 13), (0, 14.5)], "Jago_Paruh", 24, (HEAD[0] + 13.5, 0, HEAD[2] - 2.6), 0)
    for y in (-2.4, 2.4):
        m.ball((HEAD[0] + 20.5, y, HEAD[2] + 1.0), (0.9, 0.6, 0.7), "Hitam", 10, 6)
    for y in (-1, 1):
        eye = np.array((HEAD[0] + 9.0, y * 9.0, HEAD[2] + 4.5))
        big = 1.16 if mood == "kaget" else 1.0
        m.ball(eye, (6.6 * big, 6.2 * big, 7.4 * big), "Mata", 28, 18)
        look = np.array((0.90, y * 0.36, -0.42 if mood == "sedih" else -0.06))
        look /= np.linalg.norm(look)
        r = 2.9 if mood == "kaget" else 3.7
        m.ball(eye + look * 4.6 * big, (2.9, r, r * 1.12), "Hitam", 20, 12)
        m.ball(eye + look * 6.7 * big + (0.2, -0.9, 1.6), (0.8, 1.1, 1.1), "Kilau", 12, 8)
        # Alis putih lebat: ia sudah tua.
        inner, outer = {"biasa": (95.0, 94.0), "marah": (91.0, 97.0), "kaget": (99.0, 96.5), "senang": (96.0, 93.0), "sedih": (98.5, 92.0)}[mood]
        brow = [(HEAD[0] + 15.6, y * 3.0, inner), (HEAD[0] + 15.4, y * 7.5, (inner + outer) / 2 + 1.6), (HEAD[0] + 13.0, y * 12.5, outer), (HEAD[0] + 9.5, y * 16.5, outer - 3.0)]
        t = np.linspace(0, 3, 13)
        path = [tuple(np.interp(v, range(4), [p[k] for p in brow]) + (0.5 * math.sin(v * math.pi) if k == 2 else 0) for k in range(3)) for v in t]
        m.tube(path, [float(np.interp(v, range(4), (1.4, 2.5, 2.2, 0.5))) for v in t], "Bulu_Putih", 12)
        # Cuping telinga putih seperti ayam kampung sungguhan.
        m.ball((HEAD[0] - 1.0, y * 14.2, HEAD[2] - 5.5), (3.6, 1.8, 4.6), "Bulu_Putih", 16, 10)
    if blink:
        lids(m, 1.05, 1.0 if mood != "senang" else 0.96)
    return m


def plate(m, outline, thick, mat, base=86.0):
    """Lempeng tegak di bidang XZ: outline adalah tepi atasnya dari belakang ke depan, tepi bawahnya rata di base.
    Dibuat dari lajur-lajur tegak, supaya lekukan di antara jarinya tidak rusak saat dipecah menjadi segitiga."""
    row = [(outline[0][0] - 1.0, base), *outline, (outline[-1][0] + 1.0, base)]
    part = m.begin(kind="sheet", size=0)
    for y in (-1, 1):
        for p, q in zip(row, row[1:]):
            if q[0] <= p[0] + 1e-6:
                continue
            low = [(p[0], y * thick, base), (q[0], y * thick, base)]
            high = [(q[0], y * thick * 0.75, max(base, q[1] - 1.2)), (p[0], y * thick * 0.75, max(base, p[1] - 1.2))]
            face = low + high
            m.poly(face if y > 0 else face[::-1], mat, part)
            rim = [(p[0], y * thick * 0.75, max(base, p[1] - 1.2)), (q[0], y * thick * 0.75, max(base, q[1] - 1.2)), (q[0], 0, q[1]), (p[0], 0, p[1])]
            m.poly(rim if y > 0 else rim[::-1], mat, part)


def lids(m, grow=1.06, close=1.0):
    for y in (-1, 1):
        eye = np.array((HEAD[0] + 9.0, y * 9.0, HEAD[2] + 4.5))
        m.ball(eye + (0.4, 0, 0), (6.6 * grow + 0.5, 6.2 * grow, 7.4 * grow), "Jago_Dada", 28, 18)
        m.tube([(eye[0] + 7.4 - abs(t) * 0.22, eye[1] + t, eye[2] - 2.6 + t * t * 0.07) for t in (-5, -3, -1, 1, 3, 5)], 0.75, "Hitam", 8)


def jaw(drop=0.0):
    """Paruh bawah dengan gelambir dan janggut putihnya. drop dalam derajat, hanya untuk potret."""
    m = Model("SM_JagoParuh")
    m.lathe([(5.4, 0), (4.6, 4), (2.4, 9), (0, 12)], "Jago_Paruh", 20, (JAW[0] + 2.5, 0, JAW[2] - 3.4), 0)
    for y in (-1, 1):
        m.ball((JAW[0] + 4.2, y * 3.5, JAW[2] - 12.5), (3.2, 3.0, 7.2), "Jago_Jengger", 18, 12)
    for k, (y, long) in enumerate(((-2.2, 9), (0, 12), (2.2, 9))):
        feather(m, (JAW[0] + 0.5, y, JAW[2] - 7), (JAW[0] + 1.5, y * 1.5, JAW[2] - 9 - long), 2.0, "Bulu_Putih", 0.8)
    obj = m.build(0.3, save=False)
    if drop:
        a = math.radians(drop)
        for v in obj.data.vertices:
            x, z = v.co.x * 100 - JAW[0], v.co.z * 100 - JAW[2]
            v.co.x, v.co.z = (JAW[0] + x * math.cos(a) + z * math.sin(a)) / 100, (JAW[2] - x * math.sin(a) + z * math.cos(a)) / 100
    return obj


def wing():
    """Sayap kiri tokoh (y positif). Yang kanan dicerminkan di permainan."""
    m = Model("SM_JagoSayap")
    y = WING[1]
    m.ball((WING[0] - 5, y + 0.6, WING[2] - 5), (12, 3.6, 9), "Jago_Badan", 26, 14)
    for row, (count, long, mat, drop) in enumerate(((5, 25, "Jago_Ekor", 11.5), (5, 17, "Jago_Dada", 7.5), (4, 10, "Jago_Leher", 3.5))):
        for i in range(count):
            t = i / (count - 1)
            a = math.pi + 0.10 + t * 0.62
            x0, z0 = WING[0] - 3 - t * 3.5, WING[2] - 1 - t * 7
            feather(m, (x0, y + 1.6 + row * 1.5, z0), (x0 + long * math.cos(a), y + 2.4 + row * 1.3, z0 + long * math.sin(a)), 3.7, mat, 0.9, side=(math.sin(a), 0, -math.cos(a)), thick=0.8)
    rivet(m, (WING[0] - 1.5, y + 5.2, WING[2] - 2.5), 2.3)
    return finish(m, WING, "SM_JagoSayap")


def leg():
    m = Model("SM_JagoKaki")
    x, y = LEG[0], LEG[1]
    m.lathe([(0, 16), (3.0, 17), (4.8, 21), (6.6, 28), (6.0, 34)], "Jago_Badan", 20, (x, y, 0))
    m.tube([(x, y, 22), (x - 1.5, y, 13), (x, y, 2.6)], [2.2, 1.9, 2.1], "Jago_Paruh", 12)
    for z in (6, 9, 12, 15):
        m.tube([(x - 1.0 + 2.3 * math.cos(a), y + 2.3 * math.sin(a), z) for a in np.linspace(0, 2 * math.pi, 13)], 0.42, "Jago_Paruh", 6)
    for a, long in ((0.0, 12), (0.62, 10.5), (-0.62, 10.5), (math.pi, 6.5)):
        c, d = math.cos(a), math.sin(a)
        m.tube([(x + c * 0.5, y + d * 0.5, 2.6), (x + c * long * 0.55, y + d * long * 0.55, 2.5), (x + c * long, y + d * long, 1.5)], [1.9, 1.7, 1.2], "Jago_Paruh", 10)
        m.tube([(x + c * (long - 0.5), y + d * (long - 0.5), 1.8), (x + c * (long + 3), y + d * (long + 3), 0.6)], [1.0, 0.25], "Hitam", 8)
    # Taji.
    m.tube([(x - 1.6, y, 9.5), (x - 6.0, y, 11.5)], [1.3, 0.3], "Hitam", 8)
    return finish(m, LEG, "SM_JagoKaki")


def pole():
    """Tiang di bubungan: panahnya menunjuk tujuan berikutnya, dan Pak Jago hinggap di palangnya. Titik asal di bubungan."""
    m = Model("SM_AyamAtap")
    m.box((-14, -14, -6), (14, 14, 8), "Besi")
    m.tube([(0, 0, 0), (0, 0, 46)], 3.8, "Besi", 12)
    m.tube([(-50, 0, 46), (58, 0, 46)], 3.4, "Jago_Paruh", 12)
    m.prism([(28, 54), (46, 90), (64, 54)], 1, -3.4, 3.4, "Jago_Paruh")
    m.prism([(64, -68), (56, -44), (36, -44), (28, -68), (46, -58)], 1, -2.6, 2.6, "Jago_Jengger")
    m.ball((0, 0, 46), (8, 8, 8), "Logam", 18, 12)
    return m.build(0.4)


def place(obj, at):
    obj.location = (at[0] / 100, -at[1] / 100, at[2] / 100)
    return obj


def whole(mood="biasa", talking=False, blink=False):
    """Semua bagian terpasang, untuk potret dan pratinjau."""
    place(body(), HIP)
    place(tail(), TAIL)
    head(mood, blink).build(0.3, save=False)
    jaw(20.0 if talking else 0.0)
    for s in (1, -1):
        for obj, at in ((wing(), WING), (leg(), LEG)):
            if s < 0:
                for v in obj.data.vertices:
                    v.co.y = -v.co.y
                obj.data.flip_normals()
            place(obj, at * (1, s, 1))


def scene_up(size):
    scene = bpy.context.scene
    potret.dress()
    scene.camera = None
    scene.render.engine = "BLENDER_EEVEE"
    scene.eevee.taa_render_samples = 24
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    scene.world = bpy.data.worlds.new("Dunia")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.75, 0.80, 1.0, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    potret.light("Utama", (1.9, -0.9, 1.9), (0.2, 0, 0.85), 50, 0.8, (1.0, 0.88, 0.7))
    potret.light("Tepi", (-1.3, 1.1, 1.6), (0.2, 0, 0.85), 46, 0.5, (1.0, 0.72, 0.42))
    potret.light("Isi", (1.5, 1.4, 0.8), (0.2, 0, 0.85), 14, 1.2, (0.7, 0.8, 1.0))
    scene.render.resolution_x = scene.render.resolution_y = size
    return scene


def portraits(only=None):
    shots = [(mood, talk, False) for mood in potret.MOODS for talk in (False, True)] + [(mood, False, True) for mood in potret.MOODS]
    # Baris keempat: sedih. Pak Jago baru memakainya di puncak bukit.
    shots += [("sedih", False, False), ("sedih", True, False), ("sedih", False, True)]
    for index, shot in enumerate(shots):
        if only is not None and index not in only:
            continue
        bentuk.reset()
        whole(*shot)
        scene = scene_up(384)
        potret.camera((172, 74, 92), (17, 0, 84), 70)
        scene.render.filepath = os.path.join(potret.RAW, f"potret_jago_{index:02d}.png")
        bpy.ops.render.render(write_still=True)


def look():
    """Pratinjau dari beberapa sisi."""
    for index, where in enumerate(((210, 120, 90), (20, 260, 80), (-190, 130, 120), (240, 0, 70))):
        bentuk.reset()
        whole("biasa", index == 1)
        scene = scene_up(700)
        scene.render.film_transparent = False
        potret.camera(where, (-3, 0, 60), 50)
        scene.render.filepath = os.path.join(bentuk.OUT, f"pratinjau_jago_{index}.png")
        bpy.ops.render.render(write_still=True)


def models():
    def save(obj):
        obj.location = (0, 0, 0)
        bentuk.export(obj)
        bentuk.reset()
    bentuk.reset()
    save(body())
    save(tail())
    save(finish(head(), NECK, "SM_JagoKepala"))
    m = Model("SM_JagoKelopak")
    lids(m)
    save(finish(m, NECK, "SM_JagoKelopak"))
    obj = shifted(jaw(), JAW)
    obj.name = obj.data.name = "SM_JagoParuh"
    save(obj)
    save(wing())
    save(leg())
    pole()


task = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else "semua"
if task in ("lihat",):
    look()
if task in ("semua", "model"):
    models()
if task in ("semua", "potret", "sedih"):
    portraits((12, 13, 14) if task == "sedih" else None)
print("SELESAI")
