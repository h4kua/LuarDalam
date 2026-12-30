"""Membuat Damar, Kirana, dan Oyen sebagai bentuk lembut, pas dengan kerangka manekin Unreal.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_tokoh.py -- damar|kirana|oyen|kucing
Hasilnya jala diam dan daftar bobot tulang (model/bobot_*.bin), yang digabungkan di Unreal oleh unreal/tokoh.py.
Letak tulangnya dari rangka.py: badan kartun, arah tulang tetap sama dengan manekin.
Ruang tokoh: Y+ depan, X+ kiri tokoh, Z atas, dalam cm.
"""
import json
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk as b
import rangka
from bentuk import Model, Soft, ramp

HERE = os.path.dirname(os.path.abspath(__file__))
V = lambda *a: np.array(a, float)
MIRROR = V(-1, 1, 1)


def folds(p, seed, size=1.0):
    """Lipatan kain: gelombang yang saling membelokkan."""
    x, y, z = p[:, 0] / size, p[:, 1] / size, p[:, 2] / size
    a = np.sin(z * 0.62 + 2.1 * np.sin(x * 0.21 + seed) + 1.7 * np.sin(y * 0.27))
    c = np.sin(x * 0.33 - z * 0.41 + 1.5 * np.sin(y * 0.31 + seed * 2))
    return 0.6 * a + 0.4 * c


def skeleton(who):
    return {k: V(*v) for k, v in rangka.kerangka(who).items()}


def sleeves(s, bones, seed, end, size, cuff, beyond=0.0):
    """Lengan baju. end = 0 bahu, 1 siku, 2 pergelangan; beyond = panjang lebihnya melewati tangan."""
    ends = []
    for side in (1, -1):
        m = V(side, 1, 1)
        up, low, hand = (bones[n + "_l"] * m for n in ("upperarm", "lowerarm", "hand"))
        s.capsule(bones["clavicle_l"] * m + V(side * 6, 0, -4), up + V(0, 0, -1.0), size, size, 7)
        d = (low - up if end <= 1 else hand - low)
        d = d / np.linalg.norm(d)
        if end <= 1:
            tip = up + (low - up) * end
            s.capsule(up, tip, size, cuff, 4)
        else:
            tip = hand + d * beyond
            s.capsule(up, low, size, size * 0.95, 5)
            s.capsule(low, hand, size * 0.95, cuff * 1.04, 4)
            s.capsule(hand, tip, cuff * 1.04, cuff * 0.94, 2)
        ends.append((tip, d))
    return ends


def cuffs(s, ends, cuff):
    for tip, d in ends:
        s.capsule(tip + d * 1.6, tip + d * 14, cuff + 6, cuff + 6, 0.0, "sub", flat=True)
        s.capsule(tip - d * 1.9, tip + d * 1.9, cuff, cuff + 0.15, 0.4, flat=True)
        s.capsule(tip - d * 1.2, tip + d * 3.5, cuff - 1.9, cuff - 1.7, 0.2, "sub", flat=True)


def clone(s, d=None):
    out = Soft(s.lo, s.lo + s.voxel * (s.shape - 1), s.voxel)
    if d is not None:
        out.d = d.copy()
    return out


def fridge(p, grow=0.0):
    """Badan Damar: kotak bersudut bulat seperti kulkas, sedikit lebih lebar di bahu."""
    z = p[..., 2]
    r = 12.5
    hx = 26.0 + 2.6 * ramp(55, 100, z)
    q = np.stack([np.abs(p[..., 0]) - (hx - r), np.abs(p[..., 1] - 1.6) - (17.0 - r), np.abs(z - 76.0) - (31.0 - r)], -1)
    return np.linalg.norm(np.maximum(q, 0), axis=-1) + np.minimum(q.max(-1), 0) - r - grow


def raise_shape(s, body, height, shape, front=True):
    """Menebalkan baju di dalam bidang shape(x, z) <= 0, misalnya untuk saku."""
    _, p = s._part(s.lo, s.lo + s.voxel * (s.shape - 1))
    side = p[..., 1] > 3 if front else np.ones(p.shape[:-1], bool)
    s.d = np.where(side, np.minimum(s.d, np.maximum(body - height, shape(p))), s.d).astype(np.float32)


def shorts(bones):
    """Celana pendek gombrong bertali, dengan kantong samping."""
    s = Soft((-38, -24, 14), (38, 30, 62), 0.7)
    s.custom(lambda p: np.maximum(fridge(p, 0.8), p[..., 2] - 58), 1.0)
    s.custom(lambda p: 42.0 - p[..., 2], 7.0, "cut")
    ends = []
    for side in (1, -1):
        m = V(side, 1, 1)
        thigh, calf = bones["thigh_l"] * m, bones["calf_l"] * m
        d = V(side * 0.05, 0, -1.0)
        end = V(calf[0] + side * 0.6, 1.8, 24.5)
        s.capsule(V(end[0] - side * 0.6, 1.8, 46), end, 12.2, 13.2, 5)
        ends.append((end, d))
        pocket = V(side * 27.2, 1.6, 39)
        s.custom(lambda p, c=pocket: np.maximum.reduce([np.abs(p[..., 0] - c[0]) - 2.6, np.abs(p[..., 1] - c[1]) - 6.4, np.abs(p[..., 2] - c[2]) - 6.4]), 1.2)
        s.custom(lambda p, c=pocket: np.maximum.reduce([np.abs(p[..., 0] - c[0]) - 3.4, np.abs(p[..., 1] - c[1]) - 7.0, np.abs(p[..., 2] - c[2] - 5.2) - 2.0]), 0.5)
    s.bend(lambda p: 0.6 * folds(p, 7.0, 0.9) * np.exp(-((p[:, 2] - 40) / 9) ** 2) + 0.25 * folds(p, 2.0, 1.6))
    for end, d in ends:
        s.capsule(end + d * 1.8, end + d * 14, 17, 17, 0.0, "sub", flat=True)
        s.capsule(end - d * 1.4, end + d * 2.0, 13.7, 13.8, 0.5, flat=True)
        s.capsule(end - d * 1.0, end + d * 6, 11.8, 11.8, 0.3, "sub", flat=True)
    # Karet pinggang.
    s.custom(lambda p: np.maximum(fridge(p, 1.7 + 0.35 * np.sin(np.arctan2(p[..., 1], p[..., 0]) * 46)), np.abs(p[..., 2] - 54.6) - 2.0), 0.6)
    s.custom(lambda p: p[..., 2] - 56.4 + 1.6 * ramp(6, 18, p[..., 1]), 0.4, "cut")
    out = [s.object("celana", "Celana")]
    cord = Model("tali_celana")
    for side in (-1, 1):
        a = s.front(side * 1.2, 53.0, 30) + V(0, 0.4, 0)
        cord.tube([a, a + V(side * 2.6, 1.6, 1.0), a + V(side * 4.2, 1.2, -2.4), a + V(side * 3.6, 0.9, -7.0 - side)], [0.6, 0.6, 0.6, 0.75], "Putih", 8)
    cord.ball(s.front(0, 53.0, 30) + V(0, 0.7, 0), (1.3, 0.9, 1.0), "Putih", 12, 8)
    out.append(cord.build(bevel=0, save=False))
    return out


def bare_legs(bones, f=1.32):
    """Betis tambun, kaki berjari, dan sandal jepit kebesaran. Pasangannya tertukar: kiri biru, kanan hijau."""
    out = []
    for side in (1, -1):
        m = V(side, 1, 1)
        calf, foot, ball = (bones[n + "_l"] * m for n in ("calf", "foot", "ball"))
        lift = 3.1
        lo, hi = V(min(foot[0], ball[0]) - 13, -18, 1), V(max(foot[0], ball[0]) + 13, 42, 40)
        s = Soft(lo, hi, 0.45)
        # Yang tertutup celana dibuat ramping, supaya lututnya tidak menembus kain saat ditekuk.
        s.capsule(calf + V(0, 0.2, 4), calf + V(0, 0.4, 0), 5.0, 7.4, 0)
        s.capsule(calf + V(0, -0.8, -1), calf + (foot - calf) * 0.55 + V(0, -1.6, 0), 7.4, 7.2, 4)
        s.capsule(calf + (foot - calf) * 0.5 + V(0, -1.0, 0), foot + V(0, -0.8, 1), 7.0, 5.4, 4)
        s.ellipsoid(foot + V(0, -4.4, -1.4), (5.6, 5.8, 5.2), 3)
        s.capsule(foot + V(0, 1, -1.6), V(ball[0], ball[1], lift + 2.8), 5.4, 4.0, 3)
        s.ellipsoid(V(ball[0], ball[1] + 0.6, lift + 2.3), V(5.7, 5.0, 2.6) * f, 2.5)
        # Ibu jari di sisi dalam.
        for r, long, x in ((2.1, 7.6, -3.9), (1.45, 7.6, -0.9), (1.35, 7.0, 1.45), (1.25, 6.2, 3.6), (1.15, 5.0, 5.4)):
            a = V(ball[0] + side * x * 0.9 * f, ball[1] + 2.0 * f, lift + 1.7 * f)
            s.capsule(a, a + V(side * x * 0.10, long - r, -0.3 + r * 0.2) * f, r * f, r * 0.98 * f, 0.7)
        s.custom(lambda p: lift - p[..., 2], 0.4, "cut")
        out.append(s.object("kaki", "Kulit", tint=lambda p, b_=ball: 0.35 * ramp(b_[1] + 3, b_[1] + 8, p[:, 1])))
        color = "Sandal_Biru" if side > 0 else "Sandal_Hijau"
        q = Soft(V(lo[0], lo[1], -1), V(hi[0], hi[1], 14), 0.4)
        outline = clone(q)
        outline.ellipsoid(foot + V(0, -3.0, -foot[2]), (6.0 * f, 8.4 * f, 40), 0)
        outline.ellipsoid(V(ball[0] + side * 0.4, ball[1] + 2.4 * f, 0), (7.4 * f, 9.8 * f, 40), 12)
        _, p = q._part(q.lo, q.lo + q.voxel * (q.shape - 1))
        q.d = np.maximum(outline.d, np.abs(p[..., 2] - 0.85) - 0.85).astype(np.float32)
        top = clone(q)
        top.d = np.maximum(outline.d + 0.15, np.abs(p[..., 2] - 2.45) - 0.85).astype(np.float32)
        out += [q.object("alas", color), top.object("alas_atas", "Putih")]
        strap = Model("tali_sandal")
        post = V(ball[0] - side * 2.2 * f, ball[1] + 4.4 * f, lift)
        for k in (-1, 1):
            end = V(foot[0] + k * 5.4 * f, foot[1] + 4.6 * f, lift - 0.4)
            pts = []
            for t in np.linspace(0, 1, 13):
                q0 = post + (end - post) * t
                z = lift + 13
                while z > lift and s.at(V(q0[0], q0[1], z)) > 0:
                    z -= 0.2
                pts.append(V(q0[0], q0[1], max(z + 0.35, lift + (2.6 if t < 0.05 else 0.3 if t > 0.95 else 0.6))))
            strap.tube(pts, [1.0] + [1.25] * 11 + [1.05], color, 10)
        strap.tube([post + V(0, 0, 4.0), post - V(0, 0, 1.0)], 0.9, color, 10)
        out.append(strap.build(bevel=0, save=False))
    return out


def boots(bones):
    """Sepatu bot karet yang kebesaran, dengan kaus kaki belang menyembul."""
    out = []
    for side in (1, -1):
        m = V(side, 1, 1)
        calf, foot, ball = (bones[n + "_l"] * m for n in ("calf", "foot", "ball"))
        up = V(0, 0, 1.0)
        s = Soft((min(foot[0], ball[0]) - 13, -16, -0.5), (max(foot[0], ball[0]) + 13, 38, 32), 0.5)
        s.capsule(foot + V(0, -0.8, -1), foot + up * 13.5, 8.2, 9.2, 0)
        s.ellipsoid(foot + V(0, -2.6, -2.2), (8.0, 9.0, 7.8), 3)
        s.capsule(foot + V(0, 2, -2.0), V(ball[0], ball[1] + 3.0, 6.4), 7.4, 7.8, 4)
        s.ellipsoid(V(ball[0], ball[1] + 6.0, 6.2), (9.4, 9.6, 7.6), 3)
        s.bend(lambda p, f=foot: 0.7 * np.sin((p[:, 2] - f[2]) * 1.25 + 0.5 * np.sin(p[:, 0])) * np.exp(-((p[:, 2] - f[2] - 4.5) / 3.2) ** 2) * (p[:, 1] < f[1] + 9))
        s.capsule(foot + up * 12.4, foot + up * 15.4, 10.2, 10.2, 0.6, flat=True)
        s.capsule(foot + up * 8, foot + up * 24, 8.0, 8.3, 0.4, "sub", flat=True)
        s.custom(lambda p: 1.8 - p[..., 2], 0.3, "cut")
        out.append(s.object("bot", "Bot"))
        q = Soft((min(foot[0], ball[0]) - 13, -16, -1), (max(foot[0], ball[0]) + 13, 38, 6), 0.45)
        q.capsule(foot + V(0, -2.6, -foot[2] + 1.8), V(ball[0], ball[1] + 5.6, 1.8), 9.6, 10.6, 0)
        _, p = q._part(q.lo, q.lo + q.voxel * (q.shape - 1))
        q.d = np.maximum(q.d, np.abs(p[..., 2] - 1.8) - 1.8).astype(np.float32)
        out.append(q.object("sol", "Putih"))
        k = Soft(foot + V(-13, -13, 4), foot + V(13, 13, 34), 0.5)
        k.capsule(foot + up * 8, foot + up * 24, 7.0, 6.8, 0)
        k.capsule(foot + up * 17.4, foot + up * 20.4, 8.4, 8.4, 0.8)
        k.bend(lambda p, f=foot: 0.18 * np.sin(np.arctan2(p[:, 1] - f[1], p[:, 0] - f[0]) * 26))
        out.append(k.object("kaus_kaki", "Kaus_Kaki", motif=lambda q, f=foot: stripe_uv(q, 0.80, 0.18, 4.0, 32.0, q[..., 2] - f[2], f)))
    return out


def stripe_uv(q, start, room, low, high, height, centre):
    """UV ke gambar T_Garis (buat_motif.py). U = keliling, satu putaran 20 ulangan. V = tinggi, tiap bagian baju punya jalurnya sendiri."""
    around = np.arctan2(q[..., 1] - centre[1], q[..., 0] - centre[0])
    around -= 2 * np.pi * np.round((around - around[:, :1]) / (2 * np.pi))
    return np.stack([around * 10 / np.pi, start + room * np.clip((height - low) / (high - low), 0, 1)], -1)


def leggings(bones):
    s = Soft((-26, -14, 18), (26, 18, 52), 0.7)
    for side in (1, -1):
        m = V(side, 1, 1)
        s.capsule(bones["thigh_l"] * m, bones["calf_l"] * m + V(0, 0, -6), 7.4, 6.4, 4)
    return s.object("celana", "Celana_Kirana")


def arms(bones, start, thick, hand_size=1.0, forearm=1.0):
    """Lengan bawah dan tangan berjari lima. forearm lebih dari satu = lengan bawah sebesar ulekan."""
    out = []
    for side in (1, -1):
        m = V(side, 1, 1)
        g = lambda n: bones[n + "_l"] * m
        up, low, hand = g("upperarm"), g("lowerarm"), g("hand")
        lo = np.minimum.reduce([up + (low - up) * start, low, hand, g("pinky_03"), g("thumb_03"), g("index_03"), g("middle_03")]) - 11
        hi = np.maximum.reduce([up + (low - up) * start, low, hand, g("pinky_03"), g("thumb_03"), g("index_03"), g("middle_03")]) + 11
        s = Soft(lo, hi, 0.42)
        s.capsule(up + (low - up) * start, low, 4.6 * thick, 4.3 * thick, 0)
        s.capsule(low, low + (hand - low) * 0.45, 4.4 * thick, 4.5 * thick * forearm, 2)
        s.capsule(low + (hand - low) * 0.45, hand, 4.4 * thick * forearm, 3.0 * thick, 2)
        h = hand_size
        fingers = {"index": 1.18, "middle": 1.22, "ring": 1.16, "pinky": 1.02}
        for name, r in fingers.items():
            r *= h
            a, c, d = (g(f"{name}_0{i}") for i in (1, 2, 3))
            tip = d + (d - c) * 0.95
            s.capsule(hand + (a - hand) * 0.12, a, 1.75 * h, 1.65 * h, 2.0)
            s.chain([a, c, d, tip], [r * 1.12, r * 1.05, r, r * 0.95], 0.5, 0.3)
        a, c, d = (g(f"thumb_0{i}") for i in (1, 2, 3))
        s.capsule(hand + (a - hand) * 0.3, c, 1.9 * h, 1.6 * h, 2.0)
        s.chain([c, d, d + (d - c) * 0.95], [1.5 * h, 1.35 * h, 1.2 * h], 0.6, 0.3)
        out.append(s.object("tangan", "Kulit", tint=lambda p, h=hand: 0.35 * ramp(6, 11, np.linalg.norm(p - h, axis=1))))
    return out


# Alis: geser, miring (positif = ujung dalam turun), lengkung. Mulut: lebar, lengkung, miring. Buka: jari-jari mulut terbuka dan potongan atasnya.
MOODS = {
    "biasa": dict(alis=(0.0, 0.0, 0.9), mulut=(4.3, 1.35, 0.35), buka=(3.6, 2.1, 1.9)),
    "marah": dict(alis=(-1.7, 1.9, 0.2), mulut=(3.7, -1.35, 0.25), buka=(4.4, 2.9, 1.3)),
    "kaget": dict(alis=(1.7, -0.5, 1.6), mulut=(1.9, -0.25, 0.0), buka=(2.9, 3.5, 4.0)),
    "senang": dict(alis=(1.1, -0.2, 1.5), mulut=(5.4, 2.4, 0.3), buka=(5.2, 3.2, 0.9)),
    "sedih": dict(alis=(0.3, -1.6, 0.5), mulut=(3.0, -1.1, 0.0), buka=(3.0, 1.9, 1.5)),
    # Takut hanya dipakai Damar: matanya membelalak menutupi kelopak malasnya, dan mulutnya bergelombang.
    "takut": dict(alis=(0.7, -0.9, 0.5), mulut=(4.7, -0.7, 0.0), buka=(3.0, 1.9, 1.5), gelombang=0.85),
}


def paws(bones, h):
    """Tangan Kirana di dalam lengan sweternya. Baru terlihat saat lengannya tersingsing."""
    out = []
    for side in (1, -1):
        m = V(side, 1, 1)
        g = lambda n: bones[n + "_l"] * m
        low, hand = g("lowerarm"), g("hand")
        ends = np.array([low + (hand - low) * 0.5, hand] + [g(f"{n}_03") for n in ("index", "middle", "ring", "pinky", "thumb")])
        s = Soft(ends.min(0) - 7, ends.max(0) + 7, 0.34)
        s.capsule(low + (hand - low) * 0.5, hand, 3.7, 3.0, 0)
        for name, r in {"index": 1.14, "middle": 1.18, "ring": 1.12, "pinky": 0.98}.items():
            r *= h
            a, c, d = (g(f"{name}_0{i}") for i in (1, 2, 3))
            s.capsule(hand + (a - hand) * 0.12, a, 1.7 * h, 1.55 * h, 1.4)
            s.chain([a, c, d, d + (d - c) * 0.95], [r * 1.1, r * 1.05, r, r * 0.95], 0.35, 0.2)
        a, c, d = (g(f"thumb_0{i}") for i in (1, 2, 3))
        s.capsule(hand + (a - hand) * 0.3, c, 1.8 * h, 1.5 * h, 1.4)
        s.chain([c, d, d + (d - c) * 0.95], [1.42 * h, 1.3 * h, 1.15 * h], 0.4, 0.2)
        out.append(s.object("tangan", "Kulit"))
    return out


def stare(m, e, r, side):
    """Mata membelalak: bola putih yang lebih besar dari kelopaknya, dengan pupil kecil."""
    look = V(-side * 0.13, 1, 0.02)
    look /= np.linalg.norm(look)
    right = np.cross(look, V(0, 0, 1))
    right /= np.linalg.norm(right)
    up = np.cross(right, look)
    part = m.begin("turned", center=e, size=0)
    m.parts[part]["axis"] = 1
    angles = np.radians([0, 6, 12.5, 24, 38, 52, 64, 78, 86, 100])
    for lo, hi in zip(angles, angles[1:]):
        mid = np.degrees((lo + hi) / 2)
        for i in range(40):
            a0, a1 = (2 * np.pi * (i + j) / 40 for j in (0, 1))
            pt = lambda t, a: tuple(e + r * (np.cos(t) * look + np.sin(t) * (np.cos(a) * right + np.sin(a) * up)))
            m.poly([pt(lo, a0), pt(lo, a1), pt(hi, a1), pt(hi, a0)][::-1], "Melotot_Hitam" if mid < 12.5 or mid > 78 else "Melotot", part)
    m.ball(e + r * V(-side * 0.13, 1, 0) + V(0.75, -0.25, 0.8), (0.45, 0.25, 0.5), "Melotot", 10, 6)


def head(bones, st):
    """Kepala kartun dari gaya st. Mengembalikan pusat kepala, bentuk wajah, daftar obyek, dan muka tiap suasana hati."""
    c = bones["head"] + V(0, 3.0, 12.5)
    eye, eye_r = V(*st["mata"]), V(*st["besar_mata"])
    out = []
    s = Soft(c + V(-24, -22, -30), c + V(24, 26, 24), 0.5)
    for center, r, k in st["tengkorak"]:
        s.ellipsoid(c + V(*center), r, k)
    for side in (-1, 1):
        x, y, z = st["pipi"][0]
        s.ellipsoid(c + V(side * x, y, z), st["pipi"][1], 5)
        w, d, t = st["telinga"]
        if st.get("caplang"):
            # Telinga lebar yang menghadap ke depan, seperti gagang piala.
            turn = np.array([[np.cos(0.5), side * np.sin(0.5), 0], [-side * np.sin(0.5), np.cos(0.5), 0], [0, 0, 1.0]]).T
            e = c + V(side * (14.2 + w * 0.72), -0.5, 0.2)
            s.ellipsoid(e, (w, d, t), 1.6, turn=turn)
            s.ellipsoid(e + V(side * 0.7, d * 0.95, 0.2), (w * 0.66, d * 0.72, t * 0.68), 1.0, "sub", turn=turn)
            s.ellipsoid(e + V(side * -1.2, d * 0.35, -0.6), (w * 0.28, d * 0.5, t * 0.30), 0.8, turn=turn)
        else:
            s.ellipsoid(c + V(side * 16.0, -1.0, -1.2), (w, d, t), 1.2)
            s.ellipsoid(c + V(side * (16.0 + w * 0.85), 0.4, -1.0), (w * 0.66, d * 0.58, t * 0.62), 1.0, "sub")
        s.ellipsoid(c + V(side * eye[0], 15.4, eye[2]), (eye_r[0] * 0.80, 2.2, eye_r[2] * 0.80), 2.2, "sub")
    r = st["hidung"]
    nose = V(0, 16.6 + 0.12 * r, st["tinggi_hidung"])
    s.capsule(c + V(0, 14.6, 0.4), c + nose + V(0, -0.8, 0.6), 0.9 if r > 2 else 0.6, r * 0.72, 2.2)
    s.ellipsoid(c + nose, (r, r * 0.98, r * 0.86), 1.6)
    for side in (-1, 1):
        s.ellipsoid(c + nose + V(side * r * 0.88, -0.9, -0.45), (r * 0.55, r * 0.62, r * 0.48), 1.0)
    # Leher.
    neck = st["leher"]
    s.capsule(bones["neck_01"] + V(0, 0.6, -3), c + V(0, -1.5, -9), neck, neck, 3.0)

    def lid_line(x, side):
        return st["kelopak"] - 0.10 * side * x - 0.035 * x * x
    # Kelopak mata atas: tempurung tipis yang memotong bagian atas bola mata.
    for side in (-1, 1):
        e = c + eye * V(side, 1, 1)

        def lid(p, e=e, side=side):
            a = np.linalg.norm((p - e) / (eye_r + 0.55), axis=-1)
            return np.maximum((a - 1) * eye_r[2], lid_line(p[..., 0] - e[0], side) - (p[..., 2] - e[2]))
        s.custom(lid, 0.5, "add", e - 8, e + 8)
    px, _, pz = st["pipi"][0]
    blush = lambda p: 0.8 * np.maximum(*[np.exp(-(((p[:, 0] - c[0] - side * (px + 1.6)) / 3.8) ** 2 + ((p[:, 2] - c[2] - pz) / 2.8) ** 2)) for side in (-1, 1)]) * (p[:, 1] > c[1] + 4) \
        + 0.45 * np.exp(-(np.linalg.norm(p - c - nose - V(0, 1.2, 0), axis=1) / (r + 0.8)) ** 2) + 0.4 * (np.abs(p[:, 0]) > 16.4)
    out.append(s.object("wajah", "Kulit", tint=blush, keep=0.35))

    m = Model("mata")
    for side in (-1, 1):
        e = c + eye * V(side, 1, 1)
        # Bola mata bercincin. Kutubnya mengarah ke depan.
        look = V(-side * 0.10, 1, -0.03)
        look /= np.linalg.norm(look)
        right = np.cross(look, V(0, 0, 1))
        right /= np.linalg.norm(right)
        up = np.cross(right, look)
        part = m.begin("turned", center=e, size=0)
        m.parts[part]["axis"] = 1
        angles = np.radians([0, 9, 19.5, 26, 33.5, 36.5, 44, 54, 68, 85, 105])
        for lo, hi in zip(angles, angles[1:]):
            mid = np.degrees((lo + hi) / 2)
            for i in range(40):
                low_half = np.sin(2 * np.pi * (i + 0.5) / 40) < -0.25
                mat = "Hitam" if mid < 19 or 33.5 < mid < 36.5 else "Iris_Terang" if mid < 33.5 and low_half else "Iris" if mid < 33.5 else "Mata"
                a0, a1 = (2 * np.pi * (i + j) / 40 for j in (0, 1))
                pt = lambda t, a: tuple(e + eye_r * (np.cos(t) * look + np.sin(t) * (np.cos(a) * right + np.sin(a) * up)))
                m.poly([pt(lo, a0), pt(lo, a1), pt(hi, a1), pt(hi, a0)][::-1], mat, part)
        m.ball(e + eye_r * V(0.0, 1, 0) + V(1.3, -0.42, 1.7), (0.95, 0.4, 1.1), "Kilau", 12, 8)
        m.ball(e + eye_r * V(0, 1, 0) + V(-1.0, -0.22, -1.3), (0.4, 0.25, 0.42), "Kilau", 10, 6)
        # Garis kelopak yang tebal: inilah yang membuat tatapannya terbaca dari jauh.
        big = eye_r + 0.62
        rim, wide = [], big[0] * 0.965
        for t in np.linspace(-1, 1, 17):
            x = wide * t
            z = lid_line(x, side)
            rim.append(e + V(x, big[1] * np.sqrt(max(0.0, 1 - (x / big[0]) ** 2 - (z / big[2]) ** 2)), z))
        rim = rim if side > 0 else rim[::-1]
        m.tube(rim, st["garis_mata"] * np.array([0.35, 0.6, 0.8, 0.9, 1, 1, 1, 1, 1, 1, 1, 1.05, 1.1, 1.15, 1.1, 0.9, 0.5]), "Hitam", 10)
        for k in range(st["bulu_mata"]):
            base = rim[-2 - 2 * k]
            m.tube([base, base + V(side * (1.1 - 0.2 * k), 0.9, 0.7 + 0.25 * k), base + V(side * (2.0 - 0.35 * k), 1.1, 1.9 + 0.35 * k)], [0.42, 0.32, 0.05], "Hitam", 8)
    out.append(m.build(bevel=0, save=False))

    faces = {}
    for mood, f in MOODS.items():
        if mood == "takut" and not st.get("penakut"):
            continue
        m = Model("muka_" + mood)
        lift, slope, arch = f["alis"]
        if st.get("alis_nyambung"):
            # Satu alis untuk dua mata: seluruh perasaannya terbaca dari sini.
            lift, tip = lift * (1.5 if lift < 0 else 1.0), (slope - 0.2) * 2.0
            pts, w = [], []
            for x in np.linspace(-12.4, 12.4, 27):
                t = 2 * abs(x) / 12.4 - 1
                z = st["alis"] + lift + arch * 1.3 * (1 - t * t) + tip * t
                pts.append(s.front(c[0] + x, c[2] + z, c[1] + 28) + V(0, 3.4 if mood == "takut" else 0.5, 0))
                w.append(st["alis_tebal"] * (1.0 - 0.22 * np.exp(-(x / 2.2) ** 2)) * np.sqrt(np.clip(1.03 - (abs(x) / 12.6) ** 6, 0.05, 1)))
            m.tube(pts, w, "Rambut", 12)
        for side in () if st.get("alis_nyambung") else (-1, 1):
            pts = []
            for t in np.linspace(-1, 1, 11):
                x = side * (eye[0] + 0.4 + st["alis_panjang"] * t)
                z = st["alis"] + lift + arch * (1 - t * t) + (slope - 0.55) * t
                # Alis Kirana digambar di depan bingkai kacamatanya, supaya perasaannya selalu terbaca.
                pts.append(V(c[0] + x, c[1] + st["alis_depan"] - 0.012 * x * x, c[2] + z) if "alis_depan" in st else s.front(c[0] + x, c[2] + z, c[1] + 26) + V(0, 0.25, 0))
            w = st["alis_tebal"] * np.array([0.72, 0.95, 1.08, 1.12, 1.1, 1.05, 1.0, 0.9, 0.75, 0.55, 0.28])
            m.tube(pts, w, "Rambut", 10)
        wide, curve, tilt = f["mulut"]
        level = st["mulut"]
        pts = [s.front(c[0] + wide * t + 0.5, c[2] + level + curve * t * t + tilt * t + f.get("gelombang", 0.0) * np.sin(3 * np.pi * t), c[1] + 26) + V(0, 0.02, 0) for t in np.linspace(-1, 1, 33 if "gelombang" in f else 17)]
        m.tube(pts, st["bibir"] * np.sqrt(np.clip(1.08 - np.linspace(-1, 1, len(pts)) ** 2, 0.05, 1)), "Mulut", 10)
        if st["celah_gigi"]:
            # Dua gigi kelinci yang tetap menyembul walau mulutnya tertutup.
            for x in (-1.25, 1.25):
                t = (x - 0.5) / wide
                y = s.front(c[0] + x, c[2] + level + curve * t * t + tilt * t - 1.1, c[1] + 26)[1]
                m.blob((c[0] + x, y + 0.25, c[2] + level + curve * t * t + tilt * t - 1.15), (1.05, 0.55, 1.2), "Gigi_Luar", 4, 14, 8)
        if mood == "takut":
            for side in (-1, 1):
                stare(m, c + eye * V(side, 1, 1) + V(side * 0.55, 1.0, 0.2), eye_r + V(1.45, 1.5, 1.45), side)
        line = m.build(bevel=0, save=False)
        # Mulut terbuka: dimunculkan lewat kode saat bicara.
        a, b_, cut = f["buka"]
        q = Soft(c + V(-9, 4, level - 9), c + V(9, 24, level + 8), 0.35)
        o = s.front(c[0] + 0.3, c[2] + level - 0.2, c[1] + 26)
        q.ellipsoid(o + V(0, -0.5, -0.2), (a, 1.3, b_), 0)
        q.custom(lambda p: p[..., 2] - o[2] - cut - 0.03 * (p[..., 0] - o[0]) ** 2, 0.8, "cut")
        open_ = q.object("mulut_buka", "Mulut_Buka", tint=lambda p, z=o[2]: ramp(z - b_ * 0.35, z - b_ * 0.75, p[:, 2]))
        # Gigi atas menempel di tepi atas mulut. Celah lebih dari nol berarti dua gigi kelinci.
        teeth, gap = Model("gigi"), st["celah_gigi"]
        z = level - 0.2 + min(cut, b_ * 0.62) - (1.35 if gap else 0.95)
        if mood != "kaget":
            for x in ((-0.95 - gap, 0.95 + gap) if gap else (0.0,)):
                y = s.front(c[0] + 0.3 + x, c[2] + z, c[1] + 26)[1]
                teeth.blob((o[0] + x, y + 0.42, c[2] + z), (1.12 if gap else a * 0.62, 0.5, 1.1 if gap else 0.55), "Gigi", 4, 14, 8)
        else:
            teeth.blob((o[0], o[1] - 4, o[2]), (0.1, 0.1, 0.1), "Gigi", 4, 6, 4)
        faces[mood] = [line, open_, teeth.build(bevel=0, save=False)]

    k = Model("kedip")
    for side in (-1, 1):
        e = c + eye * V(side, 1, 1)
        k.ball(e, eye_r + 0.5, "Kedip", 32, 20)
        arc = [e + (eye_r + 0.75) * V(np.sin(a) * 0.93, np.cos(a) * 0.97, -0.22 - 0.10 * np.cos(a)) for a in np.linspace(-1.0, 1.0, 11)]
        k.tube(arc, 0.42, "Kedip_Garis", 8)
    out.append(k.build(bevel=0, save=False))
    return c, s, out, faces


def lock(s, points, width, k=0.8, tip=0.12):
    """Satu ikal rambut: runcing di ujung."""
    points = [np.array(p, float) for p in points]
    fine = []
    for i in range(len(points) - 1):
        a, b_, p0, p3 = points[i], points[i + 1], points[max(i - 1, 0)], points[min(i + 2, len(points) - 1)]
        for t in np.linspace(0, 1, 5, endpoint=False):
            fine.append(0.5 * (2 * a + (b_ - p0) * t + (2 * p0 - 5 * a + 4 * b_ - p3) * t * t + (3 * a - p0 - 3 * b_ + p3) * t ** 3))
    fine.append(points[-1])
    t = np.linspace(0, 1, len(fine))
    s.chain(fine, width * np.clip(0.55 + 1.6 * t, 0, 1) * np.clip((1.03 - t) * 2.0, tip, 1), k, 0.0)


DAMAR = dict(
    tengkorak=[((0, 0, 4.4), (15.6, 15.8, 16.6), 0), ((0, 2.6, -7.8), (15.8, 12.4, 10.6), 10), ((0, 9.0, -14.6), (8.0, 6.0, 4.0), 6)],
    pipi=((9.6, 9.0, -7.0), (5.8, 5.2, 5.0)), telinga=(6.6, 2.6, 8.0), caplang=True, hidung=4.7, tinggi_hidung=-5.4, leher=8.4,
    mata=(7.0, 11.4, 1.0), besar_mata=(5.9, 5.0, 6.7), kelopak=3.0, garis_mata=0.66, bulu_mata=0,
    alis=9.8, penakut=True, alis_nyambung=True, alis_tebal=1.9, mulut=-13.0, bibir=0.62, celah_gigi=0.0)
KIRANA = dict(
    tengkorak=[((0, 0, 2.4), (17.2, 16.4, 15.6), 0), ((0, 3.4, -7.2), (12.6, 11.4, 8.4), 9), ((0, 11.2, -13.0), (3.6, 3.3, 2.5), 5)],
    pipi=((9.8, 8.6, -6.2), (6.4, 5.4, 5.2)), telinga=(2.0, 3.0, 4.0), hidung=1.5, tinggi_hidung=-4.6, leher=5.4,
    mata=(8.5, 10.2, 1.5), besar_mata=(6.7, 5.2, 7.7), kelopak=5.6, garis_mata=0.75, bulu_mata=2,
    alis=11.6, alis_panjang=4.8, alis_tebal=1.35, alis_depan=19.2, mulut=-10.4, bibir=0.46, celah_gigi=0.28)


def damar():
    """Si Kulkas: badan kotak raksasa, kaki super pendek, kaus kekecilan, rambut kempes, dan gelungan batik di kepala."""
    bones = skeleton("damar")
    out = [*shorts(bones), *bare_legs(bones), *arms(bones, 0.3, 1.42, 1.9, 1.14)]
    s = Soft((-58, -26, 48), (58, 34, 116), 0.7)
    s.custom(lambda p: fridge(p, 0.9), 0)
    s.ellipsoid((0, 9.0, 72), (21, 13.5, 17), 9)
    body = s.d.copy()
    ends = sleeves(s, bones, 1.0, 0.62, 10.6, 10.2)
    # Kausnya jatuh sampai menutup karet celana, dan melebar di sana supaya tidak pernah ditembus pinggang atau perutnya.
    s.custom(lambda p: np.maximum(fridge(p, 0.9 + 2.3 * ramp(66, 57, p[..., 2])), p[..., 2] - 68), 2.0)
    hem = lambda p: 52.6 + 1.6 * ramp(4, 19, p[..., 1])
    s.custom(lambda p: hem(p) + 0.4 * np.sin(p[..., 0] * 0.45) - p[..., 2], 0.6, "cut")
    pull = lambda p: np.sin((np.abs(p[:, 0]) * 0.55 - p[:, 2] * 0.5) * 0.9 + 1.2 * np.sin(p[:, 1] * 0.2))
    s.bend(lambda p: 0.30 * folds(p, 1.0, 1.3) + 0.42 * pull(p) * ramp(98, 84, p[:, 2]) * (np.abs(p[:, 0]) < 30) + 0.5 * folds(p, 4.0, 0.8) * ramp(26, 32, np.abs(p[:, 0])))
    base = s.d.copy()
    # Kelim yang tertarik, lalu saku dada di kanan Damar: tempat Kirana mendarat.
    s.d = np.where(np.abs(p_grid(s)[..., 2] - hem(p_grid(s)) - 1.6) < 1.5, np.minimum(s.d, np.maximum(base - 0.5, hem(p_grid(s)) - p_grid(s)[..., 2])), s.d).astype(np.float32)
    raise_shape(s, base, 1.2, lambda p: np.maximum(np.abs(p[..., 0] + 13.0) - 5.8, np.abs(p[..., 2] - 86.0) - 5.8 + 0.12 * np.abs(p[..., 0] + 13.0)))
    raise_shape(s, base, 1.8, lambda p: np.maximum(np.abs(p[..., 0] + 13.0) - 6.2, np.abs(p[..., 2] - 90.8) - 1.1))
    cuffs(s, ends, 10.9)
    # Jarak ke tepi kelim, bukan ya atau tidak: bahannya yang menajamkan, jadi tepinya rapi walau jalanya hemat.
    trim = lambda q: 0.5 + np.maximum.reduce([3.2 - (q[:, 2] - hem(q))] + [np.where(np.linalg.norm(q - t, axis=1) < 16, (q - t) @ d + 3.0, -9.0) for t, d in ends]) / 20
    shirt = s.object("baju", "Baju_Damar", tint=trim)
    out.append(shirt)
    SHAPES["baju"] = clone(s, body)
    print("SAKU", s.front(-13.0, 87.0, 34) - bones["spine_04"])
    skin = Soft((-34, -22, 48), (34, 28, 76), 0.6)
    skin.custom(lambda p: fridge(p, -1.4), 0)
    skin.ellipsoid((0, 9.0, 70), (19.2, 11.6, 16), 9)
    navel = skin.front(0, 60.6, 30)
    skin.ellipsoid(navel + V(0, 0.4, 0), (1.5, 2.0, 1.1), 1.4, "sub")
    skin.custom(lambda p: p[..., 2] - 66.5, 0.5, "cut")
    skin.custom(lambda p: 52 - p[..., 2], 0.5, "cut")
    out.append(skin.object("perut", "Kulit", tint=lambda p: 0.6 * np.exp(-(np.linalg.norm(p - navel, axis=1) / 2.6) ** 2)))
    k = Soft((-19, -19, 100), (19, 21, 117), 0.45)
    for i in range(24):
        a0, a1 = (2 * np.pi * (i + j) / 24 for j in (0, 1))
        ring = lambda a: V(np.sin(a) * 11.6, np.cos(a) * 10.8 + 0.4, 109.6 - 1.4 * np.cos(a))
        k.capsule(ring(a0), ring(a1), 2.1, 2.1, 0.5)
    out.append(k.object("kerah", "Baju_Damar", tint=lambda q: 0.0 * q[:, 0] + 1.0))

    # Jarik batik Nenek: melilit dari bahu kiri ke pinggang kanan, disimpul di bahu.
    j = clone(s)
    p = p_grid(j)
    across = V(0.643, 0, -0.766)
    middle = V(0.5, 0, 83)
    band = (p - middle) @ across
    wrinkle = 0.55 * np.sin(band * 1.25 + 0.6 * np.sin(p[..., 2] * 0.12)) + 0.25 * np.sin(band * 2.9 + p[..., 2] * 0.1)
    shell = np.abs(np.minimum(s.d, body) - 1.6 - wrinkle * 0.7) - 0.85
    j.d = np.maximum(np.maximum(shell, np.abs(band) - 6.6 - 0.4 * np.sin(p[..., 2] * 0.2)), np.maximum(np.abs(p[..., 0]) - 32.5, 60.4 - p[..., 2])).astype(np.float32)
    knot = V(20.0, -2.0, 109.4)
    j.ellipsoid(knot, (5.2, 5.6, 4.2), 1.6)
    j.ellipsoid(knot + V(-2.6, 2.8, 0.8), (3.3, 3.5, 3.0), 0.8)
    for a, b_, c_ in ((V(4.0, 5.0, 2.0), V(5.5, 9.5, 1.5), V(6.0, 12.0, -4.0)), (V(3.0, -5.5, 2.0), V(4.0, -10.5, 1.0), V(3.0, -14.5, -5.5))):
        pts = [knot, knot + a * 0.6, knot + a, knot + b_, knot + c_]
        for q0, q1, r0, r1 in zip(pts, pts[1:], (2.0, 2.6, 3.0, 3.4), (2.6, 3.0, 3.4, 2.6)):
            j.capsule(q0, q1, r0 * 0.9, r1 * 0.9, 1.2)
    # Ujung kain yang menjuntai di punggung.
    tail = [knot + V(-1.0, -7, -2), V(17.5, -17.6, 100), V(16.4, -19.0, 88), V(15.8, -19.0, 76), V(16.6, -19.4, 66)]
    for q0, q1 in zip(tail, tail[1:]):
        for shift in (-3.8, -1.3, 1.3, 3.8):
            j.capsule(q0 + V(shift, 0.5 * np.cos(shift), 0), q1 + V(shift * 1.15, 0.5 * np.cos(shift), 0), 1.45, 1.45, 1.0)
    del p, band, wrinkle, shell
    out.append(j.object("jarik", "Batik", uv=0.036, keep=0.45))

    c, face, items, faces = head(bones, DAMAR)
    out += items
    # Rambut kempes: atasnya rata karena keseringan menjunjung, jadi gombaknya mekar ke samping seperti jamur.
    h = Soft(c + V(-34, -34, -20), c + V(34, 36, 32), 0.5)
    h.ellipsoid(c + V(0, -1.6, 4.8), (16.5, 16.2, 17.4), 0)
    h.ellipsoid(c + V(0, 17.6, -1.0), (22, 15.0, 19.0), 2.0, "sub")
    h.custom(lambda q: (c[2] - 9.0 + 0.25 * np.abs(q[..., 0])) - q[..., 2], 1.5, "cut")
    for side in (-1, 1):
        h.ellipsoid(c + V(side * 17.0, 0.0, -1.0), (4.4, 5.4, 7.6), 0.8, "sub")
    h.ellipsoid(c + V(0, -2.4, 17.2), (17.4, 17.0, 6.4), 2.5)
    for i in range(17):
        a = 2 * np.pi * (i + 0.5) / 17 + 0.10 * np.sin(i * 2.7)
        way = V(np.sin(a), np.cos(a), 0)
        front = ramp(0.35, 0.95, way[1])
        # Poni di depan pendek supaya alisnya tetap terlihat. Samping dan belakang mencuat lalu melengkung ke atas.
        far = 1.0 + 0.12 * np.sin(i * 4.1) - 0.33 * front
        drop = 1.0 + 0.25 * np.sin(i * 2.3)
        start = c + V(0, -2.4, 0)
        # Tiap gombak adalah segenggam rambut: lima helai besar yang berpisah di ujungnya, bukan satu daun tebal.
        for part in range(5):
            wild = np.sin(i * 5.3 + part * 2.9)
            turn = a + (part - 2) * 0.066
            to = lambda spread: V(np.sin(a + (turn - a) * spread), np.cos(a + (turn - a) * spread), 0)
            long_, sink = far * (1.0 + 0.055 * wild), drop + 1.1 * np.cos(i * 3.1 + part * 4.4) - 0.5 * (part % 2)
            lock(h, [start + to(0.7) * 6.0 + V(0, 0, 20.4), start + to(0.9) * 14.5 * far + V(0, 0, 20.7), start + to(1.0) * 20.6 * long_ + V(0, 0, 17.4 - sink + 2.2 * front),
                     start + to(1.35) * 23.8 * long_ + V(0, 0, 12.6 - sink + 4.8 * front), start + to(1.8) * 26.4 * long_ + V(0, 0, 11.0 - sink + 5.4 * front + 1.2 * wild)], 2.0, 0.55, 0.22)
    # Tengkuk dan pelipis: helai pendek yang menempel di kepala, berlapis tiga, supaya belakang kepalanya tidak seperti helm.
    def scalp(turn, high, out):
        wide = np.sqrt(max(0.02, 1.0 - ((high - 4.8) / 17.4) ** 2))
        return c + V(np.sin(turn) * (16.5 * wide + out), -1.6 + np.cos(turn) * (16.2 * wide + out), high)
    for row, (high, count) in enumerate(((13.0, 19), (6.5, 19), (0.0, 17))):
        for i in range(count):
            spread = 1.18 if row == 0 else 1.04 if row == 1 else 0.92
            turn = np.pi + (i / (count - 1) * 2 - 1) * spread * np.pi / 2 + 0.05 * np.sin(i * 5.7 + row)
            wild, long_ = np.sin(i * 3.7 + row * 1.9), 9.4 + 1.8 * np.sin(i * 2.3 + row * 4.0)
            lean = 0.05 * wild
            lock(h, [scalp(turn, high + 2.0, 0.1), scalp(turn + lean * 0.4, high - long_ * 0.35, 0.8), scalp(turn + lean, high - long_ * 0.7, 1.1), scalp(turn + lean * 1.8, high - long_, 1.5 + 0.6 * wild)], 1.75, 0.35, 0.2)
    # Satu ikal layu yang selalu jatuh ke dahi, dan mengayun paling jauh saat ia berjalan.
    lock(h, [c + V(4.0, 9.0, 21.0), c + V(8.6, 15.6, 21.8), c + V(12.4, 20.4, 18.8), c + V(14.0, 22.4, 13.6), c + V(12.6, 23.0, 9.2), c + V(9.8, 23.2, 8.6), c + V(8.8, 23.0, 11.0), c + V(10.2, 22.8, 12.6)], 2.2, 0.7, 0.3)
    h.custom(lambda q: q[..., 2] - c[2] - 23.2, 1.2, "cut")

    def strands(q):
        a = np.arctan2(q[:, 0] - c[0], q[:, 1] - c[1] + 2.4)
        return 0.26 * np.sin(a * 46 + 1.5 * np.sin(a * 7)) * ramp(c[2] + 7, c[2] + 13, q[:, 2]) * ramp(5, 9, np.hypot(q[:, 0] - c[0], q[:, 1] - c[1] + 2.4))
    h.bend(strands)
    # Bahan tersendiri: ujung rambutnya mengayun di game, lihat M_Jambul di unreal/bahan.py.
    out.append(h.object("rambut", "Jambul", keep=0.35))

    # Alas sunggi: gelungan kain batik di ubun-ubun, seperti penjaja pasar. Dasar rumah duduk tepat di atasnya.
    r = Soft(c + V(-18, -20, 16), c + V(18, 16, 34), 0.4)
    ring = lambda a, out_=0.0, up=0.0: c + V(np.sin(a) * (9.6 + out_), np.cos(a) * (9.6 + out_) - 2.4, 25.0 + up)
    for strand in range(3):
        turn = lambda t: ring(t, 1.75 * np.cos(4 * t + strand * 2 * np.pi / 3), 1.45 * np.sin(4 * t + strand * 2 * np.pi / 3))
        rope = [turn(t) for t in np.linspace(0, 2 * np.pi, 73)]
        r.chain(rope, [2.15] * len(rope), 0.35, 0.0)
    # Ujung kainnya terselip dan mencuat di belakang telinga.
    r.chain([ring(3.9), ring(3.9, 4.0, 1.2), ring(4.0, 7.2, 0.2), ring(4.1, 9.0, -2.6)], [1.8, 2.4, 2.8, 1.5], 0.8, 0.0)
    out.append(r.object("sunggi", "Batik", uv=0.05, keep=0.4))
    print("SUNGGI", c + V(0, -2.4, 25.0 + 1.45 + 2.15))
    # Plester melintang di hidung, dan spidol penanda kardus di telinga.
    m = Model("pernik")
    for side in (-1, 1):
        rows = []
        for w in (-1.3, -0.45, 0.45, 1.3):
            rows.append([tuple(face.front(c[0] + x, c[2] - 0.6 + w + 0.05 * abs(x), c[1] + 28) + V(0, 0.48, 0)) for x in np.linspace(0, side * 4.6, 9)])
        for r0, r1 in zip(rows, rows[1:]):
            for q0, q1, q2, q3 in zip(r0, r0[1:], r1[1:], r1):
                m.poly([q0, q1, q2, q3] if side > 0 else [q3, q2, q1, q0], "Luka")
    ear = c + V(16.4, 1.0, 7.6)
    m.tube([ear + V(0.2, 10.5, -1.8), ear + V(0.2, 2.5, -0.4), ear + V(0.3, -6.0, 1.1)], [1.15, 1.15, 1.15], "Cat_Merah", 12)
    m.tube([ear + V(0.2, 10.5, -1.8), ear + V(0.2, 13.8, -2.4)], [1.15, 0.95], "Putih", 12)
    out.append(m.build(bevel=0, save=False))
    return out, faces, c, bones


def p_grid(s):
    return s._part(s.lo, s.lo + s.voxel * (s.shape - 1))[1]


# Bentuk badan tanpa lengan, dipakai saat membagi bobot tulang dan saat melilitkan tali.
SHAPES = {}
BALL = V(0, 2.0, 60)


def kirana():
    """Si Bola Wol: sweter Nenek yang kebesaran sampai tangannya hilang, sepatu bot, dan kacamata Nenek."""
    bones = skeleton("kirana")
    out = [leggings(bones), *boots(bones), *paws(bones, 1.5)]
    s = Soft((-64, -34, 24), (64, 42, 100), 0.75)
    s.ellipsoid(BALL, (32.5, 28.5, 28.0), 0)
    s.ellipsoid((0, -0.4, 84), (17.5, 13.5, 9.0), 10)
    s.custom(lambda p: np.maximum(np.hypot(p[..., 0] / 23.0, (p[..., 1] - 2.0) / 20.0) * 20.0 - 20.0, np.abs(p[..., 2] - 33.4) - 3.0), 3.0)
    body = s.d.copy()
    ends = sleeves(s, bones, 4.0, 2, 9.0, 9.6, beyond=15.0)
    s.bend(lambda p: 0.55 * folds(p, 4.0) * ramp(26, 36, np.abs(p[:, 0])) + 0.45 * folds(p, 7.0, 1.6) + 0.7 * np.sin(np.arctan2(p[:, 1] - 2, p[:, 0]) * 11 + np.sin(p[:, 2] * 0.3)) * np.exp(-((p[:, 2] - 38.5) / 3.6) ** 2) * (np.abs(p[:, 0]) < 32))
    base = s.d.copy()
    # Kantong berbentuk rumah.
    raise_shape(s, base, 1.5, lambda p: np.maximum.reduce([np.abs(p[..., 0]) - 9.6, 44.0 - p[..., 2], p[..., 2] - 60.0]))
    cuffs(s, ends, 10.4)
    d = (bones["hand_l"] - bones["lowerarm_l"])
    hands = np.linalg.norm(d)
    d = d / hands

    def along(q):
        w = q * (1, 1, 1)
        w[:, 0] = np.abs(w[:, 0])
        return (w - bones["lowerarm_l"]) @ d
    tip = hands + 15.0
    out_arm = lambda q: (np.abs(q[:, 0]) > 33.0) & (along(q) > hands * 0.55)
    rib = lambda q: (q[:, 2] < 36.6) & (np.abs(q[:, 0]) < 30) | out_arm(q) & (along(q) > tip - 6.0)
    s.bend(lambda q: np.where(rib(q), 0.34 * np.sin(np.arctan2(q[:, 1] - 2, q[:, 0]) * 50), 0.0))

    def stripes(q):
        flat = q.reshape(-1, 3)
        t = along(flat).reshape(q.shape[:2]) - tip
        arm = out_arm(q.mean(1))[:, None]
        torso = stripe_uv(q, 0.02, 0.40, 22.0, 102.0, q[..., 2], (0, 2))
        return np.where(arm[..., None], np.stack([torso[..., 0], 0.46 + 0.30 * np.clip((t + 45) / 53, 0, 1)], -1), torso)
    SHAPES["baju"] = clone(s, body)
    out.append(s.object("sweter", "Baju_Kirana", motif=stripes, keep=0.2, uv=0.014))
    # Kerah gulung setebal ban, menelan dagunya.
    k = Soft((-23, -22, 76), (23, 23, 104), 0.5)
    for i in range(24):
        a0, a1 = (2 * np.pi * (i + j) / 24 for j in (0, 1))
        for r, z, thick in ((12.6, 85.6, 5.0), (11.8, 91.0, 4.4)):
            ring = lambda a: V(np.sin(a) * r, np.cos(a) * r * 0.96 + 0.4, z + 1.2 * np.cos(a + np.pi))
            k.capsule(ring(a0), ring(a1), thick, thick, 0.7)
    k.bend(lambda q: 0.30 * np.sin(np.arctan2(q[:, 1], q[:, 0]) * 36) + 0.3 * folds(q, 9.0, 0.8))
    out.append(k.object("kerah", "Baju_Kirana", uv=0.014, keep=0.35))
    # Atap, pintu, dan jendela pada kantong rumah.
    m = Model("rumah_kantong")
    skin = lambda x, z, up=0.3: tuple(s.front(x, z, 42) + V(0, up, 0))

    def patch(outline, mat, up):
        xs, zs = [q[0] for q in outline], [q[1] for q in outline]
        n = 10
        inside = lambda x, z: all((b1[0] - a1[0]) * (z - a1[1]) - (b1[1] - a1[1]) * (x - a1[0]) >= -1e-6 for a1, b1 in zip(outline, [*outline[1:], outline[0]]))
        for i in range(n):
            z0, z1 = (min(zs) + (max(zs) - min(zs)) * (i + j) / n for j in (0, 1))

            def span(z):
                hit = [x for x in np.linspace(min(xs), max(xs), 121) if inside(x, z)]
                return (hit[0], hit[-1]) if hit else (np.mean(xs), np.mean(xs))
            (l0, r0), (l1, r1) = span(z0), span(z1)
            for t in range(8):
                f = lambda l, r, u: l + (r - l) * u / 8
                m.poly([skin(f(l0, r0, t), z0, up), skin(f(l0, r0, t + 1), z0, up), skin(f(l1, r1, t + 1), z1, up), skin(f(l1, r1, t), z1, up)], mat)
    patch([(-12.4, 59.0), (12.4, 59.0), (0, 66.0)], "Kain_Merah", 1.4)
    patch([(-2.6, 44.4), (2.6, 44.4), (2.6, 53.2), (-2.6, 53.2)], "Kain_Biru", 0.35)
    for x in (-6.4, 6.4):
        patch([(x - 1.8, 50.6), (x + 1.8, 50.6), (x + 1.8, 54.6), (x - 1.8, 54.6)], "Kain_Putih", 0.35)
    out.append(m.build(bevel=0, save=False))

    c, face, items, faces = head(bones, KIRANA)
    out += items
    # Bintik di pipi dan hidung.
    m = Model("bintik")
    for x, z in ((10.6, -8.2), (12.4, -7.6), (8.6, -8.6), (11.4, -10.0), (2.6, -6.2)):
        for side in (-1, 1):
            m.ball(face.front(c[0] + side * x + 0.3 * side * np.sin(z * 9), c[2] + z, c[1] + 26) + V(0, -0.12, 0), (0.5, 0.26, 0.45), "Bintik", 8, 6)
    out.append(m.build(bevel=0, save=False))
    h = Soft(c + V(-26, -26, -22), c + V(26, 26, 26), 0.55)
    h.ellipsoid(c + V(0, -2.0, 3.6), (18.1, 16.9, 16.4), 0)
    h.ellipsoid(c + V(0, 19.0, -5.4), (20.0, 16.0, 17.2), 3.0, "sub")
    h.custom(lambda q: (c[2] - 9.0) - q[..., 2], 2.0, "cut")
    # Sanggul pompom: gulungan kecil yang rapat di permukaan bola. Bahannya sendiri, supaya bisa mengepak seperti telinga.
    r = np.random.default_rng(5)
    puffs = Soft(c + V(-47, -24, -22), c + V(47, 18, 26), 0.6)
    for side in (-1, 1):
        h.ellipsoid(c + V(side * 18.5, 1.0, -2.5), (3.6, 3.8, 4.8), 0.8, "sub")
        puff = c + V(side * 28.0, -4.0, 3.0)
        puffs.ellipsoid(puff, (11.8, 11.8, 12.0), 0.0)
        puffs.capsule(c + V(side * 14, -3.6, 1.6), puff, 4.6, 6.0, 2.0)
        for i in range(84):
            t = i + 0.5
            z = 1 - 2 * t / 84
            a = t * 2.39996
            n = V(np.sqrt(1 - z * z) * np.cos(a), np.sqrt(1 - z * z) * np.sin(a), z)
            if n[0] * side < -0.80:
                continue
            u = np.cross(n, V(0.3, 0.2, 0.9)); u /= np.linalg.norm(u)
            w = np.cross(n, u)
            top = puff + n * (12.6 + r.uniform(-0.6, 1.4))
            pts = [top + (1.95 * np.cos(q) * u + 1.95 * np.sin(q) * w) + n * 0.28 * q for q in np.linspace(0, 6.6, 9)]
            puffs.chain(pts, np.linspace(1.5, 1.05, 9), 0.45, 0.1)
    out.append(puffs.object("sanggul", "Sanggul", keep=0.32))
    # Poni ikal.
    for i, x in enumerate((-13.2, -9.8, -6.0, -2.0, 2.2, 6.2, 10.0, 13.4)):
        root = c + V(x * 0.8, 8.4 - 0.02 * x * x, 18.6 - 0.03 * x * x)
        end = face.front(c[0] + x, c[2] + 17.4 - 0.034 * x * x + 0.8 * (i % 2), c[1] + 26) + V(0, 1.4, 0)
        turn = -1 if i % 2 else 1
        lock(h, [root, end + V(0, 0.6, 4.2), end + V(turn * 1.6, 1.2, 0.4), end + V(turn * 0.4, 1.4, -2.0), end + V(-turn * 1.7, 1.1, -1.0), end + V(-turn * 0.9, 1.0, 0.8)], 2.2, 0.7, 0.4)
    h.bend(lambda q: 0.22 * np.sin(np.arctan2(q[:, 1] - c[1], q[:, 0] - c[0]) * 44 + q[:, 2] * 0.2) * (np.abs(q[:, 0]) < 16))
    out.append(h.object("rambut", "Rambut", keep=0.4))
    # Pita meteran jahit Nenek sebagai pengikat rambut.
    m = Model("meteran")
    for side in (-1, 1):
        tie = c + V(side * 17.4, -3.8, 1.8)
        for shift in (-0.9, 0.9):
            ring = [tie + V(side * (shift + 0.5 * np.sin(a * 3)), np.cos(a) * 6.2, np.sin(a) * 6.4) for a in np.linspace(0, 2 * np.pi, 25)]
            m.tube(ring, 1.1, "Meteran", 10)
    out.append(m.build(bevel=0, save=False))
    # Kacamata Nenek: bulat raksasa, dengan rantai manik-manik.
    m = Model("kacamata")
    for side in (-1, 1):
        lens = V(c[0] + side * 9.2, c[1] + 17.0, c[2] + 1.2)
        ring = [lens + V(np.cos(a) * 8.7, -1.5 * max(0.0, side * np.cos(a)) ** 2, np.sin(a) * 9.2) for a in np.linspace(0, 2 * np.pi, 41)]
        m.tube(ring, 1.0, "Bot", 12)
        hinge = lens + V(side * 8.8, -1.5, 1.6)
        m.ball(hinge, (1.5, 1.5, 1.7), "Bot", 12, 8)
        m.tube([hinge, hinge + V(side * 1.3, -7, 0.2), hinge + V(side * 0.7, -15.5, -0.6)], [0.95, 0.9, 0.8], "Bot", 10)
        start, stop = hinge + V(side * 1.4, -4.0, -0.8), c + V(side * 11.0, -9.0, -14.5)
        for i, t in enumerate(np.linspace(0.02, 1, 15)):
            q = start + (stop - start) * t + V(side * 3.4 * np.sin(np.pi * t), 2.0 * np.sin(np.pi * t), -7.5 * np.sin(np.pi * t) ** 0.8)
            m.ball(q, (0.95,) * 3, ("Meteran", "Kain_Biru", "Putih")[i % 3], 10, 6)
    bridge = [V(c[0] + x, c[1] + 17.2 + 0.6 * np.cos(x), c[2] + 2.6 + 0.8 * np.cos(x)) for x in np.linspace(-1.5, 1.5, 7)]
    m.tube(bridge, 1.1, "Bot", 10)
    out.append(m.build(bevel=0, save=False))
    return out, faces, c, bones


def gear(face_points=None):
    """Perlengkapan darurat Kirana: panci blirik sebagai helm dan bantal kapuk di punggung. Titik nolnya tulang tempat menempel."""
    bones = skeleton("kirana")
    c = bones["head"] + V(0, 3.0, 12.5)
    zero = bones["head"]
    m = Model("SM_Panci")
    o = c + V(0, -1.6, 0) - zero
    rim, top, r = 13.6, 29.8, 20.0
    outer = [(r + 0.9, rim - 0.5), (r + 1.2, rim + 0.2), (r + 0.7, rim + 0.9), (r, rim + 1.2), (r - 0.3, top - 5.0), (r - 1.3, top - 2.2), (r - 3.6, top - 0.5), (r - 7, top), (0.01, top + 0.1)]
    m.lathe(outer[3:], "Blirik", 56, tuple(o))
    m.lathe(outer[:4], "Hitam", 56, tuple(o))
    inner = [(0.01, top - 0.6), (r - 7, top - 0.7), (r - 4.0, top - 1.2), (r - 1.9, top - 2.8), (r - 0.9, top - 5.2), (r - 0.6, rim + 1.0), (r + 0.9, rim - 0.5)]
    m.lathe(inner, "Putih", 56, tuple(o))
    # Dua kuping panci dan gagang panjang yang mencuat ke belakang.
    for side in (-1, 1):
        a = [o + V(side * (r - 0.4), -4.4, rim + 5.5), o + V(side * (r + 4.0), -3.8, rim + 6.4), o + V(side * (r + 4.8), 0, rim + 6.8), o + V(side * (r + 4.0), 3.8, rim + 6.4), o + V(side * (r - 0.4), 4.4, rim + 5.5)]
        m.tube(a, 1.05, "Hitam", 10)
    m.tube([o + V(0, -r + 0.5, rim + 6), o + V(0, -r - 5, rim + 7.4), o + V(0, -r - 13, rim + 10.5), o + V(0, -r - 20, rim + 14)], [1.1, 1.3, 1.9, 1.7], "Blirik", 12)
    # Tali rafia di bawah dagu.
    chin = []
    for t in np.linspace(-1, 1, 21):
        a = t * np.pi / 2
        x = 17.6 * np.sin(a) * (1 - 0.10 * np.cos(a) ** 2)
        z = rim + 1.0 - (rim + 18.4) * np.cos(a) ** 0.8 if abs(t) < 1 else rim + 1.0
        chin.append(o + V(x, 4.0 + 5.5 * np.cos(a), z))
    m.tube(chin, 0.55, "Rafia", 8)
    knot = chin[-4]
    m.ball(knot, (1.3, 1.3, 1.3), "Rafia", 12, 8)
    for dx, dz in ((3.0, 3.2), (4.0, -1.0), (2.2, -4.5)):
        m.tube([knot, knot + V(dx * 0.6, 1.2, dz * 0.6), knot + V(dx, 1.0, dz)], [0.7, 0.9, 0.35], "Rafia", 8)
    pan = m.build(bevel=0)

    zero = bones["spine_04"]
    s = Soft(V(-23, -50, 38) - zero, V(23, -14, 90) - zero, 0.6)
    mid = V(0, -33.0, 63) - zero

    def pad(p):
        q = np.abs(p - mid) / V(19.5, 8.6, 21.5)
        n = (q[..., 0] ** 3.4 + q[..., 2] ** 3.4) ** (1 / 3.4)
        puffy = 1.0 - 0.85 * n ** 3
        return np.maximum((n - 1) * 15, np.abs(p[..., 1] - mid[1]) - 8.6 * np.sqrt(np.clip(puffy, 0.02, 1)))
    s.custom(pad)
    for z in (-7.0, 8.0):
        s.bend(lambda p, z=z: -2.0 * np.exp(-((p[:, 2] - mid[2] - z) / 2.0) ** 2))
    s.bend(lambda p: 0.4 * folds(p, 3.0, 1.2))
    cushion = s.object("bantal", "Kasur", tint=lambda p: ramp(0.9, 0.6, np.abs((p[:, 0] + 100) % 5.2 - 2.6)) + 0.8 * ramp(0.45, 0.25, np.abs((p[:, 0] + 101.7) % 5.2 - 2.6)), keep=1.0)
    rope = Model("tali")
    for z in (-7.0, 8.0):
        ring = []
        for a in np.linspace(0, 2 * np.pi, 41):
            n = V(np.cos(a), np.sin(a), 0)
            p = mid + n * V(20, 11, 0) + V(0, 0, z)
            for _ in range(80):
                if s.at(p) <= 0.35:
                    break
                p = p - n * V(1, 0.6, 0) * 0.25
            ring.append(p)
        rope.tube(ring, 0.6, "Rafia", 8)
        rope.ball(mid + V(3.0, -9.4, z), (1.5, 1.1, 1.4), "Rafia", 12, 8)
    # Tali gendong: melingkari bola wolnya, rapat di permukaan sweter.
    ball = SHAPES["baju"]
    for side in (-1, 1):
        aim = [V(9, -30, 14), V(12, -20, 24), V(13.5, -4, 28), V(14.5, 14, 24), V(16.5, 26, 10), V(20, 24, -4), V(28, 8, -12), V(28, -10, -12), V(14, -28, -10)]
        fine = []
        for i in range(len(aim) - 1):
            a, b_, p0, p3 = aim[i], aim[i + 1], aim[max(i - 1, 0)], aim[min(i + 2, len(aim) - 1)]
            for t in np.linspace(0, 1, 7, endpoint=False):
                fine.append(0.5 * (2 * a + (b_ - p0) * t + (2 * p0 - 5 * a + 4 * b_ - p3) * t * t + (3 * a - p0 - 3 * b_ + p3) * t ** 3))
        pts = []
        for q in [*fine, aim[-1]]:
            n = q * (side, 1, 1) / np.linalg.norm(q)
            r = 46.0
            while r > 8 and ball.at(BALL + n * r) > 0.9:
                r -= 0.3
            pts.append(BALL + n * r - zero)
        rope.tube(pts, 0.95, "Rafia", 8)
    ropes = rope.build(bevel=0, save=False)
    b.select([cushion, ropes], cushion)
    b.bpy.ops.object.join()
    cushion.name = cushion.data.name = "SM_Bantal"
    b.export(cushion)
    return pan, cushion, bones


LIMBS = {"kaki": 3, "alas": 2, "alas_atas": 2, "tali_sandal": 2, "bot": 3, "sol": 2, "kaus_kaki": 3}


def near(p, a, b_):
    d = b_ - a
    t = np.clip(((p - a) @ d) / (d @ d), 0, 1)
    return np.linalg.norm(p - a - t[:, None] * d, axis=1)


def soft_share(spans, k):
    """Bagian tiap tulang dari jaraknya ke ruas tulang itu: berbaur halus di sendi."""
    d = np.stack(spans)
    w = np.exp(-(d - d.min(0)) / k)
    return w / w.sum(0)


def spine_share(p, bones):
    names = ["pelvis", *(f"spine_{i:02d}" for i in range(1, 6))]
    level = [bones[n][2] for n in names]
    middle = [level[0] - 2, *((a + b_) / 2 for a, b_ in zip(level[1:], level[2:])), level[-1] + 1]
    out = {}
    for i, name in enumerate(names):
        tent = [0.0] * len(names)
        tent[i] = 1.0
        out[name] = np.interp(p[:, 2], middle, tent)
    return out


def share(kind, p, bones, c):
    """Bobot tulang satu bagian badan: nama tulang ke larik nilai."""
    out = {}

    def give(name, value):
        out[name] = out.get(name, 0) + value
    side = "_l" if p[:, 0].mean() > 0 else "_r"
    m = V(1 if side == "_l" else -1, 1, 1)
    if kind in LIMBS:
        calf, foot, ball = (bones[n + "_l"] for n in ("calf", "foot", "ball"))
        toe = ramp(ball[1] - 5, ball[1] + 3, p[:, 1]) * ramp(ball[2] + 14, ball[2] + 9, p[:, 2])
        shin = ramp(foot[2] + 0.5, foot[2] + 7.5, p[:, 2]) * ramp(foot[1] + 11, foot[1] + 6, p[:, 1]) if LIMBS[kind] == 3 else np.zeros(len(p))
        knee = ramp(calf[2] - 3, calf[2] + 5, p[:, 2])
        give("thigh" + side, shin * knee)
        give("calf" + side, shin * (1 - knee))
        give("foot" + side, (1 - shin) * (1 - toe))
        give("ball" + side, (1 - shin) * toe)
    elif kind in ("celana", "tali_celana"):
        thigh, calf = bones["thigh_l"], bones["calf_l"]
        leg = ramp(thigh[2] + 2, thigh[2] - 10, p[:, 2])
        left = ramp(-5, 5, p[:, 0])
        low = 0.85 * ramp(calf[2] + 6, calf[2] - 6, p[:, 2])
        give("pelvis", 1 - leg)
        for name, part in (("_l", left), ("_r", 1 - left)):
            give("thigh" + name, leg * part * (1 - low))
            give("calf" + name, leg * part * low)
    elif kind == "tangan":
        g = lambda n: bones[n + "_l"] * m
        names = ["upperarm", "lowerarm", "hand"]
        spans = [near(p, g("upperarm"), g("lowerarm")) - 2, near(p, g("lowerarm"), g("hand")) - 2, near(p, g("hand"), (g("middle_01") + g("ring_01") + g("hand")) / 3) - 3.2]
        for finger in ("index", "middle", "ring", "pinky", "thumb"):
            a, b_, d = (g(f"{finger}_0{i}") for i in (1, 2, 3))
            for name, q0, q1 in ((1, a, b_), (2, b_, d), (3, d, d + (d - b_) * 0.95)):
                names.append(f"{finger}_0{name}")
                spans.append(near(p, q0, q1))
        for name, value in zip(names, soft_share(spans, 1.1)):
            give(name + side, value)
    elif kind in ("baju", "sweter", "jarik", "kerah", "rumah_kantong", "perut"):
        arm = np.zeros(len(p))
        if kind in ("baju", "sweter", "jarik"):
            left = np.abs(p[:, 0])[:, None] * V(1, 0, 0) + p * V(0, 1, 1)
            up, low, hand = (bones[n + "_l"] for n in ("upperarm", "lowerarm", "hand"))
            d = (hand - low) / np.linalg.norm(hand - low)
            spans = [near(left, up, low), near(left, low, hand), near(left, hand, hand + d * 6), near(left, hand + d * 8, hand + d * 20)]
            arm = ramp(-7, 7, SHAPES["baju"].at(p) - (np.min(spans, axis=0) - 9.5)) * (0.35 if kind == "jarik" else 1.0)
            arm = arm * ramp(up[0] - 13, up[0] + 1, left[:, 0])
            # Tulang penengah berputar setengah putaran lengan (URdtBody::Armpit), jadi kain ketiaknya membulat, bukan melar.
            half = 1 - np.abs(2 * arm - 1)
            arm = np.maximum(0, 2 * arm - 1)
            for s_, own in (("_l", p[:, 0] > 0), ("_r", p[:, 0] <= 0)):
                give("upperarm_twist_02" + s_, half * own)
            for name, value in zip(("upperarm", "lowerarm", *(("ring_metacarpal", "middle_metacarpal") if kind == "sweter" else ("hand", "middle_01"))), soft_share(spans, 2.4)):
                for s_, own in (("_l", p[:, 0] > 0), ("_r", p[:, 0] <= 0)):
                    give(name + s_, arm * value * own)
            rest = 1 - arm - half
        else:
            rest = 1 - arm
        if kind in ("baju", "sweter", "jarik"):
            # Pundak ikut tulang selangka, supaya ketiaknya tidak sobek saat lengan diangkat.
            up = bones["upperarm_l"]
            shoulder = rest * 0.75 * ramp(up[0] - 17, up[0] - 1, np.abs(p[:, 0])) * ramp(up[2] - 20, up[2] - 2, p[:, 2])
            for s_, own in (("_l", p[:, 0] > 0), ("_r", p[:, 0] <= 0)):
                give("clavicle" + s_, shoulder * own)
            rest = rest - shoulder
        if kind == "sweter":
            # Kelim bawahnya terdorong paha, jadi celananya tidak menembus saat melangkah.
            hem = rest * 0.55 * ramp(45, 33, p[:, 2])
            left = ramp(-9, 9, p[:, 0])
            give("thigh_l", hem * left)
            give("thigh_r", hem * (1 - left))
            rest = rest - hem
        for name, value in spine_share(p, bones).items():
            give(name, rest * value)
    elif kind == "wajah":
        # Leher di bawah dagu ikut tulang leher, sisanya kaku bersama kepala.
        inner = np.hypot(p[:, 0], p[:, 1] - bones["neck_01"][1]) < 9.5
        stay = np.where(inner, ramp(c[2] - 13, c[2] - 21, p[:, 2]), 0)
        give("neck_01", stay)
        give("head", 1 - stay)
    else:
        give("head", np.ones(len(p)))
    return out


def weigh(name, parts, bones, c):
    """Menulis bobot tulang semua titik ke model/bobot_<nama>.bin. Titiknya dicocokkan di Unreal lewat letaknya."""
    points, tables = [], []
    for obj in parts:
        flat = np.empty(len(obj.data.vertices) * 3, dtype=np.float32)
        obj.data.vertices.foreach_get("co", flat)
        p = flat.reshape(-1, 3).astype(float) * (100, -100, 100)
        points.append(p)
        tables.append(share(obj.name.split(".")[0], p, bones, c))
    names = sorted({n for t in tables for n in t})
    full = np.concatenate([np.stack([np.broadcast_to(t.get(n, 0.0), len(p)) for n in names], 1) for p, t in zip(points, tables)])
    best = np.argsort(-full, axis=1)[:, :4]
    value = np.take_along_axis(full, best, 1)
    value /= value.sum(1, keepdims=True)
    with open(os.path.join(HERE, "model", f"bobot_{name}.bin"), "wb") as file:
        file.write((json.dumps({"tulang": names, "titik": len(full)}) + "\n").encode())
        file.write(np.concatenate(points).astype("<f4").tobytes())
        file.write(best.astype("<u1").tobytes())
        file.write(value.astype("<f4").tobytes())
    print("BOBOT", name, len(full), "titik,", len(names), "tulang")


# Batas segitiga tiap bagian. Tokoh ini digambar empat kali tiap bingkai (dua layar, tiruan mungil, dan tiruan raksasa).
BATAS = {"sunggi": 5000, "tangan": 10000, "rambut": 23000, "wajah": 13000, "kaki": 7000, "jarik": 8000, "baju": 11000, "celana": 6500, "alas": 2400, "alas_atas": 2000, "perut": 2600,
         "kerah": 4200, "sanggul": 15000, "sweter": 13000, "bot": 6500, "sol": 2400, "kaus_kaki": 2600, "kacamata": 4600}


def triangles(obj):
    return sum(len(q.vertices) - 2 for q in obj.data.polygons)


def slim(parts):
    """Meringkas bagian yang terlalu rapat. Harus sebelum weigh(), karena bobot dicocokkan lewat letak titik."""
    total = {}
    for obj in parts:
        key = obj.name.split(".")[0]
        total[key] = total.get(key, 0) + triangles(obj)
    for obj in parts:
        key = obj.name.split(".")[0]
        if total[key] > BATAS.get(key, 10 ** 9):
            less = obj.modifiers.new("Ringkas", "DECIMATE")
            less.ratio = BATAS[key] / total[key]
            b.select([obj], obj)
            b.bpy.ops.object.modifier_apply(modifier="Ringkas")


def finish(name, parts):
    first = parts[0]
    count = {}
    for obj in parts:
        key = obj.name.split(".")[0]
        count[key] = count.get(key, 0) + triangles(obj)
    print("SEGITIGA", name, sum(count.values()), dict(sorted(count.items(), key=lambda q: -q[1])))
    b.select(parts, first)
    b.bpy.ops.object.join()
    first.name = name
    first.data.name = name
    b.export(first)
    return first


def oyen():
    """Kucing raksasa yang tidur meringkuk, wajahnya menghadap X-."""
    s = Soft((-260, -330, -20), (740, 360, 420), 6.0)
    s.ellipsoid((330, 60, 140), (320, 235, 185), 0)
    s.ellipsoid((150, 40, 170), (190, 200, 165), 70)
    s.ellipsoid((500, -60, 110), (170, 190, 125), 60)
    hc = V(-40, -40, 135)
    s.ellipsoid(hc, (140, 158, 122), 40)
    s.ellipsoid(hc + V(-112, 0, -34), (52, 62, 40), 24)
    for side in (-1, 1):
        s.ellipsoid(hc + V(-118, side * 34, -36), (42, 42, 34), 14)
        s.ellipsoid(hc + V(-70, side * 98, -30), (68, 58, 58), 40)
        ear = hc + V(14, side * 92, 78)
        s.capsule(ear, ear + V(-4, side * 30, 106), 52, 8, 22)
        s.capsule(ear + V(-44, side * 4, 24), ear + V(-34, side * 28, 92), 28, 3, 6, "sub")
        paw = V(-150, -40 + side * 170, 36)
        s.capsule(paw + V(190, side * 20, 26), paw, 60, 46, 40)
        for k in (-1, 0, 1):
            s.ellipsoid(paw + V(-34, k * 27, -4), (24, 17, 26), 7)
    tail = [(700 - 60, 60, 60), (690, -90, 55), (600, -215, 50), (440, -270, 48), (270, -285, 46), (110, -270, 44)]
    s.chain([V(*p) for p in tail], [62, 60, 58, 55, 50, 40], 26, 14)
    s.custom(lambda p: -p[..., 2], 12, "cut")
    s.bend(lambda p: 0.7 * np.sin(p[:, 0] * 0.11 + 3 * np.sin(p[:, 1] * 0.05) + p[:, 2] * 0.10) + 0.6 * np.sin(p[:, 1] * 0.16 + p[:, 2] * 0.21))

    def stripes(p):
        x, y, z = p[:, 0], p[:, 1], p[:, 2]
        back = ramp(0.35, 0.65, np.sin(x * 0.055 + 0.8 * np.sin(y * 0.02)) * 0.5 + 0.5) * ramp(110, 200, z) * (x > 90)
        brow = ramp(0.45, 0.65, np.cos((y + 40) * 0.085) * 0.5 + 0.5) * ramp(200, 225, z) * (np.abs(y + 40) < 62) * (x < 60)
        a = np.arctan2(y + 40, x - 400)
        rings = ramp(0.45, 0.65, np.sin(a * 16) * 0.5 + 0.5) * (y < -205) * ramp(20, 40, z)
        cheek = ramp(0.5, 0.7, np.sin(z * 0.11) * 0.5 + 0.5) * (np.abs(y + 40) > 118) * (x < 0) * (z > 70)
        return np.maximum.reduce([back, brow, rings, cheek * 0.8])

    def fur(p):
        muzzle = (np.linalg.norm((p - hc - V(-120, 0, -42)) / (56, 92, 46), axis=1) < 1) | (np.linalg.norm((p - hc - V(-100, 0, -84)) / (70, 90, 40), axis=1) < 1)
        paws = (p[:, 0] < -165) & (np.abs(np.abs(p[:, 1] + 40) - 175) < 80) & (p[:, 2] < 80)
        inner = np.zeros(len(p), bool)
        for side in (-1, 1):
            inner |= (np.linalg.norm((p - hc - V(-22, side * 112, 128)) / (18, 22, 52), axis=1) < 1)
        return np.where(inner, "Hidung", np.where(muzzle | paws, "Bulu_Putih", "Oyen"))
    parts = [s.object("badan", fur, tint=stripes, uv=0.004)]
    m = Model("wajah")
    nose = hc + V(-164, 0, -10)
    m.ball(nose, (14, 19, 12), "Hidung", 20, 12)
    for side in (-1, 1):
        lid = [hc + V(-128 + 20 * t * t, side * (56 + 36 * t), 18 - 15 * (1 - t * t)) for t in np.linspace(-1, 1, 11)]
        lid = [s.front(p[1], p[2], 260, axis=0, sign=-1) for p in lid]
        m.tube(lid, [2.5, 4, 5, 5.5, 6, 6, 6, 5.5, 5, 4, 2.5], "Mata_Tidur", 10)
        mouth = [s.front(-40 + side * y, z, 260, axis=0, sign=-1) + V(1, 0, 0) for y, z in ((0, 112), (3, 102), (12, 94), (24, 92), (36, 98))]
        m.tube(mouth, 3.2, "Mata_Tidur", 8)
        for k in range(3):
            root = hc + V(-150, side * 52, -26 - k * 11)
            m.tube([root, root + V(-34, side * 70, 10 - k * 10), root + V(-30, side * 150, -4 - k * 20)], [2.2, 1.6, 0.4], "Bulu_Putih", 6)
    parts.append(m.build(bevel=0, save=False))
    finish("SM_Oyen", parts)
    e = Model("SM_OyenMata")
    for side in (-1, 1):
        where = s.front(-40 + side * 56, 153, 260, axis=0, sign=-1)
        look = V(-0.86, side * 0.36, 0.22)
        look /= np.linalg.norm(look)
        c = where - look * 22
        right = np.cross(look, V(0, 0, 1)); right /= np.linalg.norm(right)
        up = np.cross(right, look)
        for lo, hi, mat in ((0, 0.42, "Hitam"), (0.42, 1.0, "Mata_Oyen"), (1.0, 1.08, "Hitam"), (1.08, 1.7, "Oyen")):
            for i in range(36):
                a0, a1 = (2 * np.pi * (i + j) / 36 for j in (0, 1))
                squeeze = 0.42 if mat == "Hitam" and lo == 0 else 1.0

                def pt(t, a, sq):
                    q = np.sin(t) * (np.cos(a) * right * sq + np.sin(a) * up)
                    return tuple(c + 40 * (np.sqrt(max(0, 1 - q @ q)) * look + q))
                inner = 0.42 if lo == 0.42 else 1.0
                e.poly([pt(lo, a0, inner), pt(lo, a1, inner), pt(hi, a1, squeeze), pt(hi, a0, squeeze)][::-1], mat)
        e.ball(c + 40 * look + right * -9 + up * 13, (5, 5, 5), "Kilau", 12, 8)
    e.build(bevel=0)


def kepala_kucing(angry):
    """Kepala Oyen, titik nolnya di leher. Yang marah: telinga rebah ke belakang, alis menukik, dan mulut menganga bertaring."""
    fur, q = 0.03, 0.13
    hc = V(9, 0, 9)
    s = Soft((-16, -30, -13), (38, 30, 42), 0.72)
    s.ellipsoid(hc, V(140, 158, 122) * q, 0)
    s.ellipsoid(hc + V(112, 0, -34) * q, V(52, 62, 40) * q, 24 * q)
    if angry:
        # Rahang bawah yang turun karena mulutnya menganga.
        s.ellipsoid(hc + V(100, 0, -112) * q, V(56, 66, 34) * q, 18 * q)
    for side in (-1, 1):
        s.ellipsoid(hc + V(118, side * 34, -36) * q, V(42, 42, 34) * q, 14 * q)
        s.ellipsoid(hc + V(70, side * 98, -30) * q, V(68, 58, 58) * q, 40 * q)
        ear = hc + V(-14, side * 92, 78) * q
        tip = V(-74, side * 78, 58) if angry else V(4, side * 30, 106)
        s.capsule(ear, ear + tip * q, 52 * q, 8 * q, 22 * q)
        if not angry:
            s.capsule(ear + V(44, side * 4, 24) * q, ear + V(34, side * 28, 92) * q, 28 * q, 3 * q, 6 * q, "sub")

    def brow(p):
        y, z = p[:, 1] / q, (p[:, 2] - hc[2]) / q
        front = ramp(0.45, 0.65, np.cos(y * 0.085) * 0.5 + 0.5) * ramp(65, 90, z) * (np.abs(y) < 62) * (p[:, 0] > hc[0] - 14)
        cheek = ramp(0.5, 0.7, np.sin(z * 0.11) * 0.5 + 0.5) * (np.abs(y) > 118) * (z > -65) * (z < 60)
        nape = ramp(0.4, 0.6, np.sin(p[:, 0] * 0.8) * 0.5 + 0.5) * ramp(60, 90, z) * (p[:, 0] < hc[0] - 6)
        return np.maximum.reduce([front, cheek * 0.8, nape])

    def coat(p):
        far = lambda c, r: np.linalg.norm((p - hc - V(*c) * q) / (V(*r) * q), axis=1) < 1
        muzzle = far((120, 0, -42), (56, 92, 46)) | far((100, 0, -84), (70, 90, 40))
        inner = far((22, 112, 128), (18, 22, 52)) | far((22, -112, 128), (18, 22, 52))
        inner &= not angry
        return np.where(inner, "Hidung", np.where(muzzle, "Bulu_Putih", "Oyen"))
    parts = [s.object("kepala", coat, tint=brow, uv=fur)]
    m = Model("wajah")
    m.ball(hc + V(164, 0, -10) * q, V(14, 19, 12) * q, "Hidung", 20, 12)
    if angry:
        m.ball(hc + V(142, 0, -84) * q, V(34, 58, 45) * q, "Mulut", 32, 18)
        m.ball(hc + V(158, 0, -108) * q, V(26, 34, 11) * q, "Hidung", 20, 10)
    at = lambda y, z: s.front(y * q, hc[2] + z * q, 36, axis=0, sign=1)
    for side in (-1, 1):
        if angry:
            fang = V(hc[0], 0, hc[2]) + V(170, side * 34, -50) * q
            m.tube([fang, fang + V(1.0, 0, -3.2), fang + V(0.5, 0, -6.6)], [1.5, 1.0, 0.1], "Gigi", 10)
            fang = V(hc[0], 0, hc[2]) + V(166, side * 36, -118) * q
            m.tube([fang, fang + V(0.6, 0, 2.0), fang + V(0.6, 0, 4.0)], [0.9, 0.6, 0.1], "Gigi", 8)
        mouth = [] if angry else [at(side * y, z) - V(0.1, 0, 0) for y, z in ((0, -23), (3, -33), (12, -41), (24, -43), (36, -37))]
        if mouth:
            m.tube(mouth, 0.42, "Mata_Tidur", 8)
        for k in range(3):
            root = hc + V(150, side * 52, -26 - k * 11) * q
            m.tube([root, root + V(34, side * 70, 10 - k * 10) * q, root + V(30, side * 150, -4 - k * 20) * q], [0.28, 0.2, 0.06], "Bulu_Putih", 6)
        # Mata melotot dengan kelopak atas yang agak turun: wajah penagih utang.
        look = V(0.90, side * 0.34, 0.10)
        look /= np.linalg.norm(look)
        c = at(side * 58, 16) - look * 2.6
        right = np.cross(look, V(0, 0, 1)); right /= np.linalg.norm(right)
        up = np.cross(right, look)
        for lo, hi, mat in ((0, 0.42, "Hitam"), (0.42, 1.0, "Mata_Oyen"), (1.0, 1.10, "Hitam"), (1.10, 1.7, "Oyen")):
            for i in range(36):
                a0, a1 = (2 * np.pi * (i + j) / 36 for j in (0, 1))

                def pt(t, a, thin):
                    v = np.sin(t) * (np.cos(a) * right * thin + np.sin(a) * up)
                    return tuple(c + 5.4 * (np.sqrt(max(0, 1 - v @ v)) * look + v))
                inner, outer = 0.45 if lo in (0, 0.42) else 1.0, 0.45 if hi == 0.42 else 1.0
                m.poly([pt(lo, a0, inner), pt(lo, a1, inner), pt(hi, a1, outer), pt(hi, a0, outer)][::-1], mat)
        m.ball(c + 5.4 * look + right * -1.2 + up * 1.7, (0.75, 0.75, 0.75), "Kilau", 12, 8)
        lid = [c + 5.75 * (np.cos(t) * look + np.sin(t) * (np.cos(a) * right + np.sin(a) * up)) for a in [np.pi / 2 + side * (-0.70 if angry else 0.28) + w for w in np.linspace(-1.05, 1.05, 11)] for t in (0.62 if angry else 0.92,)]
        m.tube(lid, [0.5, 0.9, 1.2, 1.4, 1.5, 1.5, 1.5, 1.4, 1.2, 0.9, 0.5], "Oyen", 10)
    parts.append(m.build(bevel=0, save=False))
    finish("SM_KucingGalak" if angry else "SM_KucingKepala", parts)


def kucing():
    """Oyen yang bangun: badan, kepala, ekor, kaki, dan cakar raksasa sebagai bagian lepas yang digerakkan RdtPlaces.cpp.

    Menghadap X+. Titik nol tiap bagian adalah sendinya. Ukurannya sama dengan SM_Oyen pada skala 0,13.
    """
    fur = 0.03
    # Badan: buntal, dada putih, dan belang yang melingkari punggung.
    s = Soft((-54, -27, -26), (56, 27, 28), 1.0)
    s.ellipsoid((-4, 0, -2), (31, 19.5, 18), 0)
    s.ellipsoid((22, 0, 1), (22, 16.5, 17.5), 14)
    s.ellipsoid((-27, 0, 0), (20, 18, 17.5), 14)
    s.ellipsoid((35, 0, 9), (12, 12, 12), 12)
    s.bend(lambda p: 0.10 * np.sin(p[:, 0] * 0.9 + 3 * np.sin(p[:, 1] * 0.4) + p[:, 2] * 0.8))
    bands = lambda p: ramp(0.35, 0.65, np.sin(p[:, 0] * 0.42 + 0.8 * np.sin(p[:, 1] * 0.15)) * 0.5 + 0.5) * ramp(-2, 9, p[:, 2])
    bib = lambda p: np.where((p[:, 2] < -11 + 0.12 * np.maximum(p[:, 0], 0) ** 1.35) & (np.abs(p[:, 1]) < 12.5), "Bulu_Putih", "Oyen")
    finish("SM_KucingBadan", [s.object("badan", bib, tint=bands, uv=fur)])

    kepala_kucing(False)
    kepala_kucing(True)

    # Ekor bergelang, ujungnya putih dan melengkung seperti tanda tanya.
    s = Soft((-48, -8, -8), (8, 8, 52), 0.8)
    path = [V(4, 0, -2), V(-8, 0, 1), V(-20, 0, 6), V(-30, 0, 15), V(-35, 0, 27), V(-33, 0, 38), V(-27, 0, 44)]
    s.chain(path, [5.2, 5.0, 4.8, 4.8, 4.8, 4.6, 3.6], 3, 1.5)
    rings = lambda p: ramp(0.4, 0.6, np.sin((p[:, 2] - p[:, 0]) * 0.62) * 0.5 + 0.5)
    finish("SM_KucingEkor", [s.object("ekor", lambda p: np.where(p[:, 2] > 36, "Bulu_Putih", "Oyen"), tint=rings, uv=fur)])

    # Kaki berkaus kaki putih.
    s = Soft((-12, -11, -37), (16, 11, 11), 0.7)
    s.capsule((0, 0, 0), (0, 0, -28), 8.2, 5.6, 0)
    s.ellipsoid((2.5, 0, -30), (8.6, 6.8, 5.2), 3)
    for k in (-1, 0, 1):
        s.ellipsoid((9.2, k * 3.7, -31), (3.2, 2.4, 3.3), 0.9)
    s.custom(lambda p: -34.0 - p[..., 2], 1.0, "cut")
    finish("SM_KucingKaki", [s.object("kaki", lambda p: np.where(p[:, 2] < -21, "Bulu_Putih", "Oyen"), tint=lambda p: ramp(0.45, 0.65, np.sin(p[:, 2] * 0.85) * 0.5 + 0.5) * ramp(-20, -16, p[:, 2]), uv=fur)])

    # Kaki depan yang sedang masuk ke jendela rumah. Apa pun yang lewat ambangnya menciut, jadi telapaknya meruncing ke situ.
    s = Soft((-12, -11, -39), (12, 11, 11), 0.7)
    s.chain([(0, 0, 0), (0, 0, -14), (0, 0, -21), (0, 0, -26), (0, 0, -30), (0, 0, -34), (0, 0, -37)], [8.2, 7.0, 6.6, 5.0, 2.8, 1.25, 0.8], 0, 2.5)
    finish("SM_KucingRogoh", [s.object("rogoh", lambda p: np.where(p[:, 2] < -21, "Bulu_Putih", "Oyen"), tint=lambda p: ramp(0.45, 0.65, np.sin(p[:, 2] * 0.85) * 0.5 + 0.5) * ramp(-20, -16, p[:, 2]), uv=fur)])

    # Cakar yang menerobos jendela, dalam cm rumah. Lengannya ke arah X-, telapaknya menukik sampai rata dengan lantai.
    slope = np.radians(24)
    down, ahead = V(-np.sin(slope), 0, -np.cos(slope)), V(np.cos(slope), 0, -np.sin(slope))
    s = Soft((-442, -27, -24), (24, 27, 30), 1.7)
    s.capsule((-14, 0, 6), (-440, 0, 0), 11.5, 21, 0)
    s.ellipsoid(V(0, 0, 3), (17, 17.5, 11), 9, turn=None)
    toes = [ahead * (13.5 - 2.2 * abs(k)) + V(0, k * 8.4, 0) + V(0, 0, 1.0) for k in (-1.5, -0.5, 0.5, 1.5)]
    for toe in toes:
        s.ellipsoid(toe, (8.2, 5.4, 7.0), 2.2)
    beans = [s_ + down * 5.6 - ahead * 0.5 for s_ in toes]
    parts = [s.object("cakar", lambda p: np.where(p[:, 0] > -34, "Bulu_Putih", "Oyen"), tint=lambda p: ramp(0.4, 0.6, np.sin(p[:, 0] * 0.16 + 0.5 * np.sin(p[:, 1] * 0.2)) * 0.5 + 0.5) * (p[:, 0] < -38), uv=0.012)]
    m = Model("bantalan")
    for bean in beans:
        m.ball(bean, (3.6, 3.0, 2.6), "Hidung", 16, 10)
    m.ball(V(-2, 0, 0) + down * 6.6, (7.6, 8.0, 3.8), "Hidung", 20, 12)
    for toe in toes:
        tip = toe + ahead * 7.0
        m.tube([tip - ahead * 1.5, tip + ahead * 1.6 + V(0, 0, 0.5), tip + ahead * 3.6 - V(0, 0, 0.9)], [1.3, 1.0, 0.15], "Gigi", 8)
    parts.append(m.build(bevel=0, save=False))
    finish("SM_KucingCakar", parts)

    # Kardus tempat tidurnya: tutup terbuka ke empat arah, selimut di dalam.
    m = Model("SM_KotakKucing")
    x0, x1, y0, y1, high = -66, 58, -47, 47, 27
    m.box((x0, y0, 0), (x1, y1, 1.2), "Kardus")
    for lo, hi in (((x0, y0, 0), (x1, y0 + 1, high)), ((x0, y1 - 1, 0), (x1, y1, high)), ((x0, y0, 0), (x0 + 1, y1, high)), ((x1 - 1, y0, 0), (x1, y1, high))):
        m.box(lo, hi, "Kardus")
    m.box((x0, y0 - 24, high - 0.9), (x1, y0, high), "Kardus", turn=(0, 34), pivot=(0, y0, high))
    m.box((x0, y1, high - 0.9), (x1, y1 + 24, high), "Kardus", turn=(0, -28), pivot=(0, y1, high))
    m.box((x0 - 26, y0, high - 0.9), (x0, y1, high), "Kardus", turn=(1, -30), pivot=(x0, 0, high))
    m.box((x1, y0, high - 0.9), (x1 + 26, y1, high), "Kardus", turn=(1, 38), pivot=(x1, 0, high))
    m.box((x0 - 0.3, -4, 0), (x0, 4, high), "Lakban")
    m.box((x1, -4, 0), (x1 + 0.3, 4, high), "Lakban")
    # Telapak kaki kucing yang digambar Nenek dengan spidol, tanda milik Oyen.
    for side in (y0 - 0.1, y1 + 0.1):
        for dx, dz, r in ((0, 0, 5.2), (-6.4, 6.2, 2.2), (-2.3, 8.6, 2.4), (2.3, 8.6, 2.4), (6.4, 6.2, 2.2)):
            m.ball((-4 + dx, side, 10 + dz), (r, 0.25, r * 0.86), "Hitam", 18, 8)
    s = Soft((x0, y0, 0), (x1, y1, 16), 2.6)
    s.ellipsoid((-4, 0, 1), (60, 45, 8), 0)
    s.bend(lambda p: 1.3 * folds(p, 4.0, 5.0))
    quilt = s.object("selimut", "Kain_Biru", uv=0.02)
    box = m.build(bevel=0.12, save=False)
    finish("SM_KotakKucing", [box, quilt])


b.reset()
which = sys.argv[-1]
if which == "oyen":
    oyen()
    b.preview(os.path.join(b.OUT, "pratinjau_oyen.png"), [], (-900, -650, 420), (150, -20, 130), 42)
elif which == "kucing":
    kucing()
    place = {"SM_KucingBadan": ((0, 0, 40), 0), "SM_KucingKepala": ((38, 95, 52), 0), "SM_KucingGalak": ((38, 0, 52), 0), "SM_KucingEkor": ((-40, 0, 48), 0), "SM_KucingCakar": ((60, 170, 14), 24), "SM_KotakKucing": ((-20, -140, 0), 0)}
    for name, (where, pitch) in place.items():
        obj = b.bpy.data.objects[name]
        obj.location = (where[0] / 100, -where[1] / 100, where[2] / 100)
        obj.rotation_euler = (0, 0, 0)
    leg = b.bpy.data.objects["SM_KucingKaki"]
    for x, y in ((25, 12.5), (25, -12.5), (-26, 12.5), (-26, -12.5)):
        copy = leg.copy()
        b.bpy.context.scene.collection.objects.link(copy)
        copy.location = (x / 100, -y / 100, 0.34)
    b.bpy.data.objects.remove(leg)
    b.preview(os.path.join(b.OUT, "pratinjau_kucing.png"), [], (270, 70, 130), (0, 10, 40), 38)
else:
    parts, faces, c, bones = {"damar": damar, "kirana": kirana}[which]()
    slim(parts)
    import potret
    extra = []
    if which == "kirana":
        pan, cushion, _ = gear()
        for obj, bone in ((pan, "head"), (cushion, "spine_04")):
            obj.location = (bones[bone][0] / 100, -bones[bone][1] / 100, bones[bone][2] / 100)
        extra = [pan, cushion]
    potret.shoot(which, parts, faces, c, extra)
    for obj in extra:
        b.bpy.data.objects.remove(obj)
    # Semua raut dibawa ke game sebagai bagian yang bisa muncul dan hilang: alis dan garis mulut per suasana hati.
    # Mulut terbuka dan giginya cukup satu, karena hanya sekejap terlihat saat bicara.
    kept = list(faces["biasa"])
    for mood, items in faces.items():
        tail = "" if mood == "biasa" else "_" + mood.capitalize()
        for slot, mat in enumerate(items[0].data.materials):
            if mat.name in ("Rambut", "Mulut"):
                items[0].data.materials[slot] = b.material(("Alis" if mat.name == "Rambut" else "Mulut") + tail)
        if mood != "biasa":
            for obj in items[1:]:
                b.bpy.data.objects.remove(obj)
            b.drop_faces(items[0], "Gigi_Luar")
            kept.append(items[0])
    weigh(which, parts + kept, bones, c)
    finish({"damar": "SM_BadanDamar", "kirana": "SM_BadanKirana"}[which], parts + kept)
print("SELESAI")
