"""Tiga warga yang bisa bereaksi: Bu Minah, Ucup, dan Pak Darto.

Badannya dibuat terpisah per sendi supaya di permainan mereka menoleh, berkedip, bicara, menunjuk, dan kaget. Semua ukuran cm, menghadap X+,
telapak kaki di z = 0. Letak sendi harus sama dengan RdtFolk.cpp.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_warga.py -- semua|model|lihat|potret [minah,ucup,darto]
Hasil: model/SM_<Nama><Bagian>.fbx dan tekstur/mentah/potret_<nama>_<n>.png untuk buat_ui.py.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import potret
from bentuk import Model

NECK = np.array((0.0, 0.0, 106.0))
EYES = np.array((27.0, 0.0, 135.5))
MOUTH = np.array((27.4, 0.0, 119.5))
BROW = np.array((26.8, 10.5, 146.0))
SHOULDER = np.array((1.0, 25.0, 95.0))
NAMES = {"minah": "Minah", "ucup": "Ucup", "darto": "Darto"}


def shifted(obj, pivot):
    for v in obj.data.vertices:
        v.co.x, v.co.y, v.co.z = v.co.x - pivot[0] / 100, v.co.y - pivot[1] / 100, v.co.z - pivot[2] / 100
    return obj


def badan(who):
    m = Model(f"SM_{NAMES[who]}Badan")
    cloth, skirt = {"minah": ("Kain_Hijau", "Batik"), "ucup": ("Kain_Merah", "Celana"), "darto": ("Kain_Biru", "Sarung_Tua")}[who]
    for s in (-1, 1):
        m.blob((5, s * 11, 5), (13, 8, 5.5), {"minah": "Sandal_Hijau", "ucup": "Sandal_Biru", "darto": "Kayu"}[who], 2.6, 14, 8)
        if who == "ucup":
            m.lathe([(8, 8), (9, 34)], "Kulit", 16, (0, s * 11, 0))
            m.lathe([(13.5, 26), (14, 30), (15, 50)], skirt, 18, (0, s * 11, 0))
    if who == "ucup":
        m.lathe([(27, 46), (30, 52), (31, 58)], skirt, 24)
    else:
        m.lathe([(0, 8), (25, 8), (30, 28), (30, 56)], skirt, 26)
    belly = 5.0 if who == "darto" else 0.0
    m.lathe([(31 + belly * 0.5, 50), (31.5 + belly, 66), (26 + belly * 0.4, 94), (14, 106), (0, 109)], cloth, 28)
    if who == "minah":
        # Celemek bersaku dan serbet di bahu kiri.
        m.sheet([[(29.5 + 3.0 * math.cos(y / 16), y, z) for y in np.linspace(-17, 17, 9)] for z in (84, 66, 48, 30)], "Kain_Putih")
        m.sheet([[(33.4 + 1.6 * math.cos(y / 8), y, z) for y in np.linspace(-9, 9, 7)] for z in (56, 45)], "Kain_Merah")
        m.tube([(22, -17, 80), (16, -20, 94), (4, -21, 103), (-10, -19, 97), (-20, -17, 82)], [4.2, 4.4, 4.0, 4.4, 4.0], "Kain_Emas", 10)
    if who == "ucup":
        # Kaus kebesaran bergaris satu.
        m.lathe([(31.9, 70), (31.4, 75), (30.2, 80)], "Kain_Emas", 28)
    if who == "darto":
        # Sarung kotak-kotak diselempangkan dari bahu kanan ke pinggang kiri.
        ring = [(27.5 * math.cos(a) * (1.12 if math.cos(a) > 0 else 1.0), 29.5 * math.sin(a), 78 + 22 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 25)]
        m.tube([(x * 1.06, y * 1.04, z) for x, y, z in ring], 6.0, "Sarung_Muda", 10)
        for k in range(3):
            m.ball((36.2 - k * 0.6, 0, 88 - k * 12) if k else (31.5, 4, 94), (1.3, 1.6, 1.6), "Kain_Putih", 10, 7)
    m.build(0)


def kepala(who):
    m = Model(f"SM_{NAMES[who]}Kepala")
    m.lathe([(11, 100), (10.5, 112)], "Kulit", 18)
    m.ball((0, 0, 132), (30, 29, 28), "Kulit", 32, 20)
    for s in (-1, 1):
        m.ball((24.6, s * 17.5, 125.5), (3.0, 4.8, 3.4), "Hidung", 14, 9)
        m.ball((-2, s * 28.6, 131), (5, 3.4, 6.4), "Kulit", 12, 8)
    nose = {"minah": (4.6, 5.0, 4.0), "ucup": (3.8, 4.4, 3.6), "darto": (6.4, 6.8, 5.8)}[who]
    m.ball((30, 0, 129), nose, "Hidung", 16, 10)
    if who == "minah":
        m.ball((-7, 0, 139), (30, 31, 27), "Rambut", 28, 16)
        m.ball((-33, 0, 141), (12, 14, 12), "Rambut", 18, 12)
        m.tube([(-34, -18, 146), (-37, 18, 140)], 1.1, "Logam", 8)
        m.ball((-37, 20, 139.6), (2.4, 2.4, 2.4), "Kain_Merah", 10, 7)
        for s in (-1, 1):
            m.ball((0.5, s * 31.4, 122.6), (1.7, 1.5, 2.4), "Kain_Emas", 10, 7)
        m.ball((26.6, -11.5, 118.6), (1.0, 1.1, 1.1), "Hitam", 8, 6)
    if who == "ucup":
        m.ball((-6, 0, 138), (31, 31, 26), "Rambut", 28, 16)
        # Topi terbalik dan plester di pipi.
        m.lathe([(31.5, 146), (31, 153), (22, 163), (8, 167.6), (0, 168)], "Kain_Biru", 28)
        m.blob((-34, 0, 147), (13, 17, 2.2), "Kain_Biru", 2.4, 18, 8)
        m.ball((0, 0, 168), (2.4, 2.4, 2), "Kain_Emas", 10, 7)
        m.box((25.4, 14.5, 121.2), (26.8, 22, 124.0), "Lakban", turn=(0, 28))
    if who == "darto":
        # Peci, rambut pinggir yang memutih, dan kumis setebal sikat.
        m.lathe([(29.6, 145), (28.4, 166), (26.5, 168), (0, 168.6)], "Hitam", 30)
        for s in (-1, 1):
            m.ball((-8, s * 22, 137), (15, 8, 11), "Bulu_Putih", 16, 10)
            m.tube([(31.0, s * 0.8, 124.2), (31.6, s * 6, 123.8), (29.4, s * 11.5, 121.4), (26.4, s * 15.6, 121.8)], [2.9, 3.5, 2.7, 0.7], "Bulu_Putih", 10)
        m.ball((-10, 0, 136), (22.5, 27, 13), "Bulu_Putih", 22, 14)
    shifted(m.build(0, save=False), NECK)
    return bpy.data.objects[f"SM_{NAMES[who]}Kepala"]


def mata():
    """Kedua mata. Berkedip dan membelalak dengan mengubah tingginya, jadi titik asalnya di tengahnya."""
    m = Model("SM_WargaMata")
    for s in (-1, 1):
        m.ball((27.4, s * 10.5, 135.5), (3.0, 3.7, 5.4), "Hitam", 16, 11)
        m.ball((29.9, s * 10.5 - 1.0, 137.8), (0.9, 1.1, 1.5), "Putih", 9, 7)
    return shifted(m.build(0, save=False), EYES)


def alis(who):
    m = Model(f"SM_{NAMES[who]}Alis")
    thick = {"minah": 1.1, "ucup": 1.3, "darto": 2.3}[who]
    m.tube([(1.0, -5.0, -0.4), (1.2, 0, 1.2), (-1.0, 5.0, 0.0)], [thick * 0.8, thick, thick * 0.5], "Bulu_Putih" if who == "darto" else "Rambut", 9)
    return m.build(0, save=False)


def mulut():
    m = Model("SM_WargaMulut")
    m.tube([(28.6 - 0.02 * (7 * math.sin(a)) ** 2, 7 * math.sin(a), 122.4 - 3.6 * math.cos(a)) for a in np.linspace(-1.15, 1.15, 11)], 1.0, "Hitam", 8)
    return shifted(m.build(0, save=False), MOUTH)


def mulut_buka(who):
    m = Model(f"SM_{NAMES[who]}MulutBuka")
    m.ball((26.9, 0, 119.4), (2.6, 7.0, 5.6), "Hitam", 20, 14)
    m.ball((27.9, 0, 116.6), (2.0, 4.6, 2.6), "Hidung", 14, 9)
    if who == "ucup":
        # Gigi depannya tinggal satu.
        m.box((28.4, -3.6, 122.0), (29.6, -0.4, 124.6), "Putih")
    else:
        m.box((28.2, -3.9, 122.6), (29.3, 3.9, 124.4), "Putih")
    return shifted(m.build(0, save=False), MOUTH)


def lengan(who, side):
    """side 1 kanan, -1 kiri. Titik asal di bahu, tangannya menggantung ke bawah."""
    cloth = {"minah": "Kain_Hijau", "ucup": "Kain_Merah", "darto": "Kain_Biru"}[who]
    m = Model(f"SM_{NAMES[who]}Lengan{'Kanan' if side > 0 else 'Kiri'}")
    m.ball((0, 0, 0), (8.6, 8.6, 8.6), cloth, 16, 10)
    if who == "ucup":
        m.tube([(0, 0, 0), (1.5, side * 3, -11)], [8.4, 8.8], cloth, 14)
        m.tube([(1.5, side * 3, -9), (4, side * 5, -28)], [5.6, 5.0], "Kulit", 12)
    else:
        m.tube([(0, 0, 0), (2, side * 4, -14), (4, side * 5, -26)], [8, 7.2, 6.8], cloth, 14)
    hand = np.array((5, side * 5.4, -33.0))
    m.ball(hand, (6.6, 5.2, 7.2), "Kulit", 16, 10)
    m.tube([hand + (4, 0, 3), hand + (8.6, -side * 1.5, 0.5)], [2.5, 2.1], "Kulit", 9)
    for y in (-2.9, 0, 2.9):
        m.tube([hand + (0.5, y, -4), hand + (1.5, y * 1.15, -9.4)], [2.5, 2.1], "Kulit", 9)
    if who == "minah" and side > 0:
        m.tube([(9, 5.4, -30), (13, 5.6, -46), (17, 5.8, -60)], 1.3, "Kayu", 9)
        m.ball((19, 5.8, -66), (3, 6, 7.4), "Kayu_Muda", 14, 9)
    if who == "ucup" and side < 0:
        # Gulungan benang layangan.
        at = (12, -5.4, -36)
        m.lathe([(0, -7), (7, -7), (7, -5), (3.6, -4), (3.6, 4), (7, 5), (7, 7), (0, 7)], "Kayu_Muda", 18, at, 1)
        m.lathe([(5.6, -4), (6, 0), (5.6, 4)], "Kain_Putih", 18, at, 1)
    if who == "darto" and side > 0:
        # Senter kuningan yang tidak pernah jauh dari tangannya.
        m.lathe([(0, 0), (3.2, 0), (3.2, 17), (5.6, 21), (5.6, 25)], "Logam", 16, (6, 5.4, -35), 0)
        m.ball((31, 5.4, -35), (0.8, 4.8, 4.8), "Jendela_Senja", 14, 9)
    return m.build(0, save=False)


def put(obj, at, turn=(0, 0, 0), size=(1, 1, 1)):
    from mathutils import Euler, Matrix, Vector
    obj.matrix_world = Matrix.Translation(Vector(at) / 100) @ Euler([math.radians(t) for t in turn]).to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1))


# Naik turunnya alis, miringnya, tinggi mata, dan apakah mulutnya cemberut. Sama dengan Face di RdtFolk.cpp.
FACE = {"biasa": (0, 0, 1.0, False), "marah": (-2.6, -17, 0.86, True), "kaget": (4.6, 6, 1.26, False), "senang": (1.8, 7, 0.8, False), "sedih": (0.4, 16, 0.86, True)}


def whole(who, mood="biasa", talking=False, blink=False, pose=(8, -8)):
    badan(who)
    up, tilt, wide, frown = FACE[mood]
    put(kepala(who), NECK)
    put(mata(), EYES, size=(1, 1, 0.09 if blink else wide))
    for s in (-1, 1):
        put(alis(who), BROW * (1, s, 1) + (0, 0, up), (s * -tilt, 0, 0), (1, s, 1))
    if talking or mood == "kaget":
        size = {"kaget": (1, 0.72, 1.25 if talking else 0.8), "marah": (1, 1.05, 0.95), "sedih": (1, 0.75, 0.6)}.get(mood, (1, 1, 0.85))
        put(mulut_buka(who), MOUTH, size=size)
    else:
        put(mulut(), MOUTH, (180 if frown else 0, 0, 0))
    put(lengan(who, 1), SHOULDER, (pose[0], 0, 0))
    put(lengan(who, -1), SHOULDER * (1, -1, 1), (pose[1], 0, 0))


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
    potret.light("Utama", (2.2, -1.1, 2.5), (0.1, 0, 1.3), 62, 0.8, (1.0, 0.88, 0.7))
    potret.light("Tepi", (-1.5, 1.2, 2.2), (0.1, 0, 1.3), 52, 0.5, (1.0, 0.72, 0.42))
    potret.light("Isi", (1.7, 1.6, 1.3), (0.1, 0, 1.3), 20, 1.2, (0.7, 0.8, 1.0))
    scene.render.resolution_x = scene.render.resolution_y = size
    return scene


def portraits(who):
    moods = potret.MOODS
    shots = [(mood, talk, False) for mood in moods for talk in (False, True)] + [(mood, False, True) for mood in moods]
    shots += [("sedih", False, False), ("sedih", True, False), ("sedih", False, True)]
    for index, shot in enumerate(shots):
        bentuk.reset()
        whole(who, *shot)
        scene = scene_up(384)
        potret.camera((250, 92, 150), (0, 0, 126), 74)
        scene.render.filepath = os.path.join(potret.RAW, f"potret_{who}_{index:02d}.png")
        bpy.ops.render.render(write_still=True)


def look(who):
    for index, (where, shot) in enumerate((((300, 170, 130), ("biasa", False)), ((280, -190, 140), ("kaget", True)), ((-260, 190, 160), ("biasa", False)), ((330, 0, 120), ("senang", True)))):
        bentuk.reset()
        whole(who, *shot, pose=((8, -8), (150, -150), (8, -8), (100, -20))[index])
        scene = scene_up(500)
        scene.render.film_transparent = False
        potret.camera(where, (0, 0, 88), 50)
        scene.render.filepath = os.path.join(bentuk.OUT, f"pratinjau_warga_{who}_{index}.png")
        bpy.ops.render.render(write_still=True)


def models(who):
    def save(obj):
        bentuk.export(obj)
        bentuk.reset()
    bentuk.reset()
    badan(who)
    bentuk.reset()
    save(kepala(who))
    save(alis(who))
    save(mulut_buka(who))
    save(lengan(who, 1))
    save(lengan(who, -1))
    if who == "minah":
        save(mata())
        save(mulut())


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["semua"]
    for person in (args[1].split(",") if len(args) > 1 else NAMES):
        for name, run in (("model", models), ("lihat", look), ("potret", portraits)):
            if args[0] in (name, "semua"):
                run(person)
    print("SELESAI")
