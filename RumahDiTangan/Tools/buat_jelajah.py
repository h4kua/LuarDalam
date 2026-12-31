"""Membuat benda jelajah: isi kebun samping untuk Damar, dan loteng untuk Kirana.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_jelajah.py -- kebun|loteng
Loteng lebih besar daripada rumahnya sendiri: 20 x 11 meter. Ukurannya disamakan dengan RdtExplore.cpp.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model
from buat_halaman import flower_head
from buat_isi import cell, mug
from buat_model import blossom, leaf, leaf_cluster, moving_box

rng = np.random.default_rng(77)
TAU = 2 * math.pi
circle = lambda n, a0=0.0, a1=TAU: np.linspace(a0, a1, n)


# ---- halaman dan kebun ----

def rangka_ayun():
    m = Model("SM_RangkaAyun")
    for s in (-1, 1):
        for d in (-1, 1):
            m.tube([(s * 128, d * 82, -12), (s * 118, d * 40, 118), (s * 110, d * 4, 240)], [7.5, 6.8, 6.0], "Kulit_Kayu", 14)
        m.tube([(s * 121, -52, 88), (s * 121, 52, 88)], 4.2, "Kulit_Kayu", 10)
        m.tube([(s * 110 + 7 * math.cos(a), 7 * math.sin(a), 236 + a * 0.6) for a in np.linspace(0, TAU * 3, 40)], 1.3, "Rotan", 7)
        m.hull((s * 118 - 12, -84, 0), (s * 118 + 12, 84, 240))
    m.tube([(-142, 0, 242), (0, 0, 245), (142, 0, 242)], 6.8, "Kulit_Kayu", 14)
    for i in range(44):
        x = rng.uniform(-135, -40)
        leaf_cluster(m, (x, rng.uniform(-6, 6), 247 + rng.uniform(-3, 6)), rng.uniform(9, 15), 4)
        if i % 5 == 0:
            flower_head(m, np.array((x, rng.uniform(-9, 9), 256.0)), (rng.normal(0, 0.4), rng.normal(0, 0.4), 1), rng.uniform(4, 6), "Bunga_Merah", 7)
    return m.build(0)


def ayunan():
    """Ayunan papan lebar. Rumah duduk di atasnya memanjang searah ayunan, dan Damar mendorong dari sisi X-."""
    m = Model("SM_Ayunan")
    for s in (-1, 1):
        m.tube([(s * 40, 0, 4), (s * 40, 0, -50), (s * 40, 0, -108)], 1.5, "Rotan", 9)
        m.tube([(s * 40 + 2.6 * math.cos(a), 2.6 * math.sin(a), 2 - a * 0.7) for a in np.linspace(0, TAU * 2, 26)], 1.1, "Rotan", 7)
        m.ball((s * 40, 0, -109), (3.0, 3.0, 3.4), "Rotan", 14, 9)
        for d in (-1, 1):
            # Talinya bercabang ke empat sudut papan, supaya rumahnya tidak terjungkal.
            m.tube([(s * 40, 0, -108), (s * 40, d * 22, -181)], 1.4, "Rotan", 9)
            m.ball((s * 40, d * 22, -187.5), (3.0, 3.0, 3.2), "Rotan", 14, 9)
    for i in range(4):
        m.tint = rng.random()
        m.box((-46, -30 + i * 15.2, -185), (46, -15.6 + i * 15.2, -181), "Kayu_Muda")
    m.tint = 0
    for s in (-1, 1):
        # Dua palang rendah: kaki rumahnya tidak bergeser.
        m.box((s * 18 - 1.6, -29, -181), (s * 18 + 1.6, 29, -177.6), "Cat_Merah")
        m.box((s * 34 - 2.4, -30, -188), (s * 34 + 2.4, 30, -185), "Kayu")
    return m.build(0.5)


def sumur():
    m = Model("SM_Sumur")
    m.lathe([(58, 6), (58, 74), (62, 78), (74, 78), (78, 74), (78, 66), (73, 64), (73, -6)][::-1], "Batu", 40)
    for row in range(5):
        for i in range(17):
            a = TAU * (i + 0.5 * (row % 2)) / 17
            m.tint = rng.random()
            m.blob((74 * math.cos(a), 74 * math.sin(a), 6 + row * 13), (13 * abs(math.sin(a)) + 5, 13 * abs(math.cos(a)) + 5, 6.2), "Batu", 2.8, 12, 7, 0.16)
    m.tint = 0
    m.lathe([(58, 14), (0, 14.2)][::1], "Kaca", 32)
    for s in (-1, 1):
        m.box((s * 84 - 5, -5.5, -8), (s * 84 + 5, 5.5, 186), "Kayu")
        m.beam((s * 84, 0, 140), (s * 84, 42, 184), 6, 6, "Kayu", (1, 0, 0))
        m.beam((s * 84, 0, 140), (s * 84, -42, 184), 6, 6, "Kayu", (1, 0, 0))
    # Penggulungnya setinggi dada Damar, supaya engkolnya tidak berputar di depan mukanya.
    m.tube([(-96, 0, 128), (96, 0, 128)], 5, "Kayu_Muda", 14)
    m.tube([(6 + (i % 9) * 3.1 - 12, 6.6 * math.cos(i * 0.8), 128 + 6.6 * math.sin(i * 0.8)) for i in range(60)], 1.2, "Rotan", 6)
    # Atap sirap dua sisi.
    for s in (-1, 1):
        down = np.array((0, s * 62, -46)) / math.hypot(62, 46)
        for row in range(5):
            for i in range(13):
                m.tint = rng.random()
                c = np.array((-108 + 18 * i + 9 * (row % 2) - 4 + rng.normal(0, 0.6), 0, 236.0)) + down * (8 + row * 15.5) + (0, s * 1.5, 2.6)
                m.box(tuple(c - (8.4, 10.5, 1.2)), tuple(c + (8.4, 10.5, 1.2)), "Genteng", turn=(0, -s * (36.6 + rng.normal(0, 1.4)) + s * 5), pivot=tuple(c))
        m.tint = 0
        m.beam((s * 84, -58, 190), (s * 84, 0, 234), 7, 6, "Kayu", (1, 0, 0))
        m.beam((s * 84, 58, 190), (s * 84, 0, 234), 7, 6, "Kayu", (1, 0, 0))
    m.tube([(-116, 0, 238), (116, 0, 238)], 5, "Kayu", 12)
    for i in range(26):
        a = rng.uniform(0, TAU)
        leaf_cluster(m, (82 * math.cos(a), 82 * math.sin(a), rng.uniform(0, 34)), rng.uniform(9, 16), 5)
    # Bangku tempat menaruh rumah, dan talang bambu dari bibir sumur ke atas cerobongnya. Letaknya sama dengan ARdtGarden::GetSeat.
    for i in range(3):
        m.tint = rng.random()
        m.box((80, 57 + i * 12.2, 42.4), (156, 68.6 + i * 12.2, 46), "Kayu_Muda")
    m.tint = 0
    for x in (87, 149):
        for y in (61, 89):
            m.box((x - 3, y - 3, -8), (x + 3, y + 3, 42.4), "Kayu")
        m.box((x - 2, 61, 14), (x + 2, 89, 19), "Kayu")
    a, b = np.array((16.0, 22.0, 90.0)), np.array((137.0, 72.0, 84.0))
    along = (b - a) / np.linalg.norm(b - a)
    side = np.cross((0, 0, 1), along)
    side /= np.linalg.norm(side)
    up = np.cross(along, side)
    for r, flip in ((5.6, 1), (4.7, -1)):
        rows = [[tuple(a + (b - a) * t + side * r * math.cos(k) + up * r * math.sin(k)) for k in circle(13, math.pi, TAU)[::flip]] for t in (0, 0.25, 0.5, 0.75, 1)]
        m.sheet(rows, "Meteran" if flip > 0 else "Kayu_Muda")
    for t in (0.02, 0.36, 0.7, 0.98):
        c = a + (b - a) * t
        m.tube([tuple(c + side * 5.6 * math.cos(k) + up * 5.6 * math.sin(k)) for k in circle(13, math.pi, TAU)], 0.9, "Kayu_Muda", 7)
    for t, foot in ((0.40, 76), (0.62, -6)):
        c = a + (b - a) * t
        m.tube([(c[0], c[1], foot), (c[0], c[1], c[2] - 11)], 2.0, "Kulit_Kayu", 9)
        for s in (-1, 1):
            tip = c + side * s * 7.6
            m.tube([(c[0], c[1], c[2] - 13), (tip[0], tip[1], c[2] + 2)], 1.4, "Kulit_Kayu", 8)
    m.hull((-80, -80, 0), (80, 80, 80))
    m.hull((80, 57, 0), (156, 93, 46))
    return m.build(0.5)


def engkol_sumur():
    """Titik nol di ujung batang penggulung, berputar di sumbu X."""
    m = Model("SM_SumurEngkol")
    m.tube([(0, 0, 0), (8, 0, 0), (8, 0, -22), (34, 0, -22)], 1.8, "Besi", 9)
    # Cukup panjang untuk dua tangan.
    m.lathe([(0, 10), (2.6, 10), (2.9, 22), (2.6, 34), (0, 34)], "Kayu_Muda", 14, (0, 0, -22), 0)
    return m.build(0)


def timba():
    """Timba kayu. Titik nol di puncak gagangnya, tempat tali terikat."""
    m = Model("SM_SumurTimba")
    m.lathe([(0, -33), (11, -33), (14.5, -9), (13, -9), (10, -31), (0, -31)], "Kayu_Muda", 24)
    m.lathe([(12.4, -12), (0, -11.8)], "Kaca", 20)
    for z, r in ((-29, 12.1), (-15, 14.2)):
        m.lathe([(r - 0.4, z), (r + 0.5, z), (r + 0.8, z + 3), (r, z + 3)], "Besi", 24)
    m.tube([(14 * math.cos(a), 0, -10 + 10 * math.sin(a)) for a in circle(13, 0, math.pi)], 0.8, "Besi", 7)
    return m.build(0)


def roda():
    """Roda sepeda. Titik nol di porosnya, berputar di sumbu Y."""
    m = Model("SM_SepedaRoda")
    m.tube([(33 * math.cos(a), 0, 33 * math.sin(a)) for a in circle(41)], 2.5, "Hitam", 12)
    m.tube([(29.8 * math.cos(a), 0, 29.8 * math.sin(a)) for a in circle(41)], 1.0, "Logam", 8)
    for i in range(20):
        a = TAU * i / 20
        m.tube([(2 * math.cos(a + 0.7), 1.6 * (-1) ** i, 2 * math.sin(a + 0.7)), (29.5 * math.cos(a), 0, 29.5 * math.sin(a))], 0.24, "Logam", 5)
    m.lathe([(2.6, -4.2), (3.2, -2), (3.2, 2), (2.6, 4.2), (0, 4.4)], "Logam", 14, (0, 0, 0), 1)
    # Pita merah di jeruji, supaya putarannya terbaca.
    m.box((14, -1.2, -3), (24, 1.2, 3), "Kain_Merah")
    return m.build(0)


def engkol():
    """Engkol dengan gir. Titik nol di porosnya. Kedua pedal dipasang tegak lurus sumbu Z saat sudutnya nol."""
    m = Model("SM_SepedaEngkol")
    m.lathe([(5.2, 3.2), (6.6, 3.2), (6.6, 4.2), (5.2, 4.2)], "Logam", 24, (0, 0, 0), 1)
    for i in range(5):
        a = TAU * i / 5
        m.tube([(0, 3.7, 0), (5.6 * math.cos(a), 3.7, 5.6 * math.sin(a))], 0.6, "Logam", 6)
    for s in (1, -1):
        m.tube([(0, s * 5, 0), (0, s * 7, -s * 10)], 1.1, "Logam", 7)
        m.box((-4.5, s * 7 + (0 if s > 0 else -9), -s * 10 - 1.4), (4.5, s * 7 + (9 if s > 0 else 0), -s * 10 + 1.4), "Hitam")
    return m.build(0)


def sepeda():
    """Sepeda onthel Kakek, menghadap X+, berdiri di standarnya."""
    m = Model("SM_Sepeda")
    P = lambda x, z, y=0.0: (x, y, z)
    for cx in (-56, 56):
        rows = [[(cx + 37.5 * math.cos(a), y, 36 + 37.5 * math.sin(a) - abs(y) * 0.18) for y in (-4.4, -2, 0, 2, 4.4)] for a in circle(21, 0.25 if cx < 0 else 0.5, 2.9 if cx < 0 else 2.7)]
        m.sheet(rows, "Cat_Hijau")
    # Dudukannya rendah dan engkolnya pendek, supaya kaki Damar yang pendek sampai ke pedal.
    seat, crank, head = P(-20, 68), P(-8, 46), P(38, 84)
    for a, b, r in ((seat, crank, 2.0), (seat, head, 2.0), (crank, P(41, 70), 2.0), (seat, P(-56, 36, 4), 1.2), (seat, P(-56, 36, -4), 1.2), (crank, P(-56, 36, 4), 1.3), (crank, P(-56, 36, -4), 1.3),
                    (P(36, 90), P(44, 62), 2.4), (P(44, 62, 4), P(56, 36, 4.6), 1.5), (P(44, 62, -4), P(56, 36, -4.6), 1.5), (seat, P(-23, 75), 1.5)):
        m.tube([a, b], r, "Cat_Hijau" if r > 1.4 and a != P(36, 90) or r == 2.4 else "Cat_Hijau", 10)
    m.blob(P(-24, 77.4), (13, 8.5, 3.6), "Kulit_Kayu", 2.4, 18, 8)
    m.blob(P(-13, 76.8), (8, 3.6, 2.8), "Kulit_Kayu", 2.4, 14, 7)
    m.tube([P(36, 88), P(34, 104)], 1.5, "Logam", 9)
    m.tube([(21, -37, 99.6), (28, -26, 102.2), (36, -14, 105), (36, 14, 105), (28, 26, 102.2), (21, 37, 99.6)], 1.4, "Logam", 10)
    for s in (-1, 1):
        m.tube([(20.4, s * 38, 99.4), (28.5, s * 24.5, 102.5)], 2.2, "Hitam", 10)
    # Bel besar di setang kanan.
    m.lathe([(0, 0), (4.6, 0.4), (4.8, 2), (3.4, 4.4), (0, 5.4)], "Logam", 20, (31, 14, 107))
    m.tube([(31, 14, 109), (28, 18, 108)], 0.7, "Besi", 6)
    # Lampu depan, engkol, rantai, boncengan, dan keranjang rotan.
    m.lathe([(0, -6), (4, -5), (6.4, 2), (6.4, 3)], "Logam", 20, (46, 0, 92), 0)
    m.lathe([(6.2, 3), (0, 4.2)], "Lampu_Kecil", 20, (46, 0, 92), 0)
    m.tube([P(-8, 52.4, 4), P(-56, 40, 4)], 0.7, "Besi", 6)
    m.tube([P(-8, 39.6, 4), P(-56, 32, 4)], 0.7, "Besi", 6)
    # Boncengan panjang berpapan: dulu tempat Kirana duduk, sekarang tempat rumahnya.
    for y in (-7, 7):
        m.tube([(-26, y * 0.6, 77), (-44, y, 76), (-114, y, 76)], 1.1, "Besi", 7)
        m.tube([(-108, y, 76), (-57, y * 0.72, 37)], 1.0, "Besi", 6)
        m.tube([(-62, y, 76), (-57, y * 0.72, 37)], 0.9, "Besi", 6)
    for i in range(4):
        m.tint = rng.random()
        m.box((-113 + i * 18.4, -12.5, 76.6), (-96.4 + i * 18.4, 12.5, 78.6), "Kayu_Muda")
    m.tint = 0
    # Dinamo botol yang rodanya menempel di ban belakang. Kabelnya digambar di ARdtGarden::DrawWire.
    m.lathe([(0, -7), (2.9, -6.4), (3.1, 3.6), (2.0, 5.0), (0, 5.2)], "Logam", 18, (-83.5, -7.4, 58))
    m.lathe([(1.0, 5), (1.0, 7), (2.3, 7.2), (2.3, 9.6), (0, 9.8)], "Hitam", 14, (-83.5, -7.4, 58))
    m.tube([(-83.5, -5, 56), (-72, -5, 50)], 0.9, "Besi", 6)
    for k in range(6):
        z, r = 80 + k * 4.6, 1 + k * 0.045
        m.tube([(62 + 15 * r * math.copysign(abs(math.cos(a)) ** 0.5, math.cos(a)), 17 * r * math.copysign(abs(math.sin(a)) ** 0.5, math.sin(a)), z) for a in circle(33)], 1.2, "Rotan", 6)
    for i in range(20):
        a = TAU * i / 20
        e = lambda r: (62 + 15 * r * math.copysign(abs(math.cos(a)) ** 0.5, math.cos(a)), 17 * r * math.copysign(abs(math.sin(a)) ** 0.5, math.sin(a)))
        m.tube([(*e(1.0), 79), (*e(1.22), 104)], 0.8, "Rotan", 5)
    m.box((48, -15, 79), (76, 15, 80.4), "Rotan")
    for i in range(9):
        p = np.array((62 + rng.uniform(-9, 9), rng.uniform(-11, 11), 96.0))
        leaf_cluster(m, p, 11, 5)
        flower_head(m, p + (rng.normal(0, 4), rng.normal(0, 4), rng.uniform(9, 16)), (rng.normal(0, 0.4), rng.normal(0, 0.4), 1), 5.2, ("Bunga_Kuning", "Bunga_Merah", "Bunga_Putih")[i % 3], 8)
    m.tube([P(-30, 32), (-36, -22, 0)], 1.2, "Besi", 7)
    m.hull((-114, -20, 0), (92, 20, 100))
    return m.build(0)


def kandang():
    m = Model("SM_Kandang")
    for x in (-68, 68):
        for y in (-46, 46):
            m.box((x - 4, y - 4, -8), (x + 4, y + 4, 52), "Kayu")
    m.box((-78, -56, 46), (78, 60, 52), "Kayu_Muda")
    for i in range(12):
        x = -72 + i * 12
        for y, side in ((-50, -1), (50, 1)):
            if side > 0 and 24 <= x < 60:
                m.tint = rng.random()
                m.box((x + 0.4, y - 1.6, 110), (x + 11.6, y + 1.6, 122), "Cat_Merah")
                continue
            m.tint = rng.random()
            m.box((x + 0.4, y - 1.6, 52), (x + 11.6, y + 1.6, 122), "Cat_Merah")
    for i in range(8):
        y = -50 + i * 12.5
        h = 122 + 42 * (1 - abs(y + 6.25) / 50)
        for x in (-72, 72):
            m.tint = rng.random()
            m.prism([(y + 0.4, 52), (y + 12.1, 52), (y + 12.1, 122 + 42 * (1 - abs(y + 12.1) / 50)), (y + 0.4, 122 + 42 * (1 - abs(y + 0.4) / 50))], 0, x - 1.6, x + 1.6, "Cat_Merah")
    m.tint = 0
    m.box((-70, -48, 52.2), (70, 46, 53), "Rotan")
    for a, b in (((20, 48.6, 52), (25, 54, 112)), ((59, 48.6, 52), (64, 54, 112)), ((20, 48.6, 108), (64, 54, 114))):
        m.box(a, b, "Cat_Putih")
    # Jendela kawat.
    for a, b in (((-58, 50, 74), (-10, 54, 78)), ((-58, 50, 102), (-10, 54, 106)), ((-58, 50, 74), (-54, 54, 106)), ((-14, 50, 74), (-10, 54, 106))):
        m.box(a, b, "Cat_Putih")
    m.quad((-34, 51.8, 90), (21, 0, 0), (0, 0, 13), (0, 1, 0), "Hitam")
    for i in range(9):
        m.tube([(-54 + i * 5, 52.6, 78), (-54 + i * 5, 52.6, 102)], 0.35, "Besi", 5)
    # Tangga ayam.
    m.beam((42, 58, 50), (42, 138, 0), 28, 3, "Kayu_Muda", (1, 0, 0))
    for i in range(7):
        t = (i + 0.7) / 7.4
        m.box((29, 58 + 80 * t - 1.4, 50 - 50 * t + 1), (55, 58 + 80 * t + 1.4, 50 - 50 * t + 4), "Kayu")
    # Atap jerami.
    for s in (-1, 1):
        for i in range(120):
            x = rng.uniform(-84, 84)
            z = rng.uniform(0, 1)
            a = np.array((x, s * 62 * z, 172 - 50 * z + rng.uniform(1, 5)))
            b = np.array((x + rng.normal(0, 4), s * (62 * z + 22), 172 - 50 * z - 17 + rng.uniform(0, 4)))
            m.tint = rng.random()
            m.tube([a, (a + b) / 2 + (0, 0, 2), b], [3.4, 3.4, 1.2], "Rotan", 6)
        m.tint = 0
        m.beam((-84, s * 1, 170), (-84, s * 70, 114), 6, 4, "Kayu", (1, 0, 0))
        m.beam((84, s * 1, 170), (84, s * 70, 114), 6, 4, "Kayu", (1, 0, 0))
        m.poly([(-82, 0, 169), (82, 0, 169), (82, s * 68, 114), (-82, s * 68, 114)][::-s], "Rotan")
    m.tube([(-88, 0, 176), (88, 0, 176)], 5, "Rotan", 10)
    m.hull((-76, -54, 0), (76, 54, 170))
    m.lathe([(0, 0), (16, 0), (19, 7), (17, 7), (14.6, 1.6), (0, 1.6)], "Genteng", 24, (-40, 96, 0))
    m.lathe([(16, 4.6), (0, 6.4)], "Meteran", 24, (-40, 96, 0))
    return m.build(0.5)


def ayam():
    """Ayam kampung gemuk, menghadap Y+. Titik nol di telapak kakinya."""
    m = Model("SM_Ayam")
    W, R = "Bulu_Putih", "Oyen"
    m.ball((0, 0, 19), (10.5, 14.5, 11.5), W, 28, 18)
    m.ball((0, 7, 24), (7.6, 8.4, 9.6), W, 24, 16)
    m.ball((0, 11.4, 34.4), (5.4, 5.6, 6.4), W, 22, 14)
    for s in (-1, 1):
        m.ball((s * 9.4, -1.5, 19.6), (2.4, 9.4, 7.0), R, 20, 12)
        m.ball((s * 9.9, -7, 18), (1.7, 6.4, 4.4), R, 16, 10)
        m.ball((s * 4.7, 13.6, 35.8), (1.1, 1.5, 1.7), "Hitam", 12, 8)
        m.ball((s * 5.5, 14.1, 36.5), (0.35, 0.5, 0.5), "Kilau", 8, 6)
        m.tube([(s * 4, 1, 9), (s * 4.2, 1.6, 1)], 1.0, "Meteran", 8)
        for a in (-0.6, 0, 0.6):
            m.tube([(s * 4.2, 1.6, 0.9), (s * 4.2 + 5 * math.sin(a), 1.6 + 5.4 * math.cos(a), 0.5)], [0.9, 0.5], "Meteran", 7)
    for i, (a, l) in enumerate(((-0.5, 14), (-0.2, 17), (0.1, 18), (0.4, 16))):
        m.ball((0, -13.5 - 3.4 * math.cos(a), 26 + 3 * i), (2.6 + (i % 2), 6.2, l * 0.42), R, 16, 10)
    for y, z, r in ((8.4, 41.6, 2.2), (11.4, 42.6, 2.6), (14.2, 40.8, 2.0)):
        m.ball((0, y, z), (1.1, r, r * 1.15), "Kain_Merah", 14, 9)
    m.lathe([(2.0, 0), (1.3, 2.6), (0, 4.8)], "Meteran", 14, (0, 16.0, 33.8), 1)
    m.ball((0, 16, 29.6), (1.2, 1.4, 2.5), "Kain_Merah", 12, 8)
    return m.build(0)


def orangan():
    """Orang-orangan sawah memakai baju lama Kakek."""
    m = Model("SM_Orangan")
    m.tube([(0, 0, -14), (0, 0, 190)], 3.4, "Kulit_Kayu", 10)
    m.tube([(-82, 0, 140), (82, 0, 143)], 2.8, "Kulit_Kayu", 10)
    rows = []
    for i in range(23):
        t = i / 22
        z = 154 - 74 * t
        r = 17 + 9 * t + 1.2 * math.sin(t * 9)
        rows.append([((r + 1.6 * math.sin(6 * a + 3 * t)) * math.cos(a), (r * 0.72 + 1.6 * math.sin(6 * a + 3 * t)) * math.sin(a), z + 2.4 * math.sin(3 * a) * t) for a in circle(33)])
    m.sheet(rows, "Kain_Biru")
    m.lathe([(19, 152), (13, 158), (6, 160)], "Kain_Biru", 28)
    for s in (-1, 1):
        m.tube([(s * 14, 0, 146), (s * 38, 0, 142.5), (s * 60, 0, 139)], [9.5, 8.6, 9.2], "Kain_Biru", 18)
        for k in range(16):
            a = rng.uniform(0, TAU)
            m.tube([(s * 58, 5 * math.cos(a), 141 + 5 * math.sin(a)), (s * (74 + rng.uniform(0, 9)), 9 * math.cos(a), 139 + 9 * math.sin(a) - 4)], [0.8, 0.4], "Rotan", 5)
    for z in (146, 130, 114, 98):
        m.ball((0, 14 + (146 - z) * 0.075, z), (1.7, 0.9, 1.7), "Kayu_Muda", 12, 8)
    m.ball((0, 1, 176), (16, 15, 17), "Kardus", 28, 18)
    m.tube([(15.0 * math.cos(a), 1 + 14 * math.sin(a), 161.5) for a in circle(25)], 1.6, "Rotan", 8)
    for s in (-1, 1):
        m.ball((s * 5.8, 14.6, 179), (2.3, 1.2, 2.6), "Hitam", 14, 9)
        for d in (-1, 1):
            m.beam((s * 11 - 2.4, 12.6, 171 - d * 2.4), (s * 11 + 2.4, 12.6, 171 + d * 2.4), 0.8, 0.8, "Kain_Merah")
    m.tube([(9 * math.cos(a), 1 + 15.4 * math.cos(math.asin(min(1, abs(9 * math.cos(a)) / 15))) , 172 - 5 * math.sin(a)) for a in circle(13, 0.15, math.pi - 0.15)], 0.8, "Kain_Merah", 7)
    m.lathe([(44, 180), (45, 181.4), (24, 192), (3, 205), (0, 206)], "Rotan", 40)
    m.lathe([(0, 203), (24, 190), (44, 180)], "Rotan", 40)
    for r, z in ((36, 186.6), (24, 192.8), (12, 200)):
        m.tube([(r * math.cos(a), r * math.sin(a), z) for a in circle(41)], 0.6, "Kayu", 6)
    m.hull((-12, -12, 0), (12, 12, 200))
    return m.build(0)


def bedeng():
    """Satu bedeng sayur sepanjang 3 meter: kubis dan wortel berselang-seling."""
    m = Model("SM_Bedeng")
    m.blob((0, 0, 0), (158, 52, 17), "Tanah", 5.0, 44, 12, 0.10)
    for x in np.linspace(-128, 128, 7):
        for y in (-22, 24):
            p = np.array((x + rng.normal(0, 4), y + rng.normal(0, 3), 15.0))
            if rng.random() < 0.6:
                m.ball(tuple(p + (0, 0, 8)), (9.5, 9.5, 8.5), "Daun_Semak", 18, 11)
                for k in range(15):
                    a, e = k * 2.4, 0.25 + 0.06 * k
                    d = np.array((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
                    m.tint = rng.random()
                    leaf(m, p + (0, 0, 2), d, 21 - 0.4 * k, 17, "Daun" if k < 9 else "Daun_Semak")
            else:
                m.lathe([(0, -4), (4.4, 0), (4.0, 2.4), (0, 3.4)], "Oyen", 14, tuple(p))
                for k in range(11):
                    a = rng.uniform(0, TAU)
                    tip = p + (10 * math.cos(a), 10 * math.sin(a), rng.uniform(17, 27))
                    m.tube([p + (0, 0, 2), (p + tip) / 2 + (0, 0, 3), tip], [0.7, 0.6, 0.3], "Daun", 5)
                    for t in (0.5, 0.75, 0.95):
                        leaf_cluster(m, p + (tip - p) * t, 5.4, 2)
    m.tint = 0
    m.hull((-150, -42, 0), (150, 42, 13))
    return m.build(0)


def pagar_pintu():
    """Potongan pagar dengan pintu ke kebun samping: dua tiang, lengkungan bunga, dan pagar pendek di kiri kanannya."""
    m = Model("SM_PagarPintu")
    for s in (-1, 1):
        for i in range(3):
            y = s * (76 + i * 25)
            h = 104 + rng.uniform(-3, 6)
            m.tint = rng.random()
            m.prism([(y - 9, 2), (y + 9, 2), (y + 9, h), (y, h + 13), (y - 9, h)], 0, -2.2, 2.2, "Cat_Putih")
        m.tint = 0
        for z in (30, 82):
            m.box((2.2, min(s * 64, s * 150), z), (6.8, max(s * 64, s * 150), z + 11), "Cat_Putih")
        m.box((-7, s * 66 - 7, -12), (7, s * 66 + 7, 176), "Kayu")
        m.ball((0, s * 66, 182), (8, 8, 8), "Kayu", 18, 12)
        m.hull((-7, min(s * 60, s * 150), 0), (7, max(s * 60, s * 150), 124))
    arch = [(0, 66 * math.cos(a), 176 + 46 * math.sin(a)) for a in circle(25, 0, math.pi)]
    for d in (-5, 5):
        m.tube([(d, y, z) for _, y, z in arch], 2.0, "Besi", 9)
    for i in range(130):
        _, y, z = arch[rng.integers(len(arch))]
        p = np.array((rng.uniform(-8, 8), y + rng.normal(0, 4), z + rng.normal(2, 4)))
        leaf_cluster(m, p, rng.uniform(8, 14), 4)
        if i % 5 == 0:
            flower_head(m, p + (0, 0, 5), (rng.normal(0, 0.8), rng.normal(0, 0.5), 0.6), rng.uniform(4, 6.4), ("Bunga_Ungu", "Bunga_Putih")[i % 2], 7)
    # Papan nama kecil menghadap halaman.
    m.box((-9, -34, 196), (-6, 34, 212), "Kayu_Muda")
    m.tube([(-7.5, -26, 212), (-3, -26, 220)], 0.7, "Besi", 6)
    m.tube([(-7.5, 26, 212), (-3, 26, 220)], 0.7, "Besi", 6)
    return m.build(0.4)


def pintu_kebun():
    """Daun pintu. Titik nol di engselnya, daunnya memanjang ke Y+."""
    m = Model("SM_PintuKebun")
    for i in range(6):
        y = 2 + i * 19
        h = 118 + 16 * math.sin(math.pi * (i + 0.5) / 6)
        m.tint = rng.random()
        m.prism([(y + 0.5, 6), (y + 18.4, 6), (y + 18.4, h), (y + 9.4, h + 9), (y + 0.5, h)], 0, -2.2, 2.2, "Cat_Biru")
    m.tint = 0
    for z in (24, 92):
        m.box((2.2, 2, z), (6.4, 115, z + 11), "Cat_Biru")
    m.beam((4.2, 8, 34), (4.2, 109, 94), 9, 3.6, "Cat_Biru", (1, 0, 0))
    for z in (28, 96):
        m.box((-3.4, -4, z), (-2.2, 34, z + 5), "Besi")
    m.box((-4.6, 104, 66), (-2.2, 117, 74), "Besi")
    # Gembok yang menggantung di sisi halaman.
    m.box((-9.4, 105, 50), (-5.0, 116, 61), "Logam")
    m.tube([(-7.2, 110.5 + 3.8 * math.cos(a), 61 + 7 * math.sin(a)) for a in circle(13, 0, math.pi)], 0.9, "Besi", 8)
    m.hull((-3, 0, 0), (7, 117, 134))
    return m.build(0.5)


def kamera_tua():
    """Kamera kotak Kakek di atas kaki tiga, lensanya menghadap Y+."""
    m = Model("SM_KameraTua")
    for i in range(3):
        a = TAU * i / 3 + math.pi / 6
        foot = (44 * math.cos(a), 44 * math.sin(a), 0)
        for d in (-1, 1):
            q = (math.cos(a + 1.57) * d * 2.6, math.sin(a + 1.57) * d * 2.6)
            m.beam((7 * math.cos(a) + q[0], 7 * math.sin(a) + q[1], 116), (30 * math.cos(a) + q[0], 30 * math.sin(a) + q[1], 38), 2.6, 3.0, "Kayu")
        m.tube([(26 * math.cos(a), 26 * math.sin(a), 54), foot], [2.0, 1.4], "Kayu_Muda", 9)
        m.lathe([(2.2, 0), (2.4, 3), (1.6, 5)], "Logam", 10, foot)
    m.lathe([(13, 114), (13, 118), (6, 119), (6, 122)], "Logam", 24)
    m.box((-21, -20, 122), (21, -4, 164), "Kayu_Muda")
    m.box((-19, 16, 124), (19, 21, 162), "Kayu_Muda")
    m.box((-23, -20, 119), (23, 24, 122.6), "Kayu")
    for s in (-1, 1):
        for z in (124, 160):
            m.box((s * 20 - 2, -20.4, z), (s * 20 + 2, -3.6, z + 2.6), "Logam")
    for k in range(8):
        y, w = -4 + k * 2.6, (17.5, 14.8)[k % 2]
        m.box((-w, y, 143 - w), (w, y + 2.6, 143 + w), "Kain_Merah")
    m.lathe([(12, 20.6), (12, 24), (9.4, 25), (9.4, 34), (10.6, 36), (8.4, 37.4)], "Logam", 32, (0, 0, 143), 1)
    m.lathe([(8.4, 36), (4.6, 34.6), (0, 34)], "Kaca", 32, (0, 0, 143), 1)
    rows = []
    for i in range(17):
        t = i / 16
        rows.append([(x + 2.2 * math.sin(5 * t + x * 0.3) * t, -21 - 7 * math.sin(math.pi * min(1, t * 1.4) * 0.5) - 2.4 * math.sin(x * 0.4) * t, 167 - 56 * t) for x in np.linspace(-23, 23, 25)])
    m.sheet(rows, "Hitam")
    m.sheet([[(x, y, 166.4 + 1.2 * math.sin(x * 0.4)) for x in np.linspace(-23, 23, 25)] for y in (-22, -14, -6, 2)], "Hitam")
    m.tube([(23, -8, 140), (34, -14, 126), (30, -20, 108)], 0.5, "Besi", 6)
    m.ball((30, -20, 104), (3.6, 3.6, 4.8), "Kain_Merah", 14, 10)
    m.hull((-24, -24, 0), (24, 24, 165))
    return m.build(0.4)


# ---- loteng ----
LX, LY, KNEE, RIDGE = 1000, 550, 120, 520
WIN_Z, WIN_R = 215, 105
SKY = ((-420, -180), (300, 540))  # dua jendela atap di sisi belakang, dalam X
SKY_Y = (-430, -210)
roof = lambda y: KNEE + (RIDGE - KNEE) * (1 - abs(y) / LY)


def gable_edge(a):
    """Jarak dari tengah jendela bundar ke tepi dinding ujung, ke arah sudut a pada bidang (y, z)."""
    c, s = math.cos(a), math.sin(a)
    best = 1e9
    corners = [(-LY, 0), (LY, 0), (LY, KNEE), (0, RIDGE), (-LY, KNEE)]
    for (y0, z0), (y1, z1) in zip(corners, corners[1:] + corners[:1]):
        dy, dz = y1 - y0, z1 - z0
        det = c * -dz + s * dy
        if abs(det) < 1e-6:
            continue
        ry, rz = y0, z0 - WIN_Z
        t = (ry * -dz + rz * dy) / det
        u = (c * rz - s * ry) / det
        if t > 0 and -1e-6 <= u <= 1 + 1e-6:
            best = min(best, t)
    return best


def gable_steps(n):
    """Pasangan sudut mengelilingi jendela bundar. Sudut ruangannya ikut dihitung, supaya tidak ada segitiga bolong di pojok."""
    corners = [math.atan2(z - WIN_Z, y) % TAU for y, z in ((-LY, 0), (LY, 0), (LY, KNEE), (0, RIDGE), (-LY, KNEE))]
    turns = sorted([TAU * i / n for i in range(n)] + corners)
    return list(zip(turns, turns[1:] + [turns[0] + TAU]))


def slope(m, x0, x1, ya, yb, mat):
    """Sepotong langit-langit miring, menghadap ke dalam."""
    s = 1 if ya > 0 or yb > 0 else -1
    a, b = np.array((0, ya, roof(ya)), float), np.array((0, yb, roof(yb)), float)
    n = np.array((0, -s * (RIDGE - KNEE), -LY), float)
    m.grid(((x0 + x1) / 2, *((a + b) / 2)[1:]), ((x1 - x0) / 2, 0, 0), tuple((b - a) / 2), tuple(n / np.linalg.norm(n)), mat, 100)


def loteng():
    m = Model("SM_Loteng")
    m.grid((0, 0, 0), (LX, 0, 0), (0, LY, 0), (0, 0, 1), "Papan", 110)
    m.hull((-LX, -LY, -20), (LX, LY, 0))
    # Dinding rendah di kedua sisi, papan bercat seperti di bawah.
    for y, s in ((-LY, 1), (LY, -1)):
        for x in range(-LX, LX, 25):
            m.tint = rng.random() * 0.5
            m.quad((x + 12.5, y, KNEE / 2), (12.1, 0, 0), (0, 0, KNEE / 2), (0, s, 0), "Cat_Biru")
        m.tint = 0
        # Di balik papan ada dinding, supaya celah antarpapan tidak tembus ke halaman.
        m.quad((0, y - s * 0.8, KNEE / 2), (LX, 0, 0), (0, 0, KNEE / 2 + 1), (0, s, 0), "Kayu")
        # Penahannya 34 cm di depan dinding: lebih ke pinggir lagi, atapnya terlalu rendah untuk helm Kirana.
        m.hull((-LX, min(y + s * 34, y - s * 20), 0), (LX, max(y + s * 34, y - s * 20), 420))
    # Langit-langit miring. Sisi depan hanya terlihat dari dalam, jadi tidak menghalangi kamera.
    slope(m, -LX, LX, LY, 0, "Kayu_Muda")
    edges = [-LX, *(v for pair in SKY for v in pair), LX]
    for i in range(0, len(edges), 2):
        slope(m, edges[i], edges[i + 1], -LY, 0, "Kayu_Muda")
    for x0, x1 in SKY:
        slope(m, x0, x1, -LY, SKY_Y[0], "Kayu_Muda")
        slope(m, x0, x1, SKY_Y[1], 0, "Kayu_Muda")
        for x in (x0, x1, (x0 + x1) / 2):
            m.beam((x, SKY_Y[0] - 6, roof(SKY_Y[0] - 6) - 2), (x, SKY_Y[1] + 6, roof(SKY_Y[1] + 6) - 2), 8 if x in (x0, x1) else 4, 8, "Cat_Putih", (1, 0, 0))
        for y in (*SKY_Y, sum(SKY_Y) / 2):
            m.beam((x0, y, roof(y) - 2), (x1, y, roof(y) - 2), 8 if y in SKY_Y else 4, 8, "Cat_Putih")
    # Dinding ujung dengan jendela bundar.
    for x, s in ((-LX, 1), (LX, -1)):
        for a, b in gable_steps(60):
            p = [(x, r * math.cos(t), WIN_Z + r * math.sin(t)) for t, r in ((a, WIN_R), (a, gable_edge(a)), (b, gable_edge(b)), (b, WIN_R))]
            m.poly(p if s < 0 else p[::-1], "Kertas")
        m.lathe([(WIN_R - 5, -s * 6), (WIN_R - 5, s * 8), (WIN_R + 12, s * 8), (WIN_R + 12, 0)][::s], "Kayu", 48, (x, 0, WIN_Z), 0)
        m.box((x - 2, -WIN_R, WIN_Z - 3), (x + 2, WIN_R, WIN_Z + 3), "Kayu")
        m.box((x - 2, -3, WIN_Z - WIN_R), (x + 2, 3, WIN_Z + WIN_R), "Kayu")
        m.hull((min(x, x - s * 20), -LY, 0), (max(x, x - s * 20), LY, 420))
    # Rangka kayu: rusuk hanya di sisi belakang, balok pengikat melintang di atas kepala.
    for x in range(-900, 901, 200):
        if any(a - 12 < x < b + 12 for a, b in SKY):
            continue
        m.beam((x, -LY + 4, KNEE - 2), (x, 0, RIDGE - 8), 13, 15, "Kayu", (1, 0, 0))
        m.box((x - 7, -LY, 0), (x + 7, -LY + 11, KNEE), "Kayu")
    for x in range(-800, 801, 400):
        m.box((x - 8, -178, 384), (x + 8, 178, 400), "Kayu")
        m.box((x - 6, -6, 400), (x + 6, 6, 512), "Kayu")
    m.box((-LX, -9, RIDGE - 24), (LX, 9, RIDGE - 6), "Kayu")
    # Tepi lantai yang terpotong, seperti rumah boneka yang dibelah.
    m.box((-LX, LY, -14), (LX, LY + 5, 0), "Kayu")
    for x in range(-980, 981, 80):
        m.box((x - 8, LY - 30, -44), (x + 8, LY + 2, -14), "Kayu")
    m.box((-LX, LY - 34, -58), (LX, LY + 6, -44), "Kayu")
    return m.build(0.8)


def kulit_loteng():
    """Selubung tak terlihat yang menahan matahari, dengan lubang di jendela."""
    m = Model("SM_Kulit_Loteng")
    t = 16
    m.box((-LX - t, -LY - t, -30), (LX + t, LY + t, -4), "Papan")
    for y in (-LY - t, LY + 2):
        m.box((-LX - t, y, -30), (LX + t, y + t - 2, KNEE), "Cat_Biru")

    def slab(x0, x1, ya, yb):
        m.prism([(ya, roof(ya) + 3), (yb, roof(yb) + 3), (yb, roof(yb) + 3 + t), (ya, roof(ya) + 3 + t)], 0, x0, x1, "Kayu_Muda")
    slab(-LX - t, LX + t, 0, LY)
    edges = [-LX - t, *(v for pair in SKY for v in pair), LX + t]
    for i in range(0, len(edges), 2):
        slab(edges[i], edges[i + 1], -LY, 0)
    for x0, x1 in SKY:
        slab(x0, x1, -LY, SKY_Y[0])
        slab(x0, x1, SKY_Y[1], 0)
    for x0 in (-LX - t, LX + 2):
        for a, b in gable_steps(24):
            m.prism([(r * math.cos(q), WIN_Z + r * math.sin(q)) for q, r in ((a, WIN_R), (a, gable_edge(a) + 6), (b, gable_edge(b) + 6), (b, WIN_R))], 0, x0, x0 + t - 2, "Kertas")
    return m.build(0)


def string_lights(m, a, b, sag, count, mat="Lampu_Kecil"):
    a, b = np.array(a, float), np.array(b, float)
    path = [a + (b - a) * t - (0, 0, sag * 4 * t * (1 - t)) for t in np.linspace(0, 1, count * 2 + 1)]
    m.tube(path, 0.5, "Hitam", 5)
    for p in path[1:-1:2]:
        m.ball((p[0], p[1], p[2] - 4), (2.3, 2.3, 3.0), mat, 12, 8)


def loteng_isi():
    m = Model("SM_LotengIsi")
    # Lubang tangga dengan tutup yang terbuka.
    hx, hy = -620, 90
    m.quad((hx, hy, 0.4), (40, 0, 0), (0, 40, 0), (0, 0, 1), "Hitam")
    for a, b in (((-48, -48, 0), (48, -40, 7)), ((-48, 40, 0), (48, 48, 7)), ((-48, -40, 0), (-40, 40, 7)), ((40, -40, 0), (48, 40, 7))):
        m.box((hx + a[0], hy + a[1], a[2]), (hx + b[0], hy + b[1], b[2]), "Kayu")
    m.box((hx - 42, hy - 52, 6), (hx + 42, hy - 48, 88), "Kayu_Muda", turn=(0, 12), pivot=(hx, hy - 48, 6))
    for s in (-1, 1):
        m.tube([(hx + s * 17, hy - 38, 2), (hx + s * 17, hy - 44, 26), (hx + s * 17, hy - 60, 4)], 1.6, "Rotan", 8)
    # Tangga kardus menuju celengan: tiap anak tangga 45 cm, masih terjangkau lompatan.
    for lo, hi, k in (((560, -486, 0), (656, -388, 45), 0), ((662, -500, 0), (758, -392, 46), 1), ((664, -496, 46.6), (756, -396, 90), 0),
                      ((764, -506, 0), (872, -396, 48), 1), ((768, -502, 48.6), (868, -400, 92), None), ((770, -500, 92.6), (866, -402, 135), 1)):
        moving_box(m, lo, hi, k)
        m.hull(lo, hi)
    # Kandang sofa dan lemari yang ditutup kain.
    for x, w, h in ((-560, 76, 74), (-430, 44, 118)):
        m.blob((x, -476, h * 0.46), (w, 44, h * 0.56), "Kain_Putih", 4.2, 40, 20, 0.05)
        for i in range(14):
            a = TAU * i / 14
            m.blob((x + w * 0.96 * math.cos(a), -476 + 43 * math.sin(a), 7), (9, 9, 12), "Kain_Putih", 2.2, 12, 7, 0.1)
        m.hull((x - w, -520, 0), (x + w, -434, h))
    # Bak cuci tempat perahu berlabuh.
    m.lathe([(0, 1), (52, 1), (60, 34), (63, 34), (63, 38), (58, 38), (50, 5), (0, 5)], "Logam", 40, (-20, -430, 0))
    m.lathe([(56, 26), (0, 26.2)], "Percik", 40, (-20, -430, 0))
    m.tube([(-20 + 66 * math.cos(a), -430, 28 + 8 * math.sin(a)) for a in circle(9, -0.6, 0.9)], 1.2, "Logam", 7)
    m.hull((-78, -488, 0), (38, -372, 38))
    # Meja rendah tempat helm.
    m.box((238, -490, 40), (338, -420, 45), "Kayu")
    for x in (246, 330):
        for y in (-484, -426):
            m.box((x - 4, y - 4, 0), (x + 4, y + 4, 40), "Kayu")
    m.hull((238, -490, 0), (338, -420, 45))
    m.box((272, -486, 45), (322, -466, 49), "Kardus")
    mug(m, 252, -440, 45)
    # Koper bertumpuk, radio tua, tumpukan koran, cermin, dan buaian.
    for x0, x1, y0, y1, z0, z1, mat in ((60, 156, -522, -464, 0, 26, "Kulit_Kayu"), (68, 150, -518, -468, 26.6, 48, "Cat_Hijau"), (76, 140, -514, -474, 48.6, 66, "Kain_Merah")):
        m.box((x0, y0, z0), (x1, y1, z1), mat)
        for x in (x0 + 12, x1 - 12):
            m.box((x - 3, y1, z0 + 2), (x + 3, y1 + 1.2, z1 - 2), "Logam")
        m.tube([((x0 + x1) / 2 + 10 * math.cos(a), y1 + 2 + 5 * math.sin(a), (z0 + z1) / 2) for a in circle(11, 0, math.pi)], 1.1, "Hitam", 7)
    m.hull((60, -522, 0), (156, -462, 66))
    m.box((88, -506, 66.6), (132, -484, 96), "Kayu")
    m.lathe([(8, 0), (8, 1.4), (0, 1.8)], "Rotan", 24, (100, -484, 82), 1)
    for x in (116, 126):
        m.lathe([(2.4, 0), (2.4, 2.4), (0, 2.8)], "Logam", 14, (x, -484, 74), 1)
    m.box((112, -484, 80), (129, -483, 90), "Lampu_Kecil")
    for i in range(16):
        m.tint = rng.random()
        j = rng.normal(0, 1.6, 2)
        m.box((184 + j[0], -520 + j[1], i * 3), (222 + j[0], -470 + j[1], i * 3 + 2.8), "Putih")
    m.tint = 0
    m.tube([(203, -526, 26), (203, -526, 49), (203, -464, 49), (203, -464, 20)], 0.7, "Rotan", 6)
    m.hull((184, -522, 0), (222, -468, 48))
    # Cermin berdiri.
    mx, my = 440, -470
    m.lathe([(33, 0), (38, 0), (38, 4), (33, 4)], "Kayu", 40, (mx, my, 104), 1)
    m.lathe([(33, 2.4), (0, 2.4)][::-1], "Kaca", 40, (mx, my, 104), 1)
    for s in (-1, 1):
        m.box((mx + s * 42 - 3, my - 2, 0), (mx + s * 42 + 3, my + 5, 132), "Kayu")
        m.box((mx + s * 42 - 3, my - 24, 0), (mx + s * 42 + 3, my + 28, 6), "Kayu")
    m.box((mx - 42, my, 24), (mx + 42, my + 4, 30), "Kayu")
    m.hull((mx - 46, my - 24, 0), (mx + 46, my + 28, 140))
    # Tangga kuda di dekat jendela bundar, tempat Kirana mengintip gembok.
    m.box((880, -92, 0), (986, 92, 28), "Kayu_Muda")
    m.box((930, -84, 28), (986, 84, 56), "Kayu_Muda")
    m.hull((880, -92, 0), (986, 92, 28))
    m.hull((930, -84, 28), (986, 84, 56))
    m.tube([(980, -70, 58), (980, -70, 118), (980, 70, 118), (980, 70, 58)], 2.4, "Logam", 10)
    # Barang pendek di sisi depan, supaya tidak menghalangi kamera.
    for x, w, d, h, k in ((-900, 40, 34, 38, 0), (-300, 46, 30, 34, 1), (180, 38, 30, 36, 0), (640, 50, 32, 38, 1)):
        moving_box(m, (x - w, 540 - d * 2, 0), (x + w, 540, h), k)
        m.hull((x - w, 540 - d * 2, 0), (x + w, 540, h))
    m.tube([(-120, 522, 13), (70, 516, 13)], 12, "Kain_Merah", 18)
    m.tube([(330, 520, 11), (500, 526, 11)], 10, "Kain_Biru", 18)
    # Permadani bundar di tengah.
    for i in range(20):
        r = 5 + i * 7.4
        m.tube([(90 + r * math.cos(a), 40 + r * math.sin(a), 0.4) for a in circle(max(18, int(r)))], 2.0 * 1.55, ("Kain_Merah", "Kain_Putih", "Kain_Biru", "Meteran", "Kain_Hijau")[(i // 2) % 5], 6)
    # Lampu kecil dan bendera perca di antara balok pengikat.
    for a, b in ((-800, -400), (-400, 0), (0, 400), (400, 800)):
        string_lights(m, (a, -150, 384), (b, -150, 384), 34, 9)
        string_lights(m, (a, 0, 384), (b, 0, 384), 26, 9)
        for i in range(8):
            t = (i + 0.5) / 8
            x, z = a + (b - a) * t, 384 - 44 * 4 * t * (1 - t)
            rows = [[(x - 15 * (1 - v) + 30 * (1 - v) * u, 150 + 2.4 * math.sin(3 * v + i), z - 32 * v) for u in np.linspace(0, 1, 5)] for v in np.linspace(0, 0.98, 6)]
            m.sheet(rows, ("Kain_Merah", "Meteran", "Kain_Biru", "Kain_Hijau", "Kain_Putih")[i % 5])
        m.tube([(a + (b - a) * t, 150, 384 - 44 * 4 * t * (1 - t)) for t in np.linspace(0, 1, 17)], 0.6, "Rotan", 5)
    # Foto lama di dinding rendah.
    for i, x in enumerate((-250, -210, 420, 470)):
        w = 15
        m.box((x - w - 2, -LY, 74 - w - 2), (x + w + 2, -LY + 3, 74 + w + 2), "Kayu")
        m.picture((x, -LY + 3.3, 74), (w, 0, 0), (0, 0, w), (0, 1, 0), "Isi", cell(i % 4, 0))
    return m.build(0.4)


def kotak_foto():
    """Lemari Nenek yang disulap jadi kotak foto. Tirainya menghadap Y+."""
    m = Model("SM_KotakFoto")
    for a, b in (((-74, -48, 0), (-68, 48, 206)), ((68, -48, 0), (74, 48, 206)), ((-74, -50, 0), (74, -46, 206)), ((-80, -54, 206), (80, 56, 216)), ((-74, -48, 0), (74, 48, 10))):
        m.box(a, b, "Bufet")
    for i in range(6):
        m.box((-68 + i * 22.8, -46, 10), (-46 + i * 22.8, -44.6, 206), "Kain_Merah")
    m.tube([(-70, 47, 196), (70, 47, 196)], 1.8, "Logam", 10)
    rows = []
    for i in range(19):
        t = i / 18
        rows.append([(-66 + 74 * u * (1 - 0.18 * math.sin(math.pi * t)), 47 + 4.2 * math.sin(u * 34 + t), 195 - 172 * t) for u in np.linspace(0, 1, 49)])
    m.sheet(rows, "Gorden")
    m.lathe([(13, 30), (15, 33), (13, 36), (0, 37)], "Kain_Merah", 26, (36, -4, 0))
    m.tube([(36, -4, 10), (36, -4, 32)], 2.6, "Logam", 12)
    # Papan nama berlampu.
    m.box((-60, 50, 216), (60, 57, 250), "Kayu_Muda")
    for i in range(22):
        t = i / 22 * 4
        k, f = int(t), t - int(t)
        x, z = ((-56 + 112 * f, 247), (56, 247 - 28 * f), (56 - 112 * f, 219), (-56, 219 + 28 * f))[k]
        m.ball((x, 58, z), (2.6, 2.2, 2.6), "Lampu_Kecil", 12, 8)
    for pts in (((-40, 0), (-40, 18)), ((-40, 18), (-29, 18)), ((-40, 9.5), (-31, 9.5)), ((27, 18), (41, 18)), ((34, 18), (34, 0))):
        (x0, z0), (x1, z1) = pts
        m.beam((x0, 57.6, 224 + z0), (x1, 57.6, 224 + z1), 3.6, 1.8, "Kain_Merah", (0, 1, 0))
    for cx in (-15, 9):
        m.tube([(cx + 8 * math.cos(a), 57.6, 233 + 9 * math.sin(a)) for a in circle(25)], 1.8, "Kain_Merah", 8)
    for i in range(4):
        m.box((54, 48.2, 150 - i * 21), (68, 49.4, 169 - i * 21), "Putih")
        m.picture((61, 49.7, 160.5 - i * 21), (5.8, 0, 0), (0, 0, 7.2), (0, 1, 0), "Isi", cell(i % 3, 0))
    m.hull((-76, -52, 0), (76, 50, 216))
    return m.build(0.6)


def gambar_krayon():
    m = Model("SM_GambarKrayon")
    for s in (-1, 1):
        m.beam((s * 26, 4, 0), (s * 8, -8, 128), 5, 4, "Kayu_Muda", (1, 0, 0))
    m.beam((0, -40, 0), (0, -9, 124), 5, 4, "Kayu_Muda", (1, 0, 0))
    m.box((-34, -3, 42), (34, 7, 46), "Kayu_Muda")
    m.box((-31, -3.4, 46), (31, -1.4, 108), "Kayu", turn=(0, 5), pivot=(0, 0, 46))
    m.picture((0, -3.7, 77), (28, 0, 0), (0, -2.45, 28), (0, 0.996, 0.087), "Isi", cell(0, 3))
    for i, mat in enumerate(("Kain_Merah", "Cat_Biru", "Meteran", "Daun_Semak")):
        m.tube([(-24 + i * 7, 4.6, 47.2), (-18.6 + i * 7, 5.0, 47.2)], 0.9, mat, 8)
    m.hull((-30, -30, 0), (30, 8, 110))
    return m.build(0.4)


def perahu_kertas():
    """Tiga perahu kertas. Titik nol di permukaan airnya."""
    m = Model("SM_PerahuKertas")
    for cx, cy, turn, k, mat in ((-14, 8, 0.4, 1.0, "Putih"), (17, -9, -0.7, 0.8, "Meteran"), (10, 21, 1.9, 0.66, "Jepit")):
        c, s = math.cos(turn), math.sin(turn)
        P = lambda x, y, z: (cx + (x * c - y * s) * k, cy + (x * s + y * c) * k, z * k)
        bow, stern, l, r, peak = P(-24, 0, 13), P(24, 0, 13), P(0, 9, 8), P(0, -9, 8), P(0, 0, 25)
        keel0, keel1 = P(-12, 0, -2), P(12, 0, -2)
        for tri in ((bow, l, keel0), (l, keel1, keel0), (l, stern, keel1), (bow, keel0, r), (r, keel0, keel1), (r, keel1, stern),
                    (P(-12, 0, 6), peak, P(0, 4, 6)), (P(12, 0, 6), P(0, 4, 6), peak), (P(-12, 0, 6), P(0, -4, 6), peak), (P(12, 0, 6), peak, P(0, -4, 6))):
            m.poly(list(tri), mat)
            m.poly(list(tri)[::-1], mat)
    return m.build(0)


def helm():
    """Helm sepeda kecil kuning dengan bintang merah, menghadap Y+."""
    m = Model("SM_Helm")
    shell = [(0, 21.5), (6, 20.8), (11.6, 17.6), (15.2, 12), (16.4, 5), (16.4, 1.6), (15.2, 1.2), (14.4, 5), (11, 14), (0, 18.6)]
    m.lathe(shell[::-1], "Meteran", 36)
    m.tube([(16.5 * math.cos(a), 16.5 * math.sin(a), 2) for a in circle(41)], 1.2, "Hitam", 8)
    for s in (-1, 0, 1):
        m.tube([(s * 6, 15.6 * math.cos(a) , 4 + 17.6 * math.sin(a) - abs(s) * 1.4) for a in circle(15, 0.25, 2.9)], 1.3, "Kain_Merah", 8)
    star = [(r * math.cos(a), r * math.sin(a)) for i in range(10) for r, a in (((4.6, 2.0)[i % 2], math.pi / 2 + i * math.pi / 5),)]
    m.prism([(9.5 + z, x) for x, z in star], 1, 14.4, 16.4, "Kain_Merah")
    for s in (-1, 1):
        m.tube([(s * 15.6, 2, 2), (s * 12, 5, -3), (s * 3, 9, -1)], 0.7, "Kain_Merah", 6)
    m.box((-3.4, 8, -2.2), (3.4, 10.4, 0.8), "Hitam")
    return m.build(0.2)


def celengan():
    """Celengan ayam jago dari tanah liat, menghadap Y+."""
    m = Model("SM_Celengan")
    m.lathe([(0, 0), (9, 0), (9.6, 3), (7, 5)], "Genteng", 28)
    m.ball((0, 0, 17), (12.6, 16, 13), "Genteng", 32, 20)
    m.ball((0, 9.4, 28), (7.4, 8, 11), "Genteng", 26, 16)
    m.ball((0, 13, 38.4), (6, 6.4, 6.6), "Genteng", 24, 16)
    for i, a in enumerate((-0.9, -0.45, 0.0, 0.45)):
        m.ball((0, -15 - 4 * math.cos(a), 23 + 5 * i), (2.4, 5, 8.4), ("Kain_Merah", "Meteran", "Sandal_Hijau", "Sandal_Biru")[i], 18, 11)
    for y, z, r in ((9, 45.6, 2.7), (13, 47.2, 3.3), (17, 45, 2.5)):
        m.ball((0, y, z), (1.5, r, r * 1.2), "Kain_Merah", 14, 10)
    m.lathe([(2.4, 0), (1.5, 3), (0, 5.4)], "Meteran", 14, (0, 18.2, 38), 1)
    m.ball((0, 18.4, 32.6), (1.6, 1.8, 3.2), "Kain_Merah", 12, 8)
    for s in (-1, 1):
        m.ball((s * 5.1, 16, 40), (1.3, 1.6, 1.8), "Putih", 14, 9)
        m.ball((s * 5.8, 16.7, 40), (0.8, 1.0, 1.1), "Hitam", 12, 8)
        m.ball((s * 11.8, -1, 18), (2.2, 10, 7.4), "Meteran", 20, 12)
        for k in range(3):
            m.ball((s * 13.4, -6 + k * 5, 17 - k), (1.0, 2.2, 3.4), "Kain_Merah", 12, 8)
        m.tube([(s * 6.4 * math.cos(a), 9.4 + 7.6 * math.sin(a), 24) for a in circle(9, 0.2, 1.5)], 0.9, "Putih", 7)
    m.box((-0.9, -4.4, 29.2), (0.9, 4.4, 30.6), "Hitam")
    return m.build(0)


def tangga_tali():
    """Tangga tali. Titik nol di langit-langit."""
    m = Model("SM_TanggaTali")
    for s in (-1, 1):
        m.tube([(s * 17, 0, 6), (s * 17.4, 0, -146), (s * 17, 0, -292)], 2.2, "Rotan", 12)
    for i in range(10):
        z = -26 - i * 28.5
        m.tint = rng.random()
        m.box((-21, -3.6, z - 2.2), (21, 3.6, z + 2.2), "Kayu")
        for s in (-1, 1):
            m.ball((s * 17.2, 0, z - 3.2), (3.5, 3.5, 2.8), "Rotan", 14, 9)
    return m.build(0.5)


def pintu_loteng():
    """Lubang loteng dilihat dari ruang bawah. Titik nol di langit-langit."""
    m = Model("SM_PintuLoteng")
    m.quad((0, 0, -0.6), (32, 0, 0), (0, 32, 0), (0, 0, -1), "Hitam")
    for a, b in (((-40, -40), (40, -32)), ((-40, 32), (40, 40)), ((-40, -32), (-32, 32)), ((32, -32), (40, 32))):
        m.box((*a, -6), (*b, 0), "Kayu")
    return m.build(0.5)


def gembok():
    """Gembok pintu kebun dilihat dari jendela loteng: setinggi dua meter. Lubang kuncinya menghadap X-."""
    m = Model("SM_Gembok")
    m.blob((0, 0, 0), (34, 82, 74), "Logam", 5.0, 40, 22, 0.02)
    for y in (-66, 66):
        for z in (-58, 58):
            m.ball((-32, y, z), (5, 7, 7), "Besi", 16, 10)
    m.tube([(0, 52 * math.cos(a), 66 + 84 * math.sin(a)) for a in circle(33, 0, math.pi)], 12.5, "Besi", 20)
    m.lathe([(22, -36), (22, -40), (27, -38), (27, -34)], "Besi", 36, (0, 0, 8), 0)
    m.ball((-33.4, 0, 14), (3, 10, 10), "Hitam", 22, 14)
    m.prism([(-5, 12), (5, 12), (8, -22), (-8, -22)], 0, -36.4, -32, "Hitam")
    return m.build(0)


def kunci_kebun():
    """Kunci besi tua pintu kebun, dengan gantungan kain merah. Dibuat besar supaya terlihat sambil lari."""
    m = Model("SM_KunciKebun")
    m.tube([(0, 8.5 * math.cos(a), 21 + 8.5 * math.sin(a)) for a in circle(33)], 2.0, "Logam", 14)
    m.tube([(0, 0, 13), (0, 0, -20)], 2.0, "Logam", 16)
    for z, r in ((12.0, 3.4), (9.0, 2.9)):
        m.tube([(0, 0, z - 0.9), (0, 0, z + 0.9)], r, "Logam", 18)
    for z, wide in ((-18.0, 8.5), (-13.2, 6.2), (-9.6, 8.5)):
        m.box((-1.3, 0.5, z - 1.3), (1.3, wide, z + 1.3), "Logam")
    m.tube([(0, -7.5, 27), (0.5, -11, 24), (0.8, -13, 18)], 0.7, "Rotan", 8)
    m.prism([(-15.5, 18), (-10.5, 18), (-9.6, 3), (-13, 6), (-16.6, 3)], 0, -0.6, 0.6, "Bunga_Merah")
    return m.build(0.4)


GROUPS = {
    "kebun": (rangka_ayun, ayunan, sumur, engkol_sumur, timba, sepeda, roda, engkol, kandang, ayam, orangan, bedeng, pagar_pintu, pintu_kebun, kamera_tua, kunci_kebun),
    "tangga": (tangga_tali,),
    "loteng": (loteng, kulit_loteng, loteng_isi, kotak_foto, gambar_krayon, perahu_kertas, helm, celengan, tangga_tali, pintu_loteng, gembok),
}
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    made = [f() for f in GROUPS[which]]
    if which == "kebun":
        x = 0
        for obj in made:
            wide = max(obj.dimensions.x, 0.6)
            obj.location = (x + wide / 2, 0, 2.4 if obj.name == "SM_Ayunan" else 0)
            x += wide + 0.5
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_kebun.png"), [], (x * 50, x * 74, 420), (x * 50, 0, 90), 40, (2000, 620))
    else:
        for obj in made:
            if obj.name == "SM_Kulit_Loteng":
                obj.hide_render = True
        place = {"SM_KotakFoto": (-8.4, 3.2, 0), "SM_GambarKrayon": (-3.1, 4.2, 0), "SM_PerahuKertas": (-0.2, 4.3, 0.26), "SM_Helm": (2.96, 4.76, 0.49), "SM_Celengan": (8.18, 4.5, 1.35),
                 "SM_TanggaTali": (-6.2, -2, 3.2), "SM_PintuLoteng": (-6.2, -3, 3.3), "SM_Gembok": (11.2, 0, 2.3)}
        for obj in made:
            obj.location = place.get(obj.name, (0, 0, 0))
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_loteng.png"), [], (0, 1700, 420), (0, -100, 190), 30, (2000, 900))
    print("SELESAI")
