"""Balai pagi hari dan perjalanan angkot: tanah, tratag, proyektor, anak-anak, angkot, jalan atas, dan halangannya.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_balai.py -- semua
Tanah balai memakai cm dari BalaiOrigin: X sepanjang jalan keluar anak-anak, Y ke arah layar tancap. Jalan atas memakai cm dari AngkotOrigin: angkotnya diam menghadap X, jalannya yang bergerak.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model, ramp
from buat_halaman import noise
from buat_model import leaf_cluster

rng = np.random.default_rng(530)
TAU = 2 * math.pi


def kisi(m, xs, ys, z, wet, low, high):
    """Tanah dua bahan: high di tempat wet positif, low di tempat negatif, dipotong tepat di batasnya."""
    part = {}
    for mat in (high, low):
        part[mat] = m.begin(kind="sheet", size=0)
        m.parts[part[mat]]["halus"] = True
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    for i in range(len(xs) - 1):
        for j in range(len(ys) - 1):
            quad = [((gx[a, b], gy[a, b], z[a, b]), wet[a, b] + 1e-6) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))]
            for mat, sign in ((high, 1), (low, -1)):
                cut = []
                for (p, s), (q, t) in zip(quad, quad[1:] + quad[:1]):
                    if s * sign >= 0:
                        cut.append(p)
                    if (s >= 0) != (t >= 0):
                        k = s / (s - t)
                        cut.append(tuple(p[n] + (q[n] - p[n]) * k for n in range(3)))
                if len(cut) > 2:
                    m.poly(cut, mat, part[mat])


def melebar(lo, hi, step, far, grow=1.28):
    left, right, s, a, b = [], [], step, lo, hi
    while a > lo - far:
        s *= grow
        a -= s
        b += s
        left.append(a)
        right.append(b)
    return np.array(left[::-1] + list(np.arange(lo, hi + 1, step)) + right)


def tanah():
    m = Model("SM_TanahBalai")
    xs, ys = melebar(-1500, 2400, 75, 9000), melebar(-1300, 1300, 70, 9000)
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    out = np.hypot(np.maximum(np.abs(gx - 450) - 1700, 0), np.maximum(np.abs(gy) - 1300, 0))
    z = 3 * noise(gx, gy, 420, 61) * ramp(0, 600, out) + 1500 * (1 - np.exp(-(out / 5200) ** 1.6)) * (1 + 0.4 * noise(gx, gy, 3100, 62))
    # Halaman balai tanah padat, dan jalan ke gapura terus ke bukit.
    yard = np.hypot((gx - 420) / 1.55, gy * 1.05) - 950 + 60 * noise(gx, gy, 260, 63)
    road = np.where(gx > 600, np.abs(gy - 120 * np.sin((gx - 900) * 0.0009) * ramp(1300, 3000, gx)) - 190 + 34 * noise(gx, gy, 240, 64), 900)
    kisi(m, xs, ys, z, np.minimum(yard, road), "Tanah", "Rumput")
    m.build(0)


def bambu(m, a, b, r, mat="Bambu"):
    a, b = np.array(a, float), np.array(b, float)
    long = np.linalg.norm(b - a)
    n = max(2, int(long / 42))
    pts, rad = [], []
    for k in range(n + 1):
        for d, s in ((-0.022, 1.0), (0.0, 1.14), (0.022, 1.0)):
            t = k / n + d
            if 0 <= t <= 1:
                pts.append(a + (b - a) * t)
                rad.append(r * s)
    m.tube(pts, rad, mat, 10)


def tratag():
    """Satu bagian terpal. Titik asal di tengah engsel belakangnya, menjulur 400 cm ke -Y."""
    m = Model("SM_Terpal")
    for x in (-146, 0, 146):
        bambu(m, (x, 6, 0), (x, -404, 0), 3.6)
    for y in (0, -200, -400):
        bambu(m, (-152, y, 5), (152, y, 5), 3.2)
    rows = []
    for y in np.linspace(4, -404, 15):
        row = []
        for x in np.linspace(-150, 150, 13):
            sag = 13 * math.sin(math.pi * abs(((x + 146) / 146) % 1.0)) * math.sin(math.pi * abs((-y / 200) % 1.0))
            row.append((x, y, 10.5 - sag + 0.8 * math.sin(x * 0.3 + y * 0.21)))
        rows.append(row)
    # Bagian yang terpalnya robek dan ditambal.
    m.sheet(rows, "Terpal")
    m.box((30, -260, 10), (76, -214, 12), "Kain_Putih", grain=0)
    # Rumbai di tepi depan.
    for k in range(12):
        x = -138 + k * 25
        m.poly([(x - 11, -404, 8), (x + 11, -404, 8), (x, -405, -15)], ("Kain_Merah", "Kain_Emas", "Kain_Putih")[k % 3])
        m.poly([(x, -403, -15), (x + 11, -402, 8), (x - 11, -402, 8)], ("Kain_Merah", "Kain_Emas", "Kain_Putih")[k % 3])
    m.build(0)
    # Tiang yang diangkat Damar. Titik asal di kakinya.
    m = Model("SM_TiangTratag")
    bambu(m, (0, 0, 0), (0, 0, 228), 5.0)
    bambu(m, (0, 0, 222), (-15, 0, 244), 2.8), bambu(m, (0, 0, 222), (15, 0, 244), 2.8)
    m.tube([(5.4 * math.cos(a), 5.4 * math.sin(a), 96 + a * 1.25) for a in np.linspace(0, TAU * 5, 60)], 1.1, "Rafia", 6)
    m.build(0)
    # Rangka belakang yang masih berdiri.
    m = Model("SM_RangkaTratag")
    for k in range(4):
        x = k * 300
        bambu(m, (x, 200, -20), (x, 200, 246), 5.4)
        bambu(m, (x, 205, 90), (x, 300, -10), 3.6)
    bambu(m, (-20, 200, 236), (920, 200, 236), 4.6)
    m.build(0)


def proyektor():
    """Proyektor film di atas mejanya. Lensanya menghadap +Y."""
    m = Model("SM_Proyektor")
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.beam((sx * 44, sy * 26, 0), (sx * 42, sy * 24, 70), 6, 6, "Kayu", (0, 1, 0))
    m.box((-52, -34, 70), (52, 34, 75), "Papan", grain=0)
    m.box((-17, -26, 78), (17, 20, 112), "Besi", grain=1)
    m.box((-20, -30, 75), (20, 24, 79), "Kaleng", grain=1)
    m.lathe([(0, 20), (7.5, 20), (7.5, 34), (9, 34), (9, 44), (6.6, 44), (6.2, 38), (0, 38)], "Kaleng", 22, (0, 0, 0), 1)
    for y, z, r in ((-22, 140, 26), (16, 136, 22)):
        m.beam((8, y * 0.5, 108), (8, y, z), 4, 4, "Besi", (1, 0, 0))
        m.lathe([(0, 6), (r, 6), (r, 8), (0, 8)], "Kaleng", 28, (0, y, z), 0), m.lathe([(0, 13), (r, 13), (r, 15), (0, 15)], "Kaleng", 28, (0, y, z), 0)
        m.lathe([(r * 0.8, 8), (r * 0.8, 13)], "Hitam", 28, (0, y, z), 0)
    m.box((26, -20, 75), (46, 8, 84), "Kertas", grain=0)
    m.build(0.5)


def bayang():
    """Bayangan kucing sebesar rumah, untuk layarnya. Titik asal di tengah bawah, tebalnya di Y."""
    m = Model("SM_BayangKucing")
    line = [(-100, 0), (-96, 34), (-90, 60), (-112, 92), (-128, 132), (-122, 166), (-112, 164), (-114, 136), (-98, 104), (-70, 84), (-20, 90), (30, 84), (52, 96), (54, 132), (66, 112), (84, 112), (96, 132), (100, 98),
            (104, 80), (94, 64), (78, 56), (72, 30), (76, 0), (60, 0), (52, 30), (40, 32), (38, 0), (22, 0), (16, 36), (-40, 38), (-50, 0), (-66, 0), (-68, 30), (-80, 28), (-84, 0)]
    # prism memakai urutan sumbu Z lalu X untuk papan yang tebalnya di Y.
    m.prism([(z, x) for x, z in line], 1, -1, 1, "Hitam")
    m.build(0)


def hias():
    """Bangku bambu, gelas kopi, kulit kacang, dan tumpukan kursi plastik sisa semalam."""
    m = Model("SM_BangkuBambu")
    for x in (-76, 76):
        for y in (-18, 18):
            bambu(m, (x, y, 0), (x, y, 46), 3.6)
    for k in range(9):
        bambu(m, (-92, -22 + k * 5.5, 48), (92, -22 + k * 5.5, 48), 2.6)
    m.build(0)
    m = Model("SM_SisaPesta")
    for k in range(6):
        a, r = rng.uniform(0, TAU), rng.uniform(20, 85)
        x, y = r * math.cos(a), r * math.sin(a)
        m.lathe([(0, 0), (3.6, 0), (4.4, 9), (4.0, 9), (3.4, 1), (0, 1)], ("Kaleng", "Kertas", "Kain_Hijau")[k % 3], 14, (x, y, 0))
    for k in range(46):
        a, r = rng.uniform(0, TAU), 100 * math.sqrt(rng.random())
        m.blob((r * math.cos(a), r * math.sin(a), 0.8), (2.4, 1.3, 0.9), "Rotan" if k % 3 else "Kertas", 2.2, 7, 4)
    for k in range(9):
        a, r, t = rng.uniform(0, TAU), rng.uniform(10, 90), rng.uniform(0, TAU)
        x, y = r * math.cos(a), r * math.sin(a)
        m.tube([(x, y, 0.6), (x + 17 * math.cos(t), y + 17 * math.sin(t), 0.6)], 0.32, "Bambu", 5)
    m.build(0)


def alur(x, titik):
    """Nilai di x pada garis patah yang dihaluskan."""
    xs, zs = zip(*titik)
    return float(np.mean([np.interp(x + d, xs, zs) for d in (-4, -2, 0, 2, 4)]))


ATAS = [(-222, 176), (-214, 199), (-200, 206), (92, 206), (108, 200), (164, 126), (176, 121), (206, 113), (217, 104), (223, 84)]
BAWAH = [(-222, 60), (-214, 47), (206, 47), (217, 54), (223, 66)]


def lebar(x):
    """Setengah lebar badan di x. Moncong dan buntutnya membulat."""
    return 84 - 13 * max(0, (x - 150) / 73) ** 2.4 - 8 * max(0, (-x - 176) / 46) ** 2.6


def dinding(x, z):
    """Jarak sisi luar badan dari tengah, di x dan tinggi z: paling lebar di pinggang, menyempit ke atap dan ke kolong."""
    lo, hi = alur(x, BAWAH), alur(x, ATAS)
    t = np.clip((z - (lo + hi) / 2) / max((hi - lo) / 2, 1), -1, 1)
    y = lebar(x) * (1 - abs(t) ** 9) ** (1 / 9)
    return y * (1 - 0.085 * max(0, (z - 108) / 98) ** 1.4 - 0.05 * max(0, (74 - z) / 30) ** 2)


def bulat(x0, x1, z0, z1, r, n=6):
    """Garis keliling persegi bersudut bulat, berlawanan jarum jam."""
    out = []
    for cx, cz, a0 in ((x1 - r, z0 + r, -90), (x1 - r, z1 - r, 0), (x0 + r, z1 - r, 90), (x0 + r, z0 + r, 180)):
        out += [(cx + r * math.cos(math.radians(a0 + 90 * k / n)), cz + r * math.sin(math.radians(a0 + 90 * k / n))) for k in range(n + 1)]
    return out


def prisma(outline, a, b, axis):
    """Pemotong: garis keliling (u, z) ditarik dari a ke b. axis 1 = menembus samping, 0 = menembus depan belakang."""
    n = len(outline)
    at = (lambda u, z, d: (u, d, z)) if axis == 1 else (lambda u, z, d: (d, u, z))
    pts = [at(u, z, a) for u, z in outline] + [at(u, z, b) for u, z in outline]
    faces = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    return pts, faces


def karoseri():
    """Kulit badan angkot, lengkap dengan lubang jendela dan ceruk rodanya."""
    xs = np.unique(np.concatenate([np.linspace(-222, -190, 9), np.linspace(-190, 90, 15), np.linspace(90, 176, 15), np.linspace(176, 223, 11)]))
    cuts = [prisma(o, -130, 130, 1) for o in JENDELA] + [prisma([(x + 47 * math.cos(a), 40 + 47 * math.sin(a)) for a in np.linspace(0, TAU, 40, endpoint=False)], -130, 130, 1) for x in (-140, 140)]
    cuts.append(prisma(bulat(-60, 60, 122, 186, 12), -260, -190, 0))
    # Kaca depan: dipotong searah moncong, jadi bingkainya ikut miring.
    cuts.append(prisma(bulat(-66, 66, 133, 192, 11), 104, 190, 0))
    return kulit(xs, ATAS, BAWAH, lebar, lambda z: 1 - 0.085 * max(0, (z - 108) / 98) ** 1.4 - 0.05 * max(0, (74 - z) / 30) ** 2, cuts, "Cat_Hijau")


def kulit(xs, atas, bawah, lebar, rapat, cuts, mat):
    """Kulit badan kendaraan: satu bentuk membulat setebal 4 cm yang dilubangi cuts. rapat(z) = menyempitnya ke atap dan kolong."""
    import bmesh
    import bpy
    sides = 56
    pts, faces = [], []
    for x in xs:
        lo, hi = alur(x, bawah), alur(x, atas)
        for k in range(sides):
            a = TAU * (k + 0.5) / sides
            c, d = math.cos(a), math.sin(a)
            u = (abs(c) ** 7 + abs(d) ** 7) ** (-1 / 7)
            z = (lo + hi) / 2 + (hi - lo) / 2 * d * u
            y = lebar(x) * c * u * rapat(z)
            pts.append((x, y, z))
    for i in range(len(xs) - 1):
        for k in range(sides):
            e = (k + 1) % sides
            faces.append((i * sides + k, i * sides + e, (i + 1) * sides + e, (i + 1) * sides + k))
    faces += [tuple(range(sides)), tuple((len(xs) - 1) * sides + k for k in range(sides - 1, -1, -1))]

    def solid(name, p, f):
        obj = bentuk.make_object(name, p, f, mat)
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(obj.data)
        bm.free()
        return obj

    body = solid("karoseri", pts, faces)
    thick = body.modifiers.new("Tebal", "SOLIDIFY")
    thick.thickness, thick.offset = 0.04, -1
    bentuk.select([body])
    bpy.ops.object.modifier_apply(modifier="Tebal")
    for index, (p, f) in enumerate(cuts):
        tool = solid(f"potong{index}", p, f)
        cut = body.modifiers.new("Potong", "BOOLEAN")
        cut.operation, cut.object, cut.solver = "DIFFERENCE", tool, "EXACT"
        bentuk.select([body])
        bpy.ops.object.modifier_apply(modifier="Potong")
        bpy.data.objects.remove(tool)
    bm = bmesh.new()
    bm.from_mesh(body.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0005)
    sharp = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > 0.9]
    done = bmesh.ops.bevel(bm, geom=sharp, offset=0.007, segments=2, profile=0.5, affect="EDGES", clamp_overlap=True)
    rim = {v for f in done["faces"] for v in f.verts}
    uv0, uv1 = bm.loops.layers.uv["UVMap"], bm.loops.layers.uv["Tanda"]
    bm.normal_update()
    for face in bm.faces:
        face.smooth = True
        n = [abs(v) for v in face.normal]
        a, b = ((1, 2) if n[0] == max(n) else (0, 2) if n[1] == max(n) else (0, 1))
        for loop in face.loops:
            loop[uv0].uv = (loop.vert.co[a], loop.vert.co[b])
            loop[uv1].uv = (0.7 if loop.vert in rim else 0.0, 0.0)
    for edge in bm.edges:
        edge.smooth = len(edge.link_faces) != 2 or edge.calc_face_angle(0) < 0.75
    bm.to_mesh(body.data)
    bm.free()
    weigh = body.modifiers.new("Normal", "WEIGHTED_NORMAL")
    weigh.keep_sharp = True
    bentuk.select([body])
    bpy.ops.object.modifier_apply(modifier="Normal")
    return body


# Jendela samping: tiga di kabin penumpang, satu di pintu sopir yang sudut depannya ikut miring.
JENDELA = [bulat(-198, -122, 120, 184, 11), bulat(-108, -30, 120, 184, 11), bulat(-16, 62, 120, 184, 11),
           [(82, 126), (88, 120), (134, 120), (139, 124), (137, 131), (106, 176), (100, 183), (92, 184), (84, 182), (80, 176)]]


def angkot():
    """Angkot hijau menghadap +X. Atapnya datar di Z=206, dikelilingi rak pendek."""
    m = Model("SM_Angkot")
    m.extra.append(karoseri())
    ring = lambda pts: pts + pts[:2]
    for s in (-1, 1):
        # Karet di sekeliling jendela, dan talang air di atasnya.
        for o in JENDELA:
            m.tube(ring([(x, s * (dinding(x, z) - 0.4), z) for x, z in o]), 1.7, "Hitam", 8)
        m.tube([(x, s * (dinding(x, 194) + 0.6), 194) for x in np.linspace(-204, 92, 16)], 1.3, "Cat_Hijau", 7)
        # Pita krem dan garis merah di pinggang, mengikuti lengkung badannya.
        xs = np.linspace(-216, 214, 44)
        for z0, z1, mat, out in ((86, 97, "Cat_Putih", 0.5), (80.5, 83.5, "Cat_Merah", 0.5)):
            m.sheet([[(x, s * (dinding(x, z) + out), z) for x in (xs if s < 0 else xs[::-1])] for z in np.linspace(z0, z1, 3)], mat)
        # Bibir ceruk roda.
        for x in (-140, 140):
            m.tube([(x + 48 * math.cos(a), s * (dinding(x, 70) + 1.0), 40 + 48 * math.sin(a)) for a in np.linspace(0.16, math.pi - 0.16, 22)], 3.4, "Hitam", 9)
        # Celah pintu, gagang, dan engsel.
        for line in ([(74, 192), (74, 60), (78, 54), (90, 54)], [(142, 118), (147, 104), (147, 92)], [(-22, 192), (-22, 56)]):
            m.tube([(x, s * (dinding(x, z) + 0.1), z) for (x0, z0), (x1, z1) in zip(line, line[1:]) for x, z in ((x0 + (x1 - x0) * k / 6, z0 + (z1 - z0) * k / 6) for k in range(7))], 0.55, "Hitam", 6)
        for x in (84, -34):
            y = s * (dinding(x, 106) + 2.4)
            m.tube([(x - 6, y - s * 3, 106), (x - 5, y, 106), (x + 5, y, 106), (x + 6, y - s * 3, 106)], 1.1, "Logam", 8)
        # Kaca spion di tangkai melengkung.
        y = s * dinding(140, 120)
        m.tube([(140, y - s * 2, 118), (146, y + s * 8, 124), (150, y + s * 13, 134)], 1.2, "Logam", 8)
        m.blob((151, y + s * 15, 142), (3.4, 7.0, 10.5), "Hitam", 3.6, 16, 10)
        m.blob((148.6, y + s * 15, 142), (1.6, 5.8, 9.0), "Logam", 3.6, 16, 8)
        # Tangga pijak dan penahan lumpur.
        m.box((-14 if s < 0 else 70, 78 * s - 9, 34), (70 if s < 0 else 112, 78 * s + 9, 38), "Besi", grain=0)
        m.sheet([[(-190, s * 66 + y, z) for y in (-13, 0, 13)] for z in (44, 30, 14)], "Hitam")
    front = lambda y, z, out=0.0: (max(x for x in np.linspace(170, 223, 54) if dinding(x, z) >= abs(y) - 0.5 or x < 172) + out, y, z)
    # Karet kaca depan dan belakang.
    slope = lambda z: float(np.interp(z, (126, 200), (164, 108)))
    m.tube(ring([(slope(z) + 1.0, y, z) for y, z in bulat(-66, 66, 133, 192, 11)]), 2.0, "Hitam", 8)
    m.tube(ring([(-219.5 + 9 * max(0, (z - 176) / 30) ** 2, y, z) for y, z in bulat(-60, 60, 122, 186, 12)]), 1.9, "Hitam", 8)
    # Rumbai merah emas di atas kaca depan, dan penyeka hujan.
    ys = np.linspace(-62, 62, 32)
    m.sheet([[(slope(z) - 5 + 0.6 * math.sin(i * 1.7), y, z - (2.6 * (i % 2) if z < 180 else 0)) for i, y in enumerate(ys)] for z in (191, 184, 177)], "Kain_Merah")
    m.sheet([[(slope(z) - 4.2 + 0.6 * math.sin(i * 1.7), y, z - 2.6 * (i % 2)) for i, y in enumerate(ys)] for z in (180, 176.5)], "Kain_Emas")
    for y in (-34, 20):
        m.tube([(slope(133) + 4, y, 131), (slope(142) + 3.4, y + 12, 142), (slope(154) + 3, y + 30, 154)], 0.9, "Hitam", 6)
    # Muka: kisi, lampu bulat berbingkai, lampu sein, dan lambang kecil.
    m.tube(ring([(226.0 - 2.5 * (abs(y) / 40) ** 2, y, z) for y, z in bulat(-40, 40, 70, 94, 8)]), 2.0, "Logam", 8)
    m.box((214, -39, 71), (223.8, 39, 93), "Hitam", grain=1)
    for z in np.linspace(74.5, 89.5, 5):
        m.tube([(226.0 - 2.5 * (y / 40) ** 2, y, z) for y in np.linspace(-38, 38, 9)], 0.95, "Logam", 7)
    m.lathe([(0, 225), (6.5, 225), (6.5, 228.2), (0, 229)], "Cat_Merah", 20, (0, 0, 82), 0)
    for y in (-57, 57):
        x = 214 - 211
        m.lathe([(0, 211), (13.5, 211), (13.5, 218), (11, 221.4), (6, 223.2), (0, 223.8)], "Lampion_Nyala", 28, (x, y, 82), 0)
        m.lathe([(13.2, 206), (17.2, 206), (17.6, 216), (16.2, 220.2), (14.2, 220.4), (13.2, 217)], "Logam", 28, (x, y, 82), 0)
        m.blob((213, y * 1.17, 104), (5.5, 7.5, 3.6), "Jeruk", 3.0, 16, 8)
    # Bemper pipa yang membelok ke samping, dan pelat nomor.
    for end, sign in ((229, 1), (-228, -1)):
        curve = [(end - sign * (0 if abs(y) < 60 else 22 * ((abs(y) - 60) / 24) ** 1.8), y, 52) for y in np.linspace(-84, 84, 25)]
        m.tube(curve, 4.6, "Logam", 12)
        for y in (-70, 70):
            m.ball((curve[2 if y < 0 else -3][0], y, 52), (6.2, 5.4, 6.2), "Hitam", 14, 9)
        x0, x1 = sorted((end + sign * 3.5, end + sign * 5.2))
        m.box((x0, -19, 45), (x1, 19, 58), "Hitam", grain=1)
        m.box((x0 + sign * 0.4, -17.6, 46.4), (x1 + sign * 0.4, 17.6, 56.6), "Cat_Putih", grain=1)
        for y in np.linspace(-12.5, 12.5, 6):
            m.box((x0 + sign * 1.0, y - 1.7, 48.6), (x1 + sign * 0.8, y + 1.7, 54.4), "Hitam", grain=2)
    # Buntut: dua daun pintu, engsel, gagang, dan lampu merah.
    m.tube([(-222.4 + 0.02 * (z - 90), 0, z) for z in np.linspace(58, 116, 8)], 0.6, "Hitam", 6)
    m.tube([(-225, 5, 98), (-227, 6, 98), (-227, 16, 98), (-225, 17, 98)], 1.1, "Logam", 8)
    for y in (-67, 67):
        m.blob((-220.5, y, 104), (3.6, 5.6, 10.5), "Cat_Merah", 3.4, 16, 10)
        m.blob((-220.5, y, 88), (3.4, 5.4, 4.6), "Jeruk", 3.4, 16, 8)
    m.tube([(-236, 48, 34), (-190, 48, 36), (-150, 40, 38)], 3.2, "Besi", 10)
    m.box((-212, -76, 38), (208, 76, 50), "Besi", grain=0)
    # Bangku panjang berjok empuk di kedua sisi, setir, dan jok sopir.
    for s in (-1, 1):
        m.box((-196, 40 * s - 18, 56), (20, 40 * s + 18, 70), "Kayu", grain=0)
        for x in np.linspace(-196, -34, 4):
            m.blob((x + 27, 40 * s, 75), (26.6, 18.6, 6.4), "Kain_Biru", 4.2, 22, 9)
    m.blob((74, 40, 72), (24, 22, 7), "Kain_Biru", 4.0, 22, 9), m.blob((48, 40, 104), (6, 21, 28), "Kain_Biru", 4.0, 22, 12)
    m.box((52, 22, 50), (94, 58, 68), "Besi", grain=0)
    m.tube([(118 + 5 * math.sin(a), 40 + 17 * math.cos(a), 116 + 15 * math.sin(a)) for a in np.linspace(0, TAU, 28)], 1.7, "Hitam", 8)
    m.tube([(118, 40, 116), (142, 40, 96)], 2.2, "Hitam", 8), m.ball((117, 40, 116), (3.4, 5, 5), "Hitam", 14, 9)
    for a in (0.5, 2.6, 4.7):
        m.tube([(118, 40, 116), (118 + 5 * math.sin(a), 40 + 16 * math.cos(a), 116 + 14 * math.sin(a))], 1.1, "Logam", 6)
    m.box((136, -74, 98), (156, 74, 122), "Hitam", grain=1)
    # Rak atap dari pipa, sudutnya membulat.
    loop = bulat(-200, 98, -80, 80, 14, 5)
    for z in (212, 219):
        m.tube(ring([(x, y, z) for x, y in loop]), 2.2 if z > 215 else 1.5, "Logam", 9)
    for x in (-184, -125, -50, 24, 84):
        for y in (-80, 80):
            m.tube([(x, y * 0.93, 202), (x, y * 0.985, 208), (x, y, 219)], 1.8, "Logam", 8)
    for x in (-200, 98):
        for y in (-52, 0, 52):
            m.tube([(x, y, 203), (x, y, 219)], 1.8, "Logam", 8)
    m.build(1.2)
    m = Model("SM_RodaAngkot")
    m.lathe([(0, -9), (21, -9), (23, -11.5), (31, -12), (36, -9.5), (37.4, -6), (37.4, 6), (36, 9.5), (31, 12), (23, 11.5), (21, 9), (0, 9)], "Hitam", 40, (0, 0, 0), 1)
    # Kembang ban dan garis putih di dindingnya.
    for k in range(26):
        a = TAU * k / 26
        for y, d in ((-6.2, 0.05), (0, -0.05), (6.2, 0.05)):
            c, e = math.cos(a + d), math.sin(a + d)
            m.beam((36.4 * c, y - 2.4, 36.4 * e), (36.4 * c, y + 2.4, 36.4 * e), 5.4, 3.4, "Hitam", (c, 0, e))
    for s in (-1, 1):
        m.lathe([(0, 11.2 * s), (17, 11.2 * s), (18, 12.4 * s), (6, 13.6 * s), (0, 14 * s)][::s], "Logam", 22, (0, 0, 0), 1)
        for a in np.arange(6) * TAU / 6:
            m.ball((11.5 * math.cos(a), 13.2 * s, 11.5 * math.sin(a)), (1.8, 1.4, 1.8), "Hitam", 8, 6)
    m.build(0)
    # Ganjal kayu: miringnya menghadap ke roda, yaitu ke +X.
    m = Model("SM_Ganjal")
    m.prism([(0, -15), (0, 15), (21, -15)], 1, -11, 11, "Kayu")
    m.tube([(-15, 0, 10), (-25, 4, 8), (-30, 0, 4)], 1.2, "Rafia", 6)
    m.build(0.5)


def layar():
    """Layar tancap: kain yang diikat ke rangka bambu. Titik nol di tanah, tengah layar, menghadap Y-. Batas kainnya dipakai RdtBalai.cpp."""
    m = Model("SM_LayarBalai")
    half, low, top = 700.0, 196.0, 1040.0
    rows = []
    for v in np.linspace(0, 1, 15):
        row = []
        for u in np.linspace(-1, 1, 33):
            # Kain diikat di tepi: di antara ikatan ia melengkung, di tengah ia sedikit kembung ditiup angin.
            slack = 5.0 * abs(math.sin((u + 1) * 5 * math.pi)) * (max(0, 1 - 7 * v) + max(0, 7 * v - 6))
            puff = -16.0 * math.cos(u * math.pi / 2) * math.sin(v * math.pi) + 2.2 * math.sin(u * 17 + v * 5) * math.sin(v * math.pi)
            row.append((u * half, puff, low + (top - low) * v + (slack if v < 0.5 else -slack)))
        rows.append(row)
    m.sheet(rows, "Layar_Film")
    # Kelim gelap di sekeliling kain.
    for v0, v1 in ((0, 0.028), (0.972, 1)):
        m.sheet([[(x, y - 1.2, z + (top - low) * (d - (0 if v0 == 0 else 1))) for x, y, z in rows[0 if v0 == 0 else -1]] for d in (v0, v1)], "Kain_Biru")
    for side in (-1, 1):
        m.sheet([[(side * (half - w), y - 1.2, z) for x, y, z in (r[0 if side < 0 else -1] for r in rows)] for w in (0, 22)], "Kain_Biru")
    # Rangka bambu berbuku, disambung ikatan tali.
    def buluh(a, b, r):
        a, b = np.array(a, float), np.array(b, float)
        long = np.linalg.norm(b - a)
        steps = max(2, int(long / 58))
        pts, rad = [], []
        for i in range(steps + 1):
            for d, k in ((-3, 1.0), (0, 1.14), (3, 1.0)):
                t = min(1.0, max(0.0, (i * long / steps + d) / long))
                pts.append(tuple(a + (b - a) * t))
                rad.append(r * k * (1.06 - 0.16 * t))
        keep = [0] + [i for i in range(1, len(pts)) if pts[i] != pts[i - 1]]
        m.tube([pts[i] for i in keep], [rad[i] for i in keep], "Bambu", 14)
    post = half + 46
    for s in (-1, 1):
        buluh((s * post, 6, -40), (s * (post - 6), 6, top + 110), 11)
        buluh((s * post, 6, 560), (s * (post + 40), 330, -30), 8)
        for z in (low - 26, top + 34):
            m.lathe([(13.5, -9), (15, -6), (15, 6), (13.5, 9)], "Rafia", 16, (s * post, 6, z))
        for v in np.linspace(0.03, 0.97, 8):
            z = low + (top - low) * v
            m.tube([(s * (half - 8), -3, z), (s * (half + 16), -5, z - 2), (s * (post - 9), 0, z + 3)], 1.5, "Rafia", 6)
    for z in (low - 26, top + 34):
        buluh((-post - 40, 0, z), (post + 40, 0, z + 5), 9)
    for u in np.linspace(-1, 1, 11):
        for z0, z1 in ((top - 8, top + 28), (low + 8, low - 20)):
            m.tube([(u * (half - 14), -3, z0), (u * (half - 10), -6, (z0 + z1) / 2), (u * (half - 6), -2, z1)], 1.5, "Rafia", 6)
    m.build(0)


def ikat():
    """Tali pengikat sepanjang 100 cm di sumbu X, dengan simpul di pangkalnya."""
    m = Model("SM_TaliIkat")
    m.tube([(x, 0, 0) for x in np.linspace(0, 100, 9)], 1.5, "Rafia", 7)
    m.ball((3, 0, 0), (3.6, 3.2, 3.2), "Rafia", 10, 7)
    m.build(0)


def jalan():
    """Satu ruas jalan atas sepanjang 4000 cm yang ujungnya bersambung sendiri. Kiri lereng naik, kanan lembah."""
    long, step = 4000.0, 100.0
    m = Model("SM_JalanAtas")
    xs = np.arange(0, long + 1, step)
    ys = np.array([-7000, -4800, -3300, -2300, -1700, -1250, -920, -700, -560, -450, -370, -310, -250, -180, -110, -40, 40, 110, 180, 250, 310, 370, 440, 540, 700, 960, 1400, 2100, 3200, 4800, 7000], float)
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    w = TAU / long

    def ombak(x, y, k, p):
        return np.sin(x * w * k + p + y * 0.0016) * np.cos(y * 0.0021 * k + p * 1.7)
    left, right = np.maximum(-gy - 420, 0), np.maximum(gy - 420, 0)
    z = 900 * (1 - np.exp(-left / 900)) + 0.16 * left - 1500 * (1 - np.exp(-(right / 1300) ** 1.2)) + 0.10 * right
    z = z + (70 * ombak(gx, gy, 2, 0.4) + 44 * ombak(gx, gy, 5, 1.9)) * ramp(100, 900, left + right) + 3.0 * ombak(gx, gy, 9, 0.7)
    # Dua bekas roda sedikit lebih rendah.
    z = z - 5 * np.exp(-((np.abs(gy) - 80) / 34.0) ** 2)
    wet = np.abs(gy) - 285 + 26 * ombak(gx, gy, 6, 2.2) + 18 * ombak(gx, gy, 11, 0.3)
    kisi(m, xs, ys, z, wet, "Tanah", "Rumput")
    # Tebing tanah di kiri, batu lepas, dan patok di kanan.
    for k in range(20):
        x, side = rng.uniform(60, long - 60), rng.choice((-1, 1))
        y = side * rng.uniform(300, 420)
        r = rng.uniform(8, 26)
        m.blob((x, y, r * 0.3), (r * 1.2, r, r * 0.8), "Batu", 2.8, 10, 6, 0.3)
    for k in range(5):
        x = 400 + 800 * k
        m.box((x - 7, 372, -12), (x + 7, 386, 62), "Cat_Putih", grain=2), m.box((x - 7.4, 371.6, 40), (x + 7.4, 386.4, 54), "Cat_Merah", grain=2)
    m.build(0)


def dahan(m, a, b, r0, r1, n=7):
    a, b = np.array(a, float), np.array(b, float)
    pts = [a + (b - a) * t + np.array((0, 0, 22 * math.sin(t * 5.1))) + rng.normal(0, 5, 3) * (0 < t < 1) for t in np.linspace(0, 1, n)]
    m.tube(pts, np.linspace(r0, r1, n), "Kulit_Kayu", 9)
    return pts


def dahan_jalan():
    """Pohon tua di tepi kiri dengan satu dahan rebah melintang di atas jalan. Dahannya melengkung oleh beratnya sendiri, dan daunnya menjuntai."""
    own = np.random.default_rng(77)
    m = Model("SM_DahanJalan")

    def batang(pts, r0, r1, n, sides, knots=0.0):
        """Kayu yang tebalnya tidak rata, lewat titik-titik kendali yang dihaluskan."""
        pts = np.array(pts, float)
        t, u = np.linspace(0, 1, len(pts)), np.linspace(0, 1, n)
        path = np.stack([np.interp(u, t, pts[:, k]) for k in range(3)], 1)
        for _ in range(3):
            path[1:-1] = (path[:-2] + 2 * path[1:-1] + path[2:]) / 4
        thick = (r0 + (r1 - r0) * u ** 0.8) * (1 + knots * own.uniform(-1, 1, n))
        m.tube(list(path), list(thick), "Kulit_Kayu", sides)
        return path

    def rimbun(at, way, long):
        """Ranting kecil dengan daun di sepanjang badannya, ujungnya merunduk."""
        at, way = np.array(at, float), np.array(way, float)
        way /= np.linalg.norm(way)
        path = batang([at, at + way * long * 0.5 + (0, 0, 4), at + way * long - (0, 0, long * 0.28)], 2.2, 0.7, 6, 5)
        for k, p in enumerate(path[1:]):
            leaf_cluster(m, tuple(p + own.normal(0, 3.5, 3)), own.uniform(12, 19), 9 + 2 * k, "Daun_Gelap" if (k + int(at[1])) % 3 else "Daun")

    trunk = batang([(26, -540, -70), (8, -522, 60), (-6, -500, 220), (-14, -482, 350), (4, -496, 500), (22, -520, 680)], 44, 20, 18, 16, 0.07)
    for k in range(6):
        a = TAU * k / 6 + 0.4
        out = np.array((math.cos(a), math.sin(a), 0))
        batang([(12, -528, 46), np.array((14, -528, 4)) + out * 44, np.array((16, -528, -42)) + out * own.uniform(84, 120)], 20, 6, 7, 9, 0.08)
    limb = batang([(-14, -486, 338), (-10, -400, 368), (2, -290, 366), (6, -170, 346), (-6, -60, 326), (4, 40, 312)], 21, 4, 22, 12, 0.10)
    for k in range(5, 22):
        for turn in range(5):
            a = TAU * (turn + own.uniform(-0.3, 0.3)) / 5
            rimbun(limb[k], (math.cos(a), own.uniform(0.1, 0.9), 0.8 * math.sin(a) + 0.1), own.uniform(34, 70))
    # Dua cabang sedang di atasnya, dan tajuk di puncak, supaya pohonnya tidak gundul.
    for root, tip in ((trunk[11], (90, -330, 560)), (trunk[13], (-120, -380, 640)), (trunk[14], (60, -640, 690)), (trunk[17], (10, -470, 800))):
        root, tip = np.array(root), np.array(tip, float)
        arm = batang([root, (root + tip) / 2 + (0, 0, 24), tip], 11, 3, 10, 8, 0.1)
        for p in arm[3:]:
            for _ in range(7):
                rimbun(p, own.normal(0, 1, 3) + (0, 0, 0.35), own.uniform(46, 84))
    m.build(0)


def halang():
    """Kabel yang kendur di atas jalan, dan dahan yang menjulur dari kiri. Titik asal di tengah jalan."""
    m = Model("SM_KabelRendah")
    for s in (-1, 1):
        m.tube([(0, 440 * s, -60), (3, 436 * s, 560)], [13, 10], "Kulit_Kayu", 12)
        m.beam((0, 470 * s, 520), (0, 390 * s, 520), 10, 10, "Kayu")
    for off, low in ((0, 330), (16, 352)):
        m.tube([(off, y, low + (524 - low) * (y / 436) ** 2) for y in np.linspace(-436, 436, 25)], 2.6, "Hitam", 7)
    # Kain yang tersangkut, supaya kabelnya kelihatan waktu kena sorot.
    for k, y in enumerate((-120, -46, 38, 112)):
        z = 330 + 194 * (y / 436) ** 2
        rows = [[(1.5 * math.sin(i * 1.3 + k), y + dy, z - 34 * i / 4) for dy in (-15, 0, 15)] for i in range(5)]
        m.sheet(rows, ("Kain_Merah", "Kain_Putih", "Kain_Emas", "Kain_Putih")[k])
    m.build(0)
    dahan_jalan()
    # Longsoran yang menutup jalan.
    m = Model("SM_Longsor")
    for k in range(60):
        y, u = rng.uniform(-560, 380), rng.random()
        r = rng.uniform(22, 92) * (1.2 - 0.6 * u)
        m.blob((rng.normal(0, 130), y, 210 * u * max(0.15, 1 - (y + 160) ** 2 / 340000)), (r * 1.2, r * 1.1, r * 0.8), "Batu" if k % 3 else "Tanah_Gelap", 2.8, 10, 6, 0.35)
    m.blob((0, -120, 0), (330, 560, 150), "Tanah_Gelap", 2.2, 26, 10, 0.18)
    m.build(0)


def setapak():
    """Jalan setapak penyambung antar tempat, 3600 cm. Lengkung dan turunnya sama dengan ARdtTrail::Path. Di 1650 dipotong parit dengan satu batu pijakan, di 2650 ada batang rebah."""
    m = Model("SM_TanahSetapak")
    lengkung = lambda x: 170 * np.sin(np.clip(x, -300, 3900) * TAU / 3600)
    turun = lambda x: -0.06 * np.clip(x, -300, 3900)
    xs = np.unique(np.concatenate([np.arange(-4200, -600, 400), np.arange(-600, 4201, 75), np.arange(1470, 1831, 24), np.arange(4600, 8200, 400)]).astype(float))
    ys = np.array([-7000, -4800, -3300, -2300, -1700, -1250, -920, -700, -560, -450, -370, -310, -250, -190, -140, -100, -70, -35, 0, 35, 70, 100, 140, 190, 250, 310, 370, 440, 540, 700, 960, 1400, 2100, 3200, 4800, 7000], float)
    gx, off = np.meshgrid(xs, ys, indexing="ij")
    gy = off + lengkung(gx)
    left, right = np.maximum(-off - 330, 0), np.maximum(off - 330, 0)
    rumpil = ramp(60, 700, left + right)
    z = turun(gx) + 1100 * (1 - np.exp(-left / 1500)) - 1300 * (1 - np.exp(-(right / 1500) ** 1.3))
    z = z + (60 * np.sin(gx / 610 + off / 900) + 34 * np.sin(gx / 270 + 1.3 - off / 420)) * rumpil + 3 * np.sin(gx / 83) * np.cos(off / 71)
    z = z - 5 * np.exp(-(off / 60) ** 2)
    d = gx - 1650 - 18 * np.sin(off / 110)
    z = z - 58 * np.exp(-(np.abs(d) / 118) ** 6)
    wet = np.minimum(np.abs(off) - 88 + 20 * np.sin(gx / 130) + 12 * np.sin(gx / 47 + 1), np.abs(d) - 118 + 9 * np.sin(off / 37))
    part = {}
    for mat in ("Rumput", "Tanah"):
        part[mat] = m.begin(kind="sheet", size=0)
        m.parts[part[mat]]["halus"] = True
    # kisi() menganggap y tetap per lajur, jadi lengkungnya ditambahkan ke titiknya di sini.
    for i in range(len(xs) - 1):
        for j in range(len(ys) - 1):
            quad = [((gx[a, b], gy[a, b], z[a, b]), wet[a, b] + 1e-6) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))]
            for mat, sign in (("Rumput", 1), ("Tanah", -1)):
                cut = []
                for (p, s), (q, t) in zip(quad, quad[1:] + quad[:1]):
                    if s * sign >= 0:
                        cut.append(p)
                    if (s >= 0) != (t >= 0):
                        k = s / (s - t)
                        cut.append(tuple(p[n] + (q[n] - p[n]) * k for n in range(3)))
                if len(cut) > 2:
                    m.poly(cut, mat, part[mat])
    mid = lengkung(1650.0)
    m.blob((1650, mid, turun(1650) - 34), (40, 58, 32), "Batu", 3.4, 16, 10, 0.08)
    for k in range(18):
        s, r = rng.choice((-1, 1)), rng.uniform(9, 24)
        y = mid + s * rng.uniform(130, 420)
        m.blob((1650 + rng.uniform(-90, 90), y, turun(1650) - 52 + r * 0.2), (r * 1.3, r, r * 0.7), "Batu", 2.8, 10, 6, 0.25)
    c = lengkung(2650.0)
    b = turun(2650.0)
    dahan(m, (2610, c - 330, b + 40), (2690, c + 300, b + 14), 24, 17, 11)
    dahan(m, (2620, c - 260, b + 40), (2540, c - 360, b + 190), 9, 3, 6)
    for k in range(26):
        x = -200 + k * 150
        s = 1 if k % 2 else -1
        r = rng.uniform(7, 20)
        m.blob((x, lengkung(x) + s * rng.uniform(105, 170), turun(x) + r * 0.2), (r * 1.3, r, r * 0.8), "Batu", 2.8, 10, 6, 0.3)
    m.build(0)
    w = Model("SM_AirSungaiSetapak")
    part = w.begin(kind="sheet", size=0)
    wy = np.linspace(-1500, 330, 40)
    for a, c in zip(wy, wy[1:]):
        h = lambda y: turun(1650) - 40 + 1100 * (1 - math.exp(-max(-y - 330, 0) / 1500))
        w.poly([(1530, mid + a, h(a)), (1530, mid + c, h(c)), (1770, mid + c, h(c)), (1770, mid + a, h(a))], "M_Air", part)
    w.build(0)


MADE = {"setapak": setapak, "tanah": tanah, "tratag": tratag, "proyektor": proyektor, "bayang": bayang, "hias": hias, "angkot": angkot, "ikat": ikat, "layar": layar, "jalan": jalan, "halang": halang}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
