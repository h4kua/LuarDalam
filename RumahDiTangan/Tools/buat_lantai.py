"""Lantai atas yang lapuk: papan lantai yang ambrol, balok jalurnya, dinding rangka, kasau yang bocor, dan perabot beroda.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_lantai.py -- semua
Memakai cm rumah, titik nolnya tengah lantai seperti ruang tamu. Ukurannya disamakan dengan RdtLantaiRules.h.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model

rng = np.random.default_rng(311)
TAU = 2 * math.pi
LX, LY = 600.0, 250.0
# Sisi depannya terbuka seperti rumah boneka. Dinding samping, langit-langit, dan lantai bawahnya diteruskan sejauh kameranya mundur.
DEPAN = 640.0
TENGAH, TINGGI = (166.0, 0.0, -166.0), (0.0, 45.0, 90.0)
UTUH = ((0, -600, -330), (0, 250, 600), (1, 430, 600), (1, -180, -20), (1, -600, -510), (2, -600, -480), (2, 430, 600))
JALUR = ((0, -600, 600), (1, -600, 600), (2, -365, 280))
BALOK = (-70.0, 120.0)


def papan(m, lorong, x0, x1):
    """Papan melintang di atas balok. Di bibir lubangnya patah tidak rata."""
    y, z = TENGAH[lorong], TINGGI[lorong]
    x = x0
    while x < x1 - 1:
        w = min(rng.uniform(13, 17), x1 - x)
        near = min(x - x0 if x0 > -599 else 99, x1 - x - w if x1 < 599 else 99)
        m.tint = rng.random()
        a, b = y - 83, y + 83
        dip = rng.uniform(-0.9, 0.0)
        if near < 12:
            # Papan paling tepi: ujungnya patah, sisanya menggantung.
            n = 7
            edge = [x + w * 0.5 + rng.uniform(-6, 6) for _ in range(n + 1)] if x0 > -599 and x - x0 < 12 else None
            far = [x + w * 0.5 + rng.uniform(-6, 6) for _ in range(n + 1)] if edge is None else None
            pts = [(a + (b - a) * k / n, edge[k] if edge else x + 0.5) for k in range(n + 1)] + [(a + (b - a) * k / n, x + w - 0.7 if edge else far[k]) for k in range(n, -1, -1)]
            m.prism(pts_yx(pts), 2, z - 5.5 + dip, z + dip, "Papan")
        else:
            m.box((x, a, z - 5.5 + dip), (x + w - 0.8, b, z + dip), "Papan")
            for s in (-40, 40):
                m.ball((x + w / 2, y + s, z + dip), (0.9, 0.9, 0.35), "Besi", 7, 4)
        x += w
    m.tint = 0


def pts_yx(pts):
    """prism pada sumbu Z memakai (x, y)."""
    return [(x, y) for y, x in pts]


def lantai():
    m = Model("SM_LantaiAtas")
    for lorong, x0, x1 in UTUH:
        papan(m, lorong, x0, x1)
    # Balok jalurnya: dua di tiap lorong, sisi atasnya licin bekas digeseri.
    for lorong, x0, x1 in JALUR:
        y, z = TENGAH[lorong], TINGGI[lorong]
        for s in (-40, 40):
            cuts = [x0, *sorted(rng.uniform(x0 + 150, x1 - 150, 2)), x1]
            for p, q in zip(cuts, cuts[1:]):
                m.tint = rng.random()
                m.box((p, y + s - 6, z - 22), (q - 0.6, y + s + 6, z - 5.6), "Kayu")
        m.tint = 0.5
    # Rel tipis di atas balok, tempat roda dan peluncurnya bertumpu. Rata dengan papan lantainya.
    for lorong, x0, x1 in ((0, -352, 272), (1, -40, 452), (1, -512, -178), (2, -365, 280)):
        for s in (-40, 40):
            m.tint = rng.random()
            m.box((x0, TENGAH[lorong] + s - 4.5, TINGGI[lorong] - 5.6), (x1, TENGAH[lorong] + s + 4.5, TINGGI[lorong] - 0.4), "Kayu_Muda")
    # Ujung balok lorong terakhir yang patah.
    for x, way in ((-365, 1), (280, -1)):
        for s in (-40, 40):
            for k in range(6):
                m.tint = rng.random()
                y = TENGAH[2] + s + rng.uniform(-5, 5)
                m.beam((x + way * 4, y, 76 + rng.uniform(-6, 6)), (x - way * rng.uniform(6, 26), y + rng.uniform(-2, 2), 74 + rng.uniform(-9, 9)), 2.6, 2.6, "Kayu_Muda")
    # Balok induk melintang di bawahnya.
    for x in (-600, -345, 262, 594):
        m.tint = rng.random()
        m.box((x, -LY, -40), (x + 12, LY, -22), "Kayu")
    for lorong in (1, 2):
        for x in (-560, -345, 262, 560):
            for s in (-60, 60):
                m.tint = rng.random()
                m.box((x + 1, TENGAH[lorong] + s - 5, -22), (x + 11, TENGAH[lorong] + s + 5, TINGGI[lorong] - 22), "Kayu")
    # Ganjal di ujung jalur: baji kayu yang dipaku.
    for lorong, x, way in ((0, -353, 1), (0, 273, -1), (1, -43, 1), (1, 453, -1), (1, -513, 1), (1, -177, -1), (2, -366, 1), (2, 281, -1)):
        for s in (-40, 40):
            m.tint = rng.random()
            m.prism([(TINGGI[lorong] - 5, x), (TINGGI[lorong] - 5, x + way * 15), (TINGGI[lorong] + 7, x + way * 2), (TINGGI[lorong] + 7, x)][::1], 1, TENGAH[lorong] + s - 5, TENGAH[lorong] + s + 5, "Kayu")
    # Dinding rangka: tiang dan dua palang, kulitnya sudah lama dicopot.
    for y, x0, x1, z0 in ((83, -600, 450, 0), (-83, -510, 600, 45)):
        for x in np.arange(x0 + 4, x1 - 3, 149):
            m.tint = rng.random()
            m.box((x - 4, y - 3.4, z0 - 22), (x + 4, y + 3.4, 318 - 0.2 * abs(y)), "Kayu_Muda")
        m.tint = rng.random()
        m.box((x0, y - 2.6, z0 + 20), (x1, y + 2.6, z0 + 28), "Kayu_Muda")
        m.tint = rng.random()
        m.box((x0, y - 2.6, 236), (x1, y + 2.6, 244), "Kayu_Muda")
    # Balok atap yang ambruk melintang di lorong terakhir.
    for x in BALOK:
        m.tint = rng.random()
        m.box((x - 7, -250, 140), (x + 7, -74, 168), "Kayu")
        # Ujungnya tersangkut di tiang rangka, ujung satunya masih menempel di dinding.
        m.tint = rng.random()
        m.box((x + 7.4, -87, 24), (x + 14, -79, 300), "Kayu_Muda")
        m.box((x - 11, -250, 112), (x + 11, -240, 140), "Kayu")
        for s in (-1, 1):
            m.box((x + s * 7.6 - 0.8, -190, 143), (x + s * 7.6 + 0.8, -178, 165), "Besi")
        for k in range(5):
            m.tint = rng.random()
            m.beam((x + rng.uniform(-5, 5), -74, 156 + rng.uniform(-14, 14)), (x + rng.uniform(-7, 7), -74 + rng.uniform(6, 15), 155 + rng.uniform(-16, 16)), 3, 3, "Kayu_Muda")
    # Kain dan tali jemuran di dekat dinding belakang supaya terasa pernah dipakai.
    m.tint = 0
    m.tube([(-560 + 40 * k, -240, 268 - 22 * math.sin(math.pi * k / 14)) for k in range(15)], 0.9, "Rotan", 7)
    for i, (x, w, mat) in enumerate(((-470, 52, "Kain_Merah"), (-330, 66, "Kain_Biru"), (-205, 44, "Kain_Emas"))):
        top = 262 - 22 * math.sin(math.pi * (x + 560) / 560)
        rows = [[(x + w * (c / 10 - 0.5), -239 + 2.6 * math.sin(c * 1.5 + i) * (r / 8), top - r * 8.5 - 1.5 * math.sin(c * 0.9)) for c in range(11)] for r in range(9)]
        m.sheet(rows, mat)
    m.build(0.5)


def kulit():
    """Dinding, kasau, genteng yang bolong, dan ruang makan di bawah lubangnya."""
    m = Model("SM_KulitLantaiAtas")
    # Dinding belakang dari papan, dengan dua jendela kecil.
    lubang = ((-395, -300), (250, 345))
    x = -LX
    while x < LX - 1:
        w = min(24, LX - x)
        m.tint = rng.random()
        hole = any(x + w > a and x < b for a, b in lubang)
        for z0, z1 in ((-330, 178), (262, 330)) if hole else ((-330, 330),):
            m.box((x, -LY - 8, z0), (x + w - 0.6, -LY, z1), "Cat_Hijau" if z1 > 0 and z0 > 0 else "Kayu_Muda")
        x += w
    m.tint = 0
    for a, b in lubang:
        c = (a + b) / 2
        for s in (-1, 1):
            m.box((c + s * 48 - 4, -LY - 4, 172), (c + s * 48 + 4, -LY + 4, 268), "Kayu")
        for z in (172, 262):
            m.box((a - 4, -LY - 4, z - 4), (b + 4, -LY + 5, z + 4), "Kayu")
        m.box((c - 2, -LY - 5, 176), (c + 2, -LY - 1, 262), "Kayu")
        m.box((a - 2, -LY - 7, 174), (b + 2, -LY - 4, 264), "Kayu_Muda")
    for way in (-1, 1):
        y = -LY
        while y < DEPAN - 1:
            w = min(25, DEPAN - y)
            m.tint = rng.random()
            m.box((way * LX, y, -330), (way * (LX + 8), y + w - 0.6, 330), "Cat_Hijau")
            y += w
    m.tint = 0
    # Kasau miring dan reng, dengan genteng dilihat dari bawah. Tiga tempat bolong.
    bolong = ((-60, -150, 44), (-350, 8, 30), (210, 170, 38))
    for x in np.arange(-LX + 20, LX, 116):
        m.tint = rng.random()
        for s in (-1, 1):
            m.beam((x, 0, 398), (x, DEPAN, 398) if s > 0 else (x, -268, 300), 9, 13, "Kayu")
    m.box((-LX, -8, 390), (LX, 8, 410), "Kayu")
    for s in (-1, 1):
        for k in range(12 if s < 0 else 29):
            y = s * (12 + k * 22)
            z = 404 - (98 / 268 * abs(y) if s < 0 else 0)
            for i in range(30):
                x = -LX + 20 + i * 40.5
                if any((x - a) ** 2 + (y - b) ** 2 < r * r for a, b, r in bolong):
                    continue
                m.tint = rng.random()
                m.box((x - 19.6, y - 12.5, z + 7), (x + 19.6, y + 12.5, z + 10), "Genteng", turn=(0, 20.1 if s < 0 else 0))
    # Tutup lantai tempat Kirana muncul, dengan ujung tangga talinya.
    m.tint = 0.3
    m.box((-560, 210, 0.2), (-480, 244, 3.4), "Bufet_Pintu")
    m.ball((-520, 214, 4), (2.6, 2.6, 2.6), "Logam", 14, 9)
    # Kusen pintu ruang tangga di ujung lorong terakhir. Daunnya SM_PintuTangga, dan isinya digambar RdtCelah.cpp.
    for a in (486, 590):
        m.box((a, -LY - 2, 90), (a + 8, -LY + 6, 298), "Kayu")
    m.box((486, -LY - 2, 290), (598, -LY + 6, 298), "Kayu")
    # Ruang makan di bawah: lantai, meja, dan karpet, jauh di bawah kaki.
    y = -LY
    while y < DEPAN - 1:
        m.tint = rng.random()
        m.box((-LX, y, -336), (LX, y + 19.4, -330), "Papan")
        y += 20
    m.tint = 0.4
    m.lathe([(0, -329.6), (120, -329.6), (121, -328.6), (0, -328.4)], "Karpet", 40, center=(-40, 60, 0))
    m.lathe([(0, -262), (72, -262), (74, -259), (72, -256), (0, -256)], "Kayu", 40, center=(-40, 60, 0))
    m.lathe([(20, -329), (9, -318), (7, -290), (10, -262)], "Kayu", 20, center=(-40, 60, 0))
    m.lathe([(0, -256), (13, -256), (21, -249), (20, -248), (12, -254), (0, -254)], "Keramik", 28, center=(-52, 48, 0))
    m.build(0.4)


def roda(m, x, y, r, w=5.0):
    m.lathe([(0, -w / 2), (r - 2, -w / 2), (r, -w / 2 + 1.2), (r, w / 2 - 1.2), (r - 2, w / 2), (0, w / 2)], "Kayu", 30, center=(x, y, r), axis=1)
    m.lathe([(0, -w / 2 - 1.2), (3.0, -w / 2 - 1.2), (3.0, w / 2 + 1.2), (0, w / 2 + 1.2)], "Besi", 16, center=(x, y, r), axis=1)


def peti_roda():
    """Peti mainan beroda. Tingginya 42, tutupnya rata."""
    m = Model("SM_PetiRoda")
    for z in (11, 21, 31):
        for s in (-1, 1):
            m.tint = rng.random()
            m.box((-73, s * 55 - 1.6, z), (73, s * 55 + 1.6, z + 9.4), "Cat_Biru")
            m.box((s * 72 - 1.6, -53, z), (s * 72 + 1.6, 53, z + 9.4), "Cat_Biru")
    m.tint = 0
    for a in (-1, 1):
        for b in (-1, 1):
            m.box((a * 72 - 3.4, b * 55 - 3.4, 10), (a * 72 + 3.4, b * 55 + 3.4, 40), "Besi")
            roda(m, a * 52, b * 40, 9.5)
    m.box((-71, -53, 9), (71, 53, 11.5), "Papan")
    for k in range(6):
        m.tint = rng.random()
        m.box((-75 + 25 * k + 0.4, -58, 39), (-75 + 25 * (k + 1) - 0.4, 58, 42), "Kayu_Muda")
    m.tint = 0
    for s in (-1, 1):
        m.tube([(s * 75, -13, 27), (s * 80, -11, 24), (s * 80, 11, 24), (s * 75, 13, 27)], 1.6, "Rotan", 9)
    m.build(0.8)


def peti_berat():
    """Peti seserahan Nenek dari kayu jati, tanpa roda. Tingginya 45."""
    m = Model("SM_PetiBerat")
    m.box((-81, -54, 6), (81, 54, 36), "Bufet")
    m.box((-85, -58, 0), (85, 58, 7), "Kayu")
    m.box((-85, -58, 36), (85, 58, 45), "Bufet")
    for s in (-1, 1):
        for x in (-54, 0, 54):
            m.box((x - 22, s * 54 - 1.4, 11), (x + 22, s * 54 + 1.4, 32), "Bufet_Pintu")
            m.ball((x, s * 56, 21.5), (4.4, 1.6, 4.4), "Logam", 18, 10)
        for x in (-78, 78):
            m.box((x - 4, s * 58 - 0.9, 0), (x + 4, s * 58 + 0.9, 45.6), "Logam")
        m.tube([(s * 82, -14, 27), (s * 89, -11, 20), (s * 89, 11, 20), (s * 82, 14, 27)], 2.1, "Besi", 11)
    for x in (-78, 78):
        m.box((x - 4, -58, 44.6), (x + 4, 58, 45.6), "Logam")
    m.build(1.2)


def gerobak():
    """Gerobak kayu mainan Damar waktu kecil. Tingginya 28."""
    m = Model("SM_GerobakKayu")
    for a in (-1, 1):
        for b in (-1, 1):
            roda(m, a * 30, b * 32, 8.5, 4)
        m.tube([(a * 30, -34, 8.5), (a * 30, 34, 8.5)], 1.8, "Besi", 10)
    m.box((-43, -28, 13), (43, 28, 18), "Kayu")
    for k in range(6):
        m.tint = rng.random()
        m.box((-45, -42 + 14 * k + 0.3, 24), (45, -42 + 14 * (k + 1) - 0.3, 28), "Kain_Merah" if k % 5 == 0 else "Kayu_Muda")
    m.tint = 0
    for x in (-34, 34):
        m.box((x - 4, -38, 18), (x + 4, 38, 24), "Kayu")
    m.tube([(45, 0, 20), (56, 2, 16), (66, 7, 11), (73, 15, 9)], 1.1, "Rotan", 8)
    m.build(0.8)


def kasur():
    """Ranjang lipat beroda dengan kasur pegas. Tingginya 36."""
    m = Model("SM_KasurRoda")
    for a in (-1, 1):
        for b in (-1, 1):
            roda(m, a * 70, b * 46, 6.0, 3.4)
            m.tube([(a * 70, b * 46, 6), (a * 76, b * 52, 15)], 1.8, "Besi", 11)
    ring = [(-86, -57), (86, -57), (86, 57), (-86, 57), (-86, -57)]
    for z in (15,):
        for p, q in zip(ring, ring[1:]):
            m.tube([(*p, z), (*q, z)], 2.3, "Besi", 12)
    for k in range(9):
        x = -72 + 18 * k
        pts = [(x + 4.2 * math.cos(t), -20 + 40 * (k % 2) + 4.2 * math.sin(t), 13 + 1.1 * t / TAU * 3) for t in np.linspace(0, 3 * TAU, 40)]
        m.tube(pts, 0.6, "Besi", 6)
    m.blob((0, 0, 26), (90, 60, 10), "Kain_Putih", 6.0, 44, 12, 0.015)
    # Garis kasur kapuk, dan jahitan kancingnya.
    for k in range(9):
        x = -80 + 20 * k
        m.tube([(x, -59, 27 + 1.5), (x, -52, 34.6), (x, 0, 36.2), (x, 52, 34.6), (x, 59, 28.5)], 1.0, "Kain_Biru", 8)
    for x in (-50, 0, 50):
        for y in (-28, 28):
            m.ball((x, y, 36), (2.6, 2.6, 1.0), "Kain_Merah", 14, 8)
    m.blob((-66, 0, 38), (15, 34, 5.5), "Kain_Emas", 3.2, 26, 10, 0.04)
    m.build(0)


def lampu():
    """Lampu badai Nenek. Titik nolnya kait di atasnya."""
    m = Model("SM_LampuBadai")
    m.tube([(0, 0, 0), (0, 0, -16)], 0.8, "Besi", 8)
    m.tube([(14 * math.sin(t), 0, -30 + 14 * math.cos(t)) for t in np.linspace(-1.9, 1.9, 19)], 0.9, "Besi", 8)
    m.lathe([(0, -30), (5, -31), (12, -37), (13, -39), (7, -40), (7, -42)], "Besi", 28)
    m.lathe([(7, -42), (11, -50), (11.5, -58), (8, -68)], "Kaca", 28)
    m.lathe([(0, -47), (2.2, -53), (3.2, -58), (1.6, -64), (0, -66)], "Nyala_Kuning", 16)
    m.lathe([(8, -68), (9, -69), (9, -72), (14, -74), (15, -82), (13, -84), (0, -84)], "Kain_Merah", 28)
    for s in (-1, 1):
        m.tube([(s * 12.6, 0, -38), (s * 15.5, 0, -46), (s * 15.5, 0, -66), (s * 13.6, 0, -76)], 1.1, "Besi", 8)
    m.build(0)


MADE = {"lantai": lantai, "kulit": kulit, "peti_roda": peti_roda, "peti_berat": peti_berat, "gerobak": gerobak, "kasur": kasur, "lampu": lampu}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            make()
    print("SELESAI")
