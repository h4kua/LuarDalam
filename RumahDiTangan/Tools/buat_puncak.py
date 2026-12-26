"""Membuat puncak bukit: pohon oranye Kakek dengan lampion baikan, bangku, umbul-umbul, dan tiang lampion di sepanjang jalan.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_puncak.py -- semua|nama,nama
Letaknya di hill() dan summit() di Tools/unreal/level.py. Lampionnya digantung oleh RdtHill.cpp.
"""
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
from bentuk import Model, export, make_object
from buat_halaman import foliage, height, kisi

rng = np.random.default_rng(88)
TAU = 2 * math.pi


def tinggi():
    """Tinggi lereng atas untuk level.py. Dibaca dari kisi yang sama dengan SM_Tanah, karena di sana segitiganya lebar-lebar."""
    xs, ys = kisi()
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    z = height(gx, gy)
    x, y = np.arange(5000, 10001, 100.0), np.arange(-3000, 3001, 100.0)
    across = np.array([[np.interp(b, ys, row) for b in y] for row in z])
    table = np.array([np.interp(x, xs, column) for column in across.T]).T
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "puncak.json"), "w") as file:
        json.dump(np.round(table, 1).tolist(), file)
    print("TINGGI puncak", table[34, 30])


def batang(m):
    """Batang tua yang gemuk: akar menjalar, lima dahan besar melebar seperti payung."""
    m.tube([(0, 0, -60), (4, -4, 60), (-14, 6, 190), (10, 0, 330), (0, 8, 470), (6, 0, 620)], [104, 80, 66, 60, 54, 34], "Kulit_Kayu", 22)
    for k in range(9):
        a = TAU * k / 9 + rng.uniform(-0.15, 0.15)
        d, side = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0)) * rng.uniform(-30, 30)
        m.tube([d * 46 + (0, 0, 88), d * 98 + side * 0.3 + (0, 0, 28), d * 168 + side + (0, 0, 2), d * 250 + side * 2 + (0, 0, -34)], [36, 29, 19, 6], "Kulit_Kayu", 11)
    for k, (turn, far, up, root) in enumerate(((0.35, 430, 700, 380), (1.55, 400, 780, 430), (2.75, 440, 690, 370), (4.0, 420, 760, 420), (5.2, 410, 720, 400))):
        d = np.array((math.cos(turn), math.sin(turn), 0))
        s = np.array((-math.sin(turn), math.cos(turn), 0)) * 34 * (1 if k % 2 else -1)
        m.tube([d * 18 + (0, 0, root), d * far * 0.34 + s + (0, 0, root + (up - root) * 0.42), d * far * 0.7 - s * 0.4 + (0, 0, root + (up - root) * 0.74), d * far + (0, 0, up)], [36, 27, 19, 8], "Kulit_Kayu", 12)
    # Hati yang diukir Kakek, menghadap jalan.
    heart = [(-83.5, 17 * math.sin(t) ** 3, 168 + 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t)) for t in np.linspace(0, TAU, 30)]
    m.tube(heart, 1.8, "Kayu_Muda", 7)


def pohon():
    foliage("SM_PohonLampion", [((0, 0, 860), (400, 390, 270)), ((370, 130, 790), (300, 290, 215)), ((-60, 390, 830), (300, 290, 220)), ((-390, 90, 780), (300, 280, 205)), ((-250, -330, 820), (290, 280, 215)),
                                ((230, -350, 800), (290, 270, 205)), ((60, 40, 1120), (300, 290, 230)), ((-160, 60, 1010), (260, 250, 200))], 58, 15000, ("Daun_Jingga",), batang)


def lampion():
    """Lampion kertas. Titik asal di pangkal talinya, jadi bisa berayun dari sana."""
    m = Model("SM_Lampion")
    m.tube([(0, 0, 0), (0, 0, -60)], 0.9, "Rafia", 6)
    m.lathe([(9, -64), (10, -61), (9, -57), (0, -57)], "Kayu", 18)
    m.lathe([(9, -111), (17, -107), (23, -100), (25.5, -91), (25.5, -83), (23, -74), (17, -67), (9, -63)], "Lampion_Nyala", 24)
    for z, r in ((-70, 20.6), (-78, 24.9), (-87, 26.2), (-96, 24.9), (-104, 20.6)):
        m.tube([(r * math.cos(a), r * math.sin(a), z) for a in np.linspace(0, TAU, 25)], 0.55, "Kayu", 5)
    m.lathe([(0, -117), (9, -117), (10, -113), (9, -110)], "Kayu", 18)
    m.tube([(0, 0, -117), (0, 0, -126)], 0.8, "Kain_Merah", 6)
    m.ball((0, 0, -128), (3, 3, 3), "Kain_Merah", 12, 8)
    for k in range(7):
        a = TAU * k / 7
        m.tube([(1.6 * math.cos(a), 1.6 * math.sin(a), -130), (3.2 * math.cos(a), 3.2 * math.sin(a), -147)], [0.7, 0.35], "Kain_Merah", 5)
    m.build(0.0)


def tiang():
    """Tiang kayu berlengan di tepi jalan. Lampionnya digantung di (46, 0, 206)."""
    m = Model("SM_TiangLampion")
    m.tube([(0, 0, -40), (2, 1, 80), (-2, 0, 170), (0, 0, 232)], [6.5, 5.6, 5.0, 4.4], "Kulit_Kayu", 10)
    m.tube([(0, 0, 214), (24, 0, 219), (50, 0, 212)], [3.4, 2.8, 2.0], "Kulit_Kayu", 9)
    m.tube([(0, 0, 178), (14, 0, 200), (30, 0, 216)], [2.4, 2.0, 1.6], "Kulit_Kayu", 8)
    m.tube([(46, 0, 213), (46, 0, 206)], 0.8, "Rafia", 6)
    for z in (207, 211, 215):
        m.tube([(5.2 * math.cos(a), 5.2 * math.sin(a), z) for a in np.linspace(0, TAU, 14)], 0.9, "Rafia", 5)
    for k in range(4):
        a = TAU * k / 4 + 0.5
        m.blob((13 * math.cos(a), 13 * math.sin(a), 2), (10, 8, 7), "Batu", 3.0, 10, 6, 0.15)
    m.hull((-6, -6, 0), (6, 6, 230))
    m.build(0.3)


def bangku():
    """Bangku kayu bikinan Kakek, cukup untuk dua orang, dengan dua bantal. Menghadap X-."""
    m = Model("SM_BangkuKakek")
    for i in range(3):
        m.tint = rng.random()
        m.box((-24 + i * 15, -78, 42), (-11 + i * 15, 78, 46.5), "Kayu_Muda")
    for i in range(3):
        m.tint = rng.random()
        m.box((24 + i * 2.4, -78, 56 + i * 15), (28 + i * 2.4, 78, 68 + i * 15), "Kayu_Muda")
    for y in (-66, 66):
        m.box((-22, y - 5, -14), (-14, y + 5, 42), "Kayu")
        m.beam((18, y, -14), (33, y, 104), 9, 7, "Kayu", (0, 1, 0))
        m.box((-22, y - 4, 34), (22, y + 4, 42), "Kayu")
    for y, mat, turn in ((-36, "Kain_Biru", 8), (36, "Kain_Emas", -11)):
        m.blob((-2, y, 52), (19, 21, 7), mat, 3.4, 18, 9)
        m.box((-3, y - 1.5, 57), (0, y + 1.5, 59.5), "Kain_Merah", turn=(2, turn))
    m.hull((-24, -78, 0), (30, 78, 46))
    m.build(0.7)


def umbul():
    """Tali berbendera kain perca sepanjang 6 meter di sumbu X, melengkung ke bawah di tengah."""
    m = Model("SM_Umbul")
    line = lambda x: -46 * (1 - (x / 300) ** 2)
    m.tube([(x, 0, line(x)) for x in np.linspace(-300, 300, 25)], 1.0, "Rafia", 6)
    mats = ("Kain_Merah", "Kain_Emas", "Kain_Biru", "Kain_Putih", "Kain_Hijau")
    for i, x in enumerate(np.linspace(-270, 270, 13)):
        rows = []
        for k in range(6):
            t = k / 5
            half = 17 * (1 - t) + 0.4
            rows.append([(x + u * half, 5 * t * math.sin(2.4 * t + i), line(x + u * half * (1 - t)) - 1 - 40 * t) for u in (-1, -0.33, 0.33, 1)])
        m.sheet(rows, mats[i % 5])
    m.build(0.0)


def daun():
    """Selembar daun jingga, sama bentuknya dengan daun di pohonnya."""
    pts = [(-14, 0, 0), (-2, 7.5, 1.2), (-2, 0, 2.4), (-2, -7.5, 1.2), (14, 0, -1.5)]
    faces = [(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3)]
    tex = [(0.5, 0), (1, 0.42), (0.5, 0.42), (0, 0.42), (0.5, 1)]
    export(make_object("SM_DaunJingga", pts, faces, ["Daun_Jingga"] * 4, [(tex[i][0] * 0.25, tex[i][1] * 0.5) for f in faces for i in f], [(0, 0.75)] * 12))


def kupu():
    """Satu sayap kupu-kupu, dari badan ke arah Y+. Sayap satunya cerminnya."""
    m = Model("SM_SayapKupu")
    outline = [(5.5, 0), (9, 5), (8.5, 10), (4, 11.5), (0.5, 8), (-2, 9.5), (-6.5, 8), (-7.5, 4), (-4, 0)]
    m.sheet([[(x * k, y * k, 0) for x, y in outline] for k in (1.0, 0.55, 0.05)], "Bunga_Kuning")
    m.build(0.0)


def burung():
    """Sayap burung kecil untuk kawanan di langit, dari badan ke arah Y+, menghadap X+."""
    m = Model("SM_SayapBurung")
    m.sheet([[(12, 0, 0), (7, 0, 1.5), (-9, 0, 0)], [(14, 14, 3), (8, 14, 4), (-3, 14, 3)], [(7, 31, 1), (4, 31, 1.4), (1, 31, 1)]], "Hitam")
    m.build(0.0)


MADE = (tinggi, pohon, lampion, tiang, bangku, umbul, daun, kupu, burung)
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    x = 0
    for f in MADE:
        if which == "semua" or f.__name__ in which.split(","):
            f()
    for obj in list(bentuk.bpy.context.scene.objects):
        wide, lift = max(obj.dimensions.x, 0.5), {"SM_Lampion": 2.2, "SM_Umbul": 2.6, "SM_DaunJingga": 0.4, "SM_SayapKupu": 0.6, "SM_SayapBurung": 0.8}.get(obj.name, 0)
        obj.location = (x + wide / 2, 0, lift)
        x += wide + 0.5
    bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_puncak.png"), [], (x * 50, x * 75, x * 22), (x * 50, 0, 330), 40, (2000, 1100))
    print("SELESAI")
