"""Membuat benda bagian Tangga Ambruk: ruang tangga yang anak tangganya copot, dan barang Nenek yang dipanjat Damar di halaman.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_tangga.py -- semua   (atau nama fungsinya, dipisah koma)
Ukurannya ada di denah.py dan RdtStairs.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import denah
from bentuk import Model
from buat_model import moving_box

rng = np.random.default_rng(808)
TAU = 2 * math.pi
LX, LY, HIGH = denah.TANGGA
EDGE = denah.TANGGA_TEPI
CLOTHS = ("Kain_Merah", "Kain_Biru", "Kain_Hijau", "Kain_Putih", "Batik")


def planks(m, x0, x1, y0, y1, z0, z1, mat="Papan", wide=24):
    """Papan berjajar sepanjang X, dengan warna dan lebar yang tidak sama persis."""
    y = y0
    while y < y1 - 2:
        w = min(wide + rng.uniform(-3, 3), y1 - y)
        if y1 - y - w < 8:
            w = y1 - y
        m.tint = rng.random()
        m.box((x0, y + 0.3, z0), (x1, y + w - 0.3, z1), mat)
        y += w
    m.tint = 0


def wall(m, axis, at, half, face, hole=None):
    """Satu dinding tiga lantai: papan hijau di bawah, kertas dinding, dan lis kayu di tiap lantai."""
    def flat(a, z, wa, wz, off, mat):
        if axis == 1:
            m.quad((a, at + face * off, z), (wa, 0, 0), (0, 0, wz), (0, face, 0), mat)
        else:
            m.quad((at + face * off, a, z), (0, wa, 0), (0, 0, wz), (face, 0, 0), mat)

    def slab(a0, a1, z0, z1, deep, mat):
        q0, q1 = sorted((at, at + face * deep))
        m.box((a0, q0, z0), (a1, q1, z1), mat) if axis == 1 else m.box((q0, a0, z0), (q1, a1, z1), mat)

    pieces = [(-half, half, 94, HIGH)]
    if hole:
        h0, h1, z0, z1 = hole
        pieces = [(-half, h0, 94, HIGH), (h1, half, 94, HIGH), (h0, h1, 94, z0), (h0, h1, z1, HIGH)]
    for a0, a1, z0, z1 in pieces:
        u, v = ((a1 - a0) / 2, 0, 0) if axis == 1 else (0, (a1 - a0) / 2, 0), (0, 0, (z1 - z0) / 2)
        middle = ((a0 + a1) / 2, at, (z0 + z1) / 2) if axis == 1 else (at, (a0 + a1) / 2, (z0 + z1) / 2)
        m.grid(middle, u, v, (0, face, 0) if axis == 1 else (face, 0, 0), "Kertas", 120)
    flat(0, 48, half, 48, 0.1, "Kayu")
    a = -half
    while a < half - 1:
        m.tint = rng.random() * 0.5
        slab(a + 0.4, min(a + 24.6, half), 12, 90, 2, "Cat_Hijau")
        a += 25
    m.tint = 0
    slab(-half, half, 0, 13, 3.6, "Kayu")
    slab(-half, half, 88, 96, 5.5, "Kayu")
    for z in (296, 546, 826):
        slab(-half, half, z - 26, z - 14, 4.5, "Kayu")
    slab(-half, half, HIGH - 14, HIGH, 6, "Kayu")


def stringer(m, a, b):
    """Balok miring di dinding belakang bekas tempat anak tangganya menempel, dengan sisa papan yang patah."""
    (x0, z0), (x1, z1) = a, b
    way = np.array((x1 - x0, z1 - z0), float)
    long = np.linalg.norm(way)
    way /= long
    off = np.array((-way[1], way[0]))
    if off[1] < 0:
        off = -off
    outline = [np.array((x0, z0)) - off * 4, np.array((x1, z1)) - off * 4, np.array((x1, z1)) + off * 22, np.array((x0, z0)) + off * 22]
    m.prism([(p[1], p[0]) for p in outline], 1, -LY + 0.5, -LY + 9, "Kayu")
    count = int(abs(x1 - x0) / 46)
    for i in range(1, count):
        t = i / count
        x, z = x0 + (x1 - x0) * t, z0 + (z1 - z0) * t + 16
        # Pangkal papan yang patah: pendek, compang-camping, dan ada yang tinggal paku.
        if rng.random() < 0.26:
            m.tube([(x, -LY + 8, z), (x, -LY + 15, z + 1)], 0.8, "Besi", 6)
            continue
        reach = rng.uniform(14, 34)
        m.tint = rng.random()
        m.box((x - 15, -LY + 2, z - 3), (x + 15, -LY + reach, z + 3), "Kayu_Muda", turn=(0, rng.uniform(-9, 3)), pivot=(x, -LY, z))
        for k in range(3):
            q = x - 11 + k * 10 + rng.uniform(-3, 3)
            m.prism([(z - 2.6, q - 3), (z - 2.6, q + 3), (z + 2.4, q + 1.4), (z + 2.4, q - 1.6)], 1, -LY + reach - 2, -LY + reach + rng.uniform(3, 12), "Kayu_Muda")
    m.tint = 0


def ruang_tangga():
    m = Model("SM_RuangTangga")
    m.quad((0, 0, -4), (LX, 0, 0), (0, LY, 0), (0, 0, 1), "Kayu")
    planks(m, -LX, LX, -LY, LY, -4, 0, "Papan", 30)
    m.hull((-LX, -LY, -20), (LX, LY, 0))
    wx, _, wz = denah.TANGGA_JENDELA
    hole = (wx - 70, wx + 70, wz - 84, wz + 84)
    wall(m, 1, -LY, LX, 1, hole)
    wall(m, 1, LY, LX, -1)
    wall(m, 0, -LX, LY, 1)
    wall(m, 0, LX, LY, -1)
    m.hull((-LX, -LY - 20, 0), (LX, -LY, HIGH))
    m.hull((-LX, LY, 0), (LX, LY + 20, HIGH))
    m.hull((-LX - 20, -LY, 0), (-LX, LY, HIGH))
    m.hull((LX, -LY, 0), (LX + 20, LY, HIGH))
    # Jendela tinggi di tengah: satu-satunya cahaya dari luar.
    m.quad((wx, -LY + 0.5, wz), (70, 0, 0), (0, 0, 84), (0, 1, 0), "Jendela_Senja")
    for lo, hi in (((-82, -95), (82, -82)), ((-82, 82), (82, 95)), ((-82, -82), (-68, 82)), ((68, -82), (82, 82)), ((-4, -82), (4, 82)), ((-68, -4), (68, 4))):
        m.box((wx + lo[0], -LY, wz + lo[1]), (wx + hi[0], -LY + 14, wz + hi[1]), "Kayu")
    m.box((wx - 90, -LY, wz - 102), (wx + 90, -LY + 22, wz - 95), "Kayu")
    for s in (-1, 1):
        for k in range(5):
            x = wx + s * (88 + k * 9)
            m.tube([(x, -LY + 16 + 4 * (k % 2), wz + 98 - h * 21) for h in range(10)], 5.6, "Kain_Merah", 8)
    m.tube([(wx - 138, -LY + 18, wz + 102), (wx + 138, -LY + 18, wz + 102)], 2.4, "Kayu_Muda", 10)
    # Langit-langit dan baloknya.
    m.grid((0, 0, HIGH), (LX, 0, 0), (0, LY, 0), (0, 0, -1), "Plester", 120)
    m.hull((-LX, -LY, HIGH), (LX, LY, HIGH + 20))
    for x in range(-560, 600, 160):
        m.box((x - 9, -LY, HIGH - 16), (x + 9, LY, HIGH), "Kayu", skip=("z+", "y+", "y-"))
    # Pintu kucing di bordes atas: kusen putih, dan cahaya luar di balik daunnya yang berayun.
    kx, kz, kw, kh = denah.TANGGA_KUCING
    m.quad((kx, -LY + 0.6, kz + kh / 2), (kw, 0, 0), (0, 0, kh / 2), (0, 1, 0), "Jendela_Senja")
    for lo, hi in (((-kw - 11, 0), (-kw, kh + 11)), ((kw, 0), (kw + 11, kh + 11)), ((-kw - 11, kh), (kw + 11, kh + 11))):
        m.box((kx + lo[0], -LY, kz + lo[1]), (kx + hi[0], -LY + 10, kz + hi[1]), "Cat_Putih")
    m.box((kx - kw - 11, -LY, kz), (kx + kw + 11, -LY + 14, kz + 4), "Kayu_Muda")
    # Balok tangga yang tersisa: dari lantai ke bordes kanan, lalu kiri, lalu kanan atas.
    b = denah.TANGGA_BORDES
    stringer(m, (-600, 0), (318, 184))
    stringer(m, (b[0][0], b[0][2] + 6), (b[1][1], b[1][2] - 24))
    stringer(m, (b[1][1], b[1][2] + 6), (b[2][0], b[2][2] - 24))
    for x0, top in denah.TANGGA_POTONG:
        potongan(m, x0, top, -LY + 9, EDGE)
    # Tiga anak tangga pertama masih utuh.
    for x0, x1, top in denah.TANGGA_SISA:
        m.tint = rng.random()
        m.box((x0, -LY + 9, top - 5), (x1 + 4, EDGE, top), "Papan")
        m.tint = 0
        m.box((x0 + 2, -LY + 9, 0), (x1, EDGE - 4, top - 5), "Cat_Putih")
        m.hull((x0, -LY, 0), (x1, EDGE, top))
    # Bordes: papan tebal di atas balok, ditopang siku.
    for x0, x1, top in b:
        planks(m, x0, x1, -LY, EDGE, top - 6, top)
        m.box((x0, -LY, top - 22), (x0 + 12, EDGE, top - 6), "Kayu")
        m.box((x1 - 12, -LY, top - 22), (x1, EDGE, top - 6), "Kayu")
        m.box((x0, EDGE - 12, top - 22), (x1, EDGE, top - 6), "Kayu")
        m.quad(((x0 + x1) / 2, (EDGE - LY) / 2, top - 7), ((x1 - x0) / 2, 0, 0), (0, (EDGE + LY) / 2, 0), (0, 0, -1), "Kayu")
        m.hull((x0, -LY, top - 22), (x1, EDGE, top))
        wall_x, s = (LX, -1) if x1 > 600 else (-LX, 1)
        for y in (-330, -90):
            m.beam((wall_x + s * 3, y, top - 96), (wall_x + s * 86, y, top - 24), 9, 9, "Kayu", (0, 1, 0))
    # Karpet kecil di tiap bordes, dan foto keluarga yang miring di sepanjang tangga.
    for (x0, x1, top), mat in zip(b, ("Batik", "Kain_Merah", "Batik")):
        m.box((x0 + 22, -300, top), (x1 - 22, -90, top + 0.9), mat)
    for x, z, w, h, r in ((-470, 212, 26, 34, 4), (-330, 350, 22, 28, -7), (-180, 330, 30, 24, 3), (170, 420, 24, 32, -5), (300, 470, 30, 24, 8), (540, 480, 26, 34, -3), (-430, 720, 26, 34, 6), (240, 700, 32, 26, -6), (460, 980, 26, 32, 2)):
        a = math.radians(r)
        u, v = np.array((math.cos(a), 0, math.sin(a))), np.array((-math.sin(a), 0, math.cos(a)))
        c = np.array((x, -LY + 3.2, z))
        for s in (-1, 1):
            m.beam(tuple(c + u * s * w - v * (h + 3)), tuple(c + u * s * w + v * (h + 3)), 6, 6, "Kayu_Muda", (0, 1, 0))
            m.beam(tuple(c + v * s * h - u * (w + 3)), tuple(c + v * s * h + u * (w + 3)), 6, 6, "Kayu_Muda", (0, 1, 0))
        rect = (rng.integers(0, 2) * 0.5, 0, 1, 1)
        m.picture(tuple(c - np.array((0, 1.4, 0))), tuple(u * w), tuple(v * h), (0, 1, 0), "Lukisan", (0, 0, 1, 1) if rect[0] == 0 else (0, 0, 1, 1))
    # Kawat katrol cucian: dua baris, supaya kepala Kirana lewat di tengahnya.
    _, k1, floor, lane = denah.TANGGA_KATROL
    wire = floor + 262
    for y in (lane - 50, lane + 50):
        m.tube([(LX - 4, y, wire), (k1 - 75, y, wire)], 1.0, "Besi", 6)
        m.box((k1 - 80, -LY, wire - 5), (k1 - 72, y + 6, wire + 5), "Kayu")
    m.box((k1 - 81, -LY + 1, wire - 40), (k1 - 71, -LY + 8, wire + 30), "Kayu")
    # Rak koper: papan tebal dengan siku besi, separuhnya masih penuh barang.
    r0, r1, front, top = denah.TANGGA_RAK
    planks(m, r0, r1, -LY, front, top - 7, top, "Papan", 30)
    m.box((r0 - 3, front - 1, top - 12), (r1 + 3, front + 3, top - 1), "Kayu")
    for x in (r0 + 14, r1 - 14):
        m.box((x - 3, -LY, top - 92), (x + 3, -LY + 4, top - 7), "Besi")
        m.beam((x, -LY + 3, top - 86), (x, front - 16, top - 10), 5, 4, "Besi", (1, 0, 0))
        m.box((x - 3, -LY, top - 11), (x + 3, front - 8, top - 7), "Besi")
    m.hull((r0, -LY, top - 12), (r1, front, top))
    for x, w, h, mat in ((r0 + 27, 22, 34, "Kain_Merah"), (r0 + 70, 17, 46, "Bufet")):
        m.box((x - w, -LY + 6, top), (x + w, -LY + 24, top + h), mat)
        for q in (-0.55, 0.55):
            m.box((x + w * q - 2, -LY + 5.4, top), (x + w * q + 2, -LY + 24.8, top + h + 0.8), "Kayu_Muda")
        m.tube([(x - 6, -LY + 15, top + h), (x - 5, -LY + 15, top + h + 5), (x + 5, -LY + 15, top + h + 5), (x + 6, -LY + 15, top + h)], 1.2, "Hitam", 6)
    # Pintu loteng di bordes paling atas: kusennya saja, daunnya bergerak sendiri.
    for y in (-252, -144):
        m.box((LX - 9, y - 6, b[2][2]), (LX, y + 6, b[2][2] + 206), "Kayu")
    m.box((LX - 9, -258, b[2][2] + 200), (LX, -138, b[2][2] + 212), "Kayu")
    m.quad((LX - 0.6, -198, b[2][2] + 100), (0, 48, 0), (0, 0, 100), (-1, 0, 0), "Hitam")
    # Tutup lubang tempat Kirana muncul dari dapur.
    hx, hy = denah.TANGGA_MASUK
    for s in (-1, 1):
        m.box((hx - 46, hy + s * 42 - 4, 0), (hx + 46, hy + s * 42 + 4, 3), "Kayu")
        m.box((hx + s * 42 - 4, hy - 46, 0), (hx + s * 42 + 4, hy + 46, 3), "Kayu")
    planks(m, hx - 38, hx + 38, hy - 38, hy + 38, 0, 1.6, "Kayu_Muda", 19)
    m.tube([(hx + 24 + 7 * math.cos(a), hy + 7 * math.sin(a), 3) for a in np.linspace(0, TAU, 17)], 1.1, "Besi", 6)
    return m.build(0.4)


def crumple(m, x, y, z, r, mat):
    """Selembar cucian yang teronggok: lipatannya acak, tepinya jatuh ke bawah."""
    turn, waves = rng.uniform(0, TAU), [(rng.uniform(0.06, 0.15), rng.uniform(0, TAU), rng.uniform(0, TAU), rng.uniform(1.4, 3.2)) for _ in range(5)]
    wide, long = r, r * rng.uniform(0.6, 0.9)
    m.tint = rng.random()
    rows = []
    for v in np.linspace(-1, 1, 15):
        row = []
        for u in np.linspace(-1, 1, 17):
            px, py = wide * u * (1 - 0.18 * v * v), long * v * (1 - 0.18 * u * u)
            fold = sum(h * abs(math.sin(f * (px * math.cos(a) + py * math.sin(a)) + p)) for f, a, p, h in waves)
            edge = max(0.0, max(abs(u), abs(v)) - 0.62) / 0.38
            high = z * (1 - edge) + (2.6 + fold) * (1 - edge ** 2) + 0.5
            row.append((x + px * math.cos(turn) - py * math.sin(turn), y + px * math.sin(turn) + py * math.cos(turn), high))
        rows.append(row)
    m.sheet(rows, mat)
    m.tint = 0


def isi_tangga():
    """Tumpukan cucian yang menahan jatuhnya Kirana, dan barang di pinggir. Tanpa benturan."""
    m = Model("SM_IsiTangga")
    for i in range(46):
        x, y = rng.normal(0, 200), rng.normal(-170, 80)
        if not (-320 < x < 390 and -340 < y < 20):
            continue
        near = math.exp(-((x / 260) ** 2 + ((y + 170) / 110) ** 2))
        crumple(m, x, y, near * rng.uniform(0, 9), rng.uniform(34, 62), str(rng.choice(CLOTHS)))
    # Kaus dan celana yang kakinya menjuntai keluar dari tumpukan.
    for x, y, a, mat in ((-250, -60, 0.4, "Kain_Biru"), (190, -40, 2.4, "Kain_Merah"), (330, -150, 0.1, "Kain_Hijau"), (-60, -20, 1.6, "Batik")):
        way = np.array((math.cos(a), math.sin(a)))
        side = np.array((-way[1], way[0]))
        for s in (-1, 1):
            p = np.array((x, y)) + side * s * 9
            m.tube([(p[0] + way[0] * t, p[1] + way[1] * t, 5 + 5 * math.sin(t / 60 * math.pi)) for t in np.linspace(0, 60, 9)], np.linspace(8.4, 6.2, 9).tolist(), mat, 10)
    moving_box(m, (470, 190, 0), (560, 270, 62), 0)
    moving_box(m, (485, 205, 62.5), (548, 262, 108), 1)
    moving_box(m, (-590, 250, 0), (-510, 340, 56), 1)
    # Keranjang rotan kosong yang terguling.
    m.lathe([(24, 0), (30, 4), (35, 40), (37, 42), (35, 44), (31, 42), (27, 6), (0, 4)], "Rotan", 20, (300, 215, 0))
    return m.build(0.3)


def kulit_tangga():
    """Selubung tak terlihat yang menahan matahari."""
    m = Model("SM_Kulit_Tangga")
    t = 18
    m.box((-LX - t, -LY - t, -40), (LX + t, LY + t, -22), "Papan")
    m.box((-LX - t, -LY - t, HIGH + 22), (LX + t, LY + t, HIGH + 40), "Papan")
    for y in (-LY - t - 20, LY + 22):
        m.box((-LX - t - 20, y, -40), (LX + t + 20, y + t - 2, HIGH + 40), "Papan")
    for x in (-LX - t - 20, LX + 22):
        m.box((x, -LY - t - 20, -40), (x + t - 2, LY + t + 20, HIGH + 40), "Papan")
    return m.build(0)


def potongan(m, x0, top, y0, y1):
    """Dua anak tangga yang masih menempel di dinding. Ujung sebelahnya patah, jadi papannya compang-camping."""
    wide, rise = denah.TANGGA_ANAK
    for i in range(2):
        a, z = x0 + i * wide, top + i * rise
        m.tint = rng.random()
        m.box((a - 3, y0, z - 5), (a + wide, y1, z), "Papan")
        m.tint = 0
        # Papan tegak di bawah tiap anak tangga, dan balok penyangga yang tertanam di dinding.
        if i:
            m.box((a - 1, y0, z - rise), (a + 2, y1 - 5, z - 5), "Cat_Putih")
        for y in (y0 + 26, (y0 + y1) / 2, y1 - 26):
            m.box((a + 6, y - 5, z - 17), (a + wide - 6, y + 5, z - 5), "Kayu")
        m.hull((a - 3, -LY, z - 8), (a + wide, y1, z))
    # Balok miring di kedua sisi mengikuti kemiringan tangga; yang di dinding sudah dibuat bersama ruangnya.
    lean = np.array((wide * 2, rise * 2), float)
    lean /= np.linalg.norm(lean)
    a, b = np.array((x0 - 14, top - 26.0)), np.array((x0 + wide * 2 + 16, top + rise - 9.0))
    m.prism([(a[1] - 9, a[0]), (a[1] + 11, a[0] - 5), (b[1] + 9, b[0]), (b[1] + 1, b[0] + 9), (b[1] - 10, b[0] + 2)], 1, y1 - 9, y1 - 2, "Kayu")
    # Serpihan di kedua ujung yang patah.
    for end, z, way in ((x0 - 3, top, -1), (x0 + wide * 2, top + rise, 1)):
        y = y0 + 6
        while y < y1 - 10:
            w = rng.uniform(7, 15)
            m.box((min(end, end + way * rng.uniform(2, 9)), y, z - 4.4), (max(end, end + way * rng.uniform(2, 9)), y + w, z - 0.6), "Kayu_Muda")
            y += w + rng.uniform(4, 22)
    # Siku besi tua ke dinding.
    for x in (x0 + 16, x0 + wide * 2 - 16):
        m.beam((x, -LY + 2, top - 74), (x, y1 - 60, top - 14), 7, 7, "Kayu", (1, 0, 0))


def lampu_roda():
    """Lampu gantung dari roda pedati. Titik nolnya di tengah permukaan atas roda."""
    m = Model("SM_LampuRoda")
    r = denah.TANGGA_LAMPU[3]
    n = 40
    for i in range(10):
        # Ban kayunya sepuluh potong lengkung, seperti roda sungguhan.
        m.tint = rng.random()
        a = np.linspace(i * TAU / 10 + 0.012, (i + 1) * TAU / 10 - 0.012, 5)
        ring = [(r * math.cos(t), r * math.sin(t)) for t in a] + [((r - 11) * math.cos(t), (r - 11) * math.sin(t)) for t in a[::-1]]
        m.prism(ring, 2, -10, 0, "Papan")
    m.tint = 0
    m.tube([((r + 0.6) * math.cos(a), (r + 0.6) * math.sin(a), -5) for a in np.linspace(0, TAU, n + 1)], 1.8, "Besi", 6)
    m.lathe([(0, -14), (13, -14), (15, -11), (15, 0), (12, 3), (0, 3)], "Kayu", 24)
    for i in range(10):
        a = i * TAU / 10 + 0.31
        c, s = math.cos(a), math.sin(a)
        m.beam((c * 12, s * 12, -4), (c * (r - 8), s * (r - 8), -4), 9, 6, "Kayu")
    # Papan tipis di atas jari-jari: Nenek menaruh tanaman gantung di sini, jadi memang kuat diinjak.
    m.lathe([(r - 9, -1.6), (r - 9, -0.4), (0, -0.4)], "Papan", 32)
    for i in range(6):
        a = i * TAU / 6
        x, y = (r - 5) * math.cos(a), (r - 5) * math.sin(a)
        m.tube([(x, y, -10), (x, y, -17)], 2.0, "Besi", 8)
        m.lathe([(0, -24), (5.0, -24), (6.0, -20), (5.2, -17)], "Kayu_Muda", 14, (x, y, 0))
        m.blob((x, y, -31), (4.8, 4.8, 7.6), "Lampu", 2.0, 14, 9)
    # Rantai ke langit-langit.
    top = HIGH - denah.TANGGA_LAMPU[2]
    for i in range(3):
        a = i * TAU / 3 + 0.5
        m.tube([((r - 6) * math.cos(a), (r - 6) * math.sin(a), 0), (0, 0, 236)], 1.2, "Besi", 6)
    z, k = 236.0, 0
    while z < top:
        side = (3.2, 0) if k % 2 else (0, 3.2)
        m.tube([(side[0] * math.cos(t), side[1] * math.cos(t), z + 6 + 6.4 * math.sin(t)) for t in np.linspace(0, TAU, 13)], 1.1, "Besi", 6)
        z, k = z + 10.4, k + 1
    d = r * 0.96
    for a, b in ((1.0, 0.36), (0.72, 0.72), (0.36, 1.0)):
        m.hull((-d * a, -d * b, -12), (d * a, d * b, 0))
    return m.build(0)


def keranjang_katrol():
    """Keranjang cucian datar di dua kawat. Titik nolnya di tengah alasnya."""
    m = Model("SM_KeranjangKatrol")
    for i in range(11):
        a = -55 + i * 11
        m.box((a - 4.8, -55, -4 + (i % 2) * 0.8), (a + 4.8, 55, -1 + (i % 2) * 0.8), "Rotan")
        m.box((-55, a - 4.8, -2.6 - (i % 2) * 0.8), (55, a + 4.8, -0.4 - (i % 2) * 0.8), "Rotan")
    rim = [(55 * math.copysign(min(1, abs(math.cos(a)) * 1.25), math.cos(a)), 55 * math.copysign(min(1, abs(math.sin(a)) * 1.25), math.sin(a))) for a in np.linspace(0, TAU, 49)]
    for z in (1, 6, 11):
        m.tube([(x, y, z + 1.2 * math.sin(i * 1.57)) for i, (x, y) in enumerate(rim)], 2.6, "Rotan", 8)
    for x in (-42, 42):
        for y in (-50, 50):
            m.tube([(x, y, 8), (x * 0.35, y, 256)], 1.1, "Rafia", 6)
    for y in (-50, 50):
        m.box((-20, y - 2, 250), (20, y + 2, 258), "Kayu")
        for x in (-13, 13):
            m.lathe([(0, -2.4), (7, -2.4), (5.4, 0), (7, 2.4), (0, 2.4)], "Logam", 16, (x, y, 267), 1)
    m.hull((-55, -55, -5), (55, 55, 0))
    return m.build(0.3)


def lonceng_makan():
    """Lonceng kuningan Nenek. Titik nolnya di engselnya, jadi bisa berayun."""
    m = Model("SM_LoncengMakan")
    m.lathe([(0, 0), (6, -1), (9, -5), (11, -14), (14, -24), (20, -31), (21, -34), (18, -34), (12, -25), (0, -22)][::-1], "Logam", 28)
    m.tube([(0, 0, 0), (0, 0, 7)], 1.6, "Besi", 8)
    m.ball((0, 0, -35), (3.6, 3.6, 3.6), "Besi", 14, 9)
    m.tube([(0, 0, -22), (0, 0, -36)], 0.8, "Besi", 6)
    m.tube([(0, 0, -37), (1, 0, -52), (0, 0, -70)], 1.0, "Rafia", 6)
    m.ball((0, 0, -73), (3.4, 3.4, 4.2), "Kain_Merah", 12, 8)
    return m.build(0.2)


def siku_lonceng():
    m = Model("SM_SikuLonceng")
    m.box((-5, -3, -14), (5, 0, 16), "Kayu")
    m.beam((0, -2, 8), (0, 30, 8), 5, 5, "Kayu")
    m.beam((0, -2, -10), (0, 20, 6), 3, 3, "Kayu")
    return m.build(0.4)


def pintu_tangga():
    """Daun pintu loteng. Engselnya di titik nol, daunnya ke arah Y positif, mukanya ke X negatif."""
    m = Model("SM_PintuTangga")
    m.box((-4, 0, 1), (0, 96, 199), "Cat_Biru")
    for y0, y1, z0, z1 in ((10, 43, 16, 86), (53, 86, 16, 86), (10, 43, 100, 184), (53, 86, 100, 184)):
        m.box((-5.6, y0, z0), (-4, y1, z1), "Cat_Putih")
        m.box((-6.8, y0 + 6, z0 + 6), (-5.6, y1 - 6, z1 - 6), "Cat_Biru")
    m.ball((-9, 88, 96), (4, 4, 4), "Logam", 16, 10)
    m.tube([(-4, 88, 96), (-8, 88, 96)], 1.5, "Logam", 8)
    m.hull((-6, 0, 0), (0, 96, 200))
    return m.build(0.4)


def pintu_kucing():
    """Daun pintu kucing. Engselnya di atas, di titik nol; daunnya menjuntai ke bawah, mukanya ke Y positif."""
    m = Model("SM_PintuKucing")
    _, _, w, h = denah.TANGGA_KUCING
    m.box((-w + 2, -1.6, -h + 6), (w - 2, 1.6, -1), "Cat_Biru")
    m.tube([(-w + 1, 0, 0), (w - 1, 0, 0)], 1.7, "Logam", 10)
    # Cap kaki Oyen: satu bantalan besar, empat jari.
    m.ball((0, 1.8, -h * 0.60), (11, 1.5, 9), "Cat_Putih", 18, 8)
    for x, z in ((-15, -0.43), (-5.6, -0.30), (5.6, -0.30), (15, -0.43)):
        m.ball((x, 1.8, h * z), (4.6, 1.5, 5.8), "Cat_Putih", 14, 8)
    return m.build(0.4)


def biji_jagung():
    """Satu biji jagung dari halaman. Di dalam rumah, besarnya sebantal. Titik nolnya di tengah."""
    m = Model("SM_BijiJagung")
    m.lathe([(0, -29), (7, -28.4), (10.5, -25), (12, -19), (18, -8), (24, 5), (25.4, 14), (22.5, 22), (15, 27.2), (7, 28.6), (0, 27.4)], "Nyala_Kuning", 22)
    m.lathe([(0, -30.4), (6.4, -29.8), (9.8, -26.4), (11.2, -21), (12.6, -18.2), (11.8, -17.6)], "Cat_Putih", 18)
    return m.build(0)


def box_of(name):
    x0, x1, y0, y1, top = getattr(denah, name)
    return (x1 - x0) / 2, (y1 - y0) / 2, top


def slats(m, x, y, z0, z1, gap=2.0):
    """Peti kayu dari bilah: kerangka di sudut, bilah mendatar di keempat sisinya, dan isi gelap di dalam."""
    m.box((-x + 3, -y + 3, z0 + 1), (x - 3, y - 3, z1 - 2), "Kayu")
    rows = max(2, round((z1 - z0) / 15))
    tall = (z1 - z0) / rows
    for r in range(rows):
        a, b = z0 + r * tall + gap / 2, z0 + (r + 1) * tall - gap / 2
        for s in (-1, 1):
            m.tint = rng.random()
            m.box((-x, min(s * y, s * (y - 3)), a), (x, max(s * y, s * (y - 3)), b), "Kayu_Muda")
            m.tint = rng.random()
            m.box((min(s * x, s * (x - 3)), -y + 3, a), (max(s * x, s * (x - 3)), y - 3, b), "Kayu_Muda")
    m.tint = 0
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.tint = rng.random()
            m.box((min(sx * (x + 1.4), sx * (x - 8)), min(sy * (y + 1.8), sy * (y + 0.1)), z0), (max(sx * (x + 1.4), sx * (x - 8)), max(sy * (y + 1.8), sy * (y + 0.1)), z1), "Kayu_Muda", grain=2)
            # Kepala paku, dua di tiap bilah.
            for r in range(rows):
                for part in (0.28, 0.72):
                    m.ball((sx * (x - 3.2 + rng.uniform(-0.8, 0.8)), sy * (y + 1.9), z0 + (r + part) * tall), (0.9, 0.5, 0.9), "Besi", 7, 4)
    m.tint = 0


def peti_kayu():
    m = Model("SM_PetiKayu")
    x, y, top = box_of("BARANG_PETI")
    slats(m, x, y, 0, top - 3)
    planks(m, -x - 1, x + 1, -y - 1, y + 1, top - 3, top, "Kayu_Muda", 20)
    m.hull((-x, -y, 0), (x, y, top))
    return m.build(0.4)


def meja_kayu():
    m = Model("SM_MejaKayu")
    x, y, top = box_of("BARANG_MEJA")
    planks(m, -x, x, -y, y, top - 5, top, "Papan", 22)
    m.box((-x + 6, -y + 6, top - 16), (x - 6, y - 6, top - 5), "Kayu")
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.lathe([(5.4, 0), (4.2, 3), (4.0, 14), (5.6, 18), (4.2, 22), (4.8, 44), (6.2, 58), (6.2, top - 16)], "Kayu", 14, (sx * (x - 12), sy * (y - 12), 0))
    # Barang yang disimpan di kolongnya, jadi memang tidak ada celah untuk dilewati.
    moving_box(m, (-x + 20, -y + 22, 0), (x - 20, y - 22, 56), 0)
    m.hull((-x, -y, 0), (x, y, top))
    return m.build(0.4)


def alas_kasur():
    """Dipan Nenek: ranjang kayu berlaci dengan sandaran kepala di ujung X positif. Lebih lebar dari kasurnya, dan sisanya (Y positif) jadi pijakan."""
    m = Model("SM_AlasKasur")
    x, y, _ = box_of("BARANG_KASUR")
    far = y + denah.BARANG_BIBIR[3] - denah.BARANG_KASUR[3]
    high = denah.BARANG_BIBIR[4]
    for sx in (-1, 1):
        for yy in (-y + 5, far - 5):
            m.lathe([(5.0, 0), (5.6, 2), (3.6, 5), (4.8, 9), (4.8, 14)], "Kayu", 14, (sx * (x - 6), yy, 0))
    m.box((-x + 2, -y + 2, 11), (x - 2, far - 3, high - 4), "Kayu")
    # Dua laci besar menghadap jalan, dengan bingkai dan kenop.
    for s in (-1, 1):
        a, b = sorted((s * 3.0, s * (x - 6)))
        m.box((a, far - 4, 17), (b, far - 1.2, high - 9), "Bufet")
        m.box((a + 6, far - 1.6, 23), (b - 6, far - 0.2, high - 15), "Bufet_Pintu")
        for k in (0.27, 0.73):
            m.ball((a + (b - a) * k, far + 1.6, (high + 8) / 2), (2.5, 2.5, 2.5), "Logam", 14, 9)
    m.box((-x, far - 3, high - 9), (x, far, high - 3.4), "Kayu")
    m.box((-x, -y, high - 9), (-x + 3, far, high - 3.4), "Kayu")
    planks(m, -x, x, -y, far, high - 3.4, high, "Papan", 19)
    # Sandaran kepala: dua tiang bubut, papan bawah, jari-jari, dan mahkota melengkung.
    middle, half = (far - y) / 2, (far + y) / 2 - 5
    for s in (-1, 1):
        m.lathe([(4.4, 0), (4.4, high), (5.4, high + 3), (3.4, high + 8), (4.6, high + 30), (3.4, high + 58), (5.0, high + 63), (3.2, high + 67), (4.6, high + 73), (0.2, high + 79)], "Kayu", 16, (x + 4.6, middle + s * half, 0))
    m.box((x + 2.8, middle - half, 16), (x + 6.4, middle + half, high + 8), "Kayu")
    for k in range(7):
        m.lathe([(1.5, high + 8), (2.4, high + 22), (1.3, high + 26), (2.4, high + 30), (1.5, high + 52)], "Kayu", 10, (x + 4.6, middle + half * 0.84 * (k - 3) / 3, 0))
    arch = [(x + 4.6, middle + half * t, high + 55 + 13 * (1 - t * t)) for t in np.linspace(-1, 1, 21)]
    m.tube(arch, 3.0, "Kayu", 12)
    m.tube([(px, py, pz - 7) for px, py, pz in arch[1:-1]], 2.2, "Kayu", 10)
    m.hull((-x, -y, 0), (x, far, high))
    m.hull((x, -y, 0), (x + 9, far, high + 66))
    return m.build(0.4)


def kasur_pegas():
    """Kasur lurik berkancing dengan pinggir bulat dan lis merah. Titik nolnya di alasnya, supaya memipih ke bawah saat diinjak."""
    m = Model("SM_KasurPegas")
    x, y, top = box_of("BARANG_KASUR")
    tall = top - denah.BARANG_BIBIR[4]
    curve, corner = 9.0, 11.0
    tufts = [(-x + 2 * x * (i + 0.5) / 6, -y + 2 * y * (j + 0.5) / 3) for i in range(6) for j in range(3)]
    # Lurik memanjang: tiap baris titik tepat di batas warnanya, supaya garisnya lurus.
    rows, colors, at, turn = [-y], [], -y, 0
    stripes = ((4.4, "Kain_Putih"), (2.6, "Kain_Biru"), (1.6, "Kain_Putih"), (1.5, "Kain_Merah"), (1.6, "Kain_Putih"), (2.6, "Kain_Biru"))
    while at < y - 0.05:
        wide, cloth = stripes[turn % len(stripes)]
        end = min(y, at + wide)
        for k in range(max(1, round((end - at) / 1.7))):
            rows.append(at + (end - at) * (k + 1) / max(1, round((end - at) / 1.7)))
            colors.append(cloth)
        at, turn = end, turn + 1

    def reach(py):
        """Setengah panjang di baris ini: sudutnya membulat."""
        inside = max(0.0, abs(py) - (y - corner))
        return x - corner + math.sqrt(max(0.0, corner ** 2 - inside ** 2))

    def height(px, py):
        edge = min(y - abs(py), reach(py) - abs(px))
        # Di sudut, jarak ke tepi dihitung ke lengkungnya.
        cx, cy = abs(px) - (x - corner), abs(py) - (y - corner)
        if cx > 0 and cy > 0:
            edge = corner - math.hypot(cx, cy)
        k = min(1.0, max(0.0, edge) / curve)
        dip = sum(5.2 * math.exp(-((px - bx) ** 2 + (py - by) ** 2) / 34) + 1.1 * math.exp(-((px - bx) ** 2 + (py - by) ** 2) / 220) for bx, by in tufts)
        return tall - curve + curve * math.sqrt(max(0.0, 1 - (1 - k) ** 2)) - dip * min(1.0, k * 1.2)

    steps = [math.copysign(1 - (1 - abs(t)) ** 1.35, t) for t in np.linspace(-1, 1, 63)]
    grid = [[(reach(py) * t, py, height(reach(py) * t, py)) for t in steps] for py in rows]
    part = m.begin(kind="sheet", size=0)
    for i in range(len(rows) - 1):
        for j in range(len(steps) - 1):
            m.poly([grid[i][j], grid[i + 1][j], grid[i + 1][j + 1], grid[i][j + 1]], colors[i], part)
    # Sisi tegaknya sedikit menggembung, dijahit di antara dua lis.
    ring = []
    for cx, cy, start in ((x - corner, y - corner, 0), (-x + corner, y - corner, 90), (-x + corner, -y + corner, 180), (x - corner, -y + corner, 270)):
        for a in np.linspace(start, start + 90, 8):
            ring.append((cx, cy, math.cos(math.radians(a)), math.sin(math.radians(a))))
    ring.append(ring[0])
    low, up = 4.0, tall - curve
    wall = [[(cx + dx * (corner + 1.7 * math.sin(math.pi * k)), cy + dy * (corner + 1.7 * math.sin(math.pi * k)), low + (up - low) * k) for cx, cy, dx, dy in ring] for k in np.linspace(0, 1, 7)]
    part = m.begin(kind="sheet", size=0)
    for i in range(6):
        for j in range(len(ring) - 1):
            m.poly([wall[i][j], wall[i + 1][j], wall[i + 1][j + 1], wall[i][j + 1]], "Kain_Putih", part)
    for z in (low, up):
        m.tube([(cx + dx * (corner + 0.4), cy + dy * (corner + 0.4), z) for cx, cy, dx, dy in ring], 1.5, "Kain_Merah", 8)
    m.box((-x + corner * 0.5, -y + corner * 0.5, 0), (x - corner * 0.5, y - corner * 0.5, low + 0.5), "Kain_Putih")
    for bx, by in tufts:
        m.ball((bx, by, height(bx, by) + 0.7), (2.3, 2.3, 1.1), "Kain_Merah", 12, 6)
    # Gagang kain untuk mengangkatnya, dua di tiap sisi panjang.
    for s in (-1, 1):
        for bx in (-x * 0.45, x * 0.45):
            m.tube([(bx - 9, s * (y + 0.8), up - 7), (bx - 5, s * (y + 4.2), up - 8.5), (bx + 5, s * (y + 4.2), up - 8.5), (bx + 9, s * (y + 0.8), up - 7)], 1.3, "Kain_Biru", 8)
    m.hull((-x, -y, 0), (x, y, tall))
    return m.build(0)


def lemari_baju():
    """Lemari dua pintu Nenek, atasnya datar."""
    m = Model("SM_LemariBaju")
    x, y, top = box_of("BARANG_LEMARI")
    m.box((-x + 3, -y + 3, 8), (x - 3, y - 3, top - 12), "Kayu")
    m.box((-x, -y, 0), (x, y, 10), "Kayu")
    m.box((-x, -y, top - 14), (x, y, top - 3), "Kayu")
    planks(m, -x - 1, x + 1, -y - 1, y + 1, top - 3, top, "Papan", 24)
    # Pintunya menghadap jalan (Y positif), punggungnya papan polos.
    for s in (-1, 1):
        a, b = sorted((s * 1.0, s * (x - 5)))
        m.box((a, y - 4, 13), (b, y - 1, top - 17), "Bufet")
        m.box((a + 5, y - 1, 20), (b - 5, y + 0.4, 86), "Bufet_Pintu")
        m.box((a + 5, y - 1, 94), (b - 5, y + 0.4, top - 24), "Bufet_Pintu")
        m.ball((s * 5, y + 2, 98), (2.4, 2.4, 2.4), "Logam", 12, 8)
        for z in np.linspace(24, top - 24, 6):
            m.box((s * (x - 3) - 0.4, -y + 8, z - 12), (s * (x - 3) + 0.4, y - 8, z + 12), "Papan")
    planks(m, -x + 4, x - 4, -y + 1, -y + 3, 12, top - 16, "Kayu_Muda", 20)
    # Tali rafia dan kertas ucapan pembeli: sudah siap diangkut.
    for z in (64, 158):
        m.tube([(sx * (x + 0.8), sy * (y + 1.6), z) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1))], 1.3, "Rafia", 6)
    m.hull((-x, -y, 0), (x, y, top))
    return m.build(0.4)


def papan_setrika():
    """Papan setrika tanpa kaki, tergeletak dari meja ke laci. Titik nolnya di tengah permukaan atas."""
    m = Model("SM_PapanSetrika")
    _, _, _, long, wide = denah.PAPAN_SETRIKA
    outline = [(-long, -wide), (long * 0.62, -wide), (long * 0.86, -wide * 0.8), (long, -wide * 0.36), (long, wide * 0.36), (long * 0.86, wide * 0.8), (long * 0.62, wide), (-long, wide)]
    m.prism(outline, 2, -8, -3, "Kayu")
    m.prism([(px * 1.004, py * 1.02) for px, py in outline], 2, -3.6, 0, "Kain_Biru")
    for i in range(9):
        a = -long + 14 + i * 26
        w = wide * (0.94 if a < long * 0.6 else 0.6)
        m.box((a - 2, -w, 0), (a + 2, w, 0.25), "Kain_Putih")
    # Kakinya terlipat di bawah.
    for y in (-14, 14):
        m.tube([(-86, y, -10), (70, y, -10)], 1.8, "Besi", 8)
    m.hull((-long, -wide, -8), (long, wide, 0))
    return m.build(0.3)


def lemari_laci():
    """Lemari laci pendek, tiga tingkat. Satu lacinya agak terbuka."""
    m = Model("SM_LemariLaci")
    x, y, top = box_of("BARANG_LACI")
    m.box((-x + 3, -y + 3, 6), (x - 3, y - 6, top - 5), "Kayu")
    m.box((-x, -y, 0), (x, y - 4, 7), "Kayu")
    planks(m, -x, x, -y, y, top - 5, top, "Papan", 27)
    tall = (top - 14) / 3
    for r in range(3):
        z0, out = 8 + r * tall, 5 if r == 1 else 0
        for s in (-1, 1):
            a, b = sorted((s * 1.5, s * (x - 5)))
            pull = out if s > 0 else 0
            m.box((a, y - 8, z0 + 1), (b, y - 3 + pull, z0 + tall - 1.5), "Bufet_Pintu")
            m.ball(((a + b) / 2, y - 1 + pull, z0 + tall / 2), (2.6, 2.6, 2.6), "Logam", 12, 8)
    m.hull((-x, -y, 0), (x, y, top))
    return m.build(0.4)


def jagung_tumpah():
    m = Model("SM_JagungTumpah")
    for i in range(190):
        r, a = 60 * math.sqrt(rng.random()), rng.uniform(0, TAU)
        m.tint = rng.random()
        m.blob((r * math.cos(a) * 1.25, r * math.sin(a), 0.9 + 3.6 * max(0, 1 - r / 26) * rng.random()), (2.3, 1.7, 1.4), "Nyala_Kuning", 2.2, 6, 4)
    m.tint = 0
    return m.build(0)


MADE = (ruang_tangga, isi_tangga, kulit_tangga, lampu_roda, keranjang_katrol, lonceng_makan, siku_lonceng, pintu_tangga, peti_kayu, meja_kayu, lemari_laci, alas_kasur, kasur_pegas, lemari_baju,
        papan_setrika, pintu_kucing, biji_jagung, jagung_tumpah)
ROOM = ("SM_RuangTangga", "SM_IsiTangga", "SM_Kulit_Tangga")
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    x = 0
    for f in MADE:
        if which != "semua" and f.__name__ not in which.split(","):
            continue
        obj = f()
        if obj.name in ROOM:
            obj.hide_render = which == "semua" or obj.name == "SM_Kulit_Tangga"
            continue
        if obj.name == "SM_LampuRoda" and which == "semua":
            obj.hide_render = True
            continue
        wide = max(obj.dimensions.x, 0.3)
        off = (min(c[0] for c in obj.bound_box) + max(c[0] for c in obj.bound_box)) / 2
        obj.location = (x + wide / 2 - off, 0, -min(c[2] for c in obj.bound_box))
        x += wide + 0.25
    shot = os.path.join(bentuk.OUT, "pratinjau_tangga.png")
    if x:
        bentuk.preview(shot, [], (x * 50, x * 62, x * 22), (x * 50, 0, 90), 40, (2600, 800))
    else:
        bentuk.preview(shot, ["SM_Kulit_Tangga"], (0, 372, 560), (0, -380, 540), 17, (1500, 1300))
    print("SELESAI")
