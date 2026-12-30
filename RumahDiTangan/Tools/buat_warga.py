"""Semua orang kampung: Bu Minah, Ucup, dan Pak Darto yang bisa bereaksi, enam warga yang berdiri di pinggir jalan, dan anak-anak berselimut sarung.

Badannya dipahat dari medan jarak seperti Damar dan Kirana, jadi sambungannya menyatu. Tiga yang pertama dibuat terpisah per sendi supaya di permainan
mereka menoleh, berkedip, bicara, menunjuk, dan kaget. Semua ukuran cm, menghadap X+, Y+ kanan, telapak kaki di z = 0. Letak sendi harus sama dengan RdtFolk.cpp.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_warga.py -- semua|model|lihat|potret [minah,ucup,darto,A,B,C,D,E,F,bocah]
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
from bentuk import Model, Soft, ramp

V = lambda *a: np.array(a, float)
C = V(0, 0, 129)
NECK = V(0, 0, 106)
EYES = V(14.2, 0, 133)
EYE_Y, EYE_R = 8.0, 5.5
SHOULDER = V(0, 19.5, 95)
NAMES = {"minah": "Minah", "ucup": "Ucup", "darto": "Darto"}

# atas, bawah: bahan kainnya. tua: kerut dan rambut putih. perut: cm ke depan.
ORANG = {
    "minah": dict(atas="Kain_Hijau", bawah="Batik", kaki="kain", rambut="sanggul", sandal="Sandal_Hijau", perut=4.5, lengan="panjang", alis=0.75, hidung=3.0),
    "ucup": dict(atas="Kain_Merah", bawah="Celana", kaki="pendek", rambut="topi", sandal="Sandal_Biru", perut=0.0, lengan="pendek", alis=0.85, hidung=2.4),
    "darto": dict(atas="Kain_Biru", bawah="Sarung_Tua", kaki="kain", rambut="peci", sandal="Kayu", perut=6.5, lengan="panjang", alis=1.5, hidung=4.4, tua=True, kumis=True),
    "A": dict(atas="Kain_Merah", bawah="Batik", kaki="kain", rambut="caping", sandal="Kayu", perut=2.5, lengan="panjang", alis=0.75, hidung=2.8, tangan="bawa"),
    "B": dict(atas="Kain_Biru", bawah="Celana", kaki="panjang", rambut="pendek", sandal="Kayu", perut=2.0, lengan="pendek", alis=1.3, hidung=3.9, tangan="pinggang"),
    "C": dict(atas="Kain_Hijau", bawah="Batik", kaki="kain", rambut="sanggul", sandal="Kayu", perut=2.0, lengan="panjang", alis=0.8, hidung=3.1, tua=True, tangan="depan", selendang="Kain_Emas"),
    "D": dict(atas="Kain_Putih", bawah="Celana_Kirana", kaki="panjang", rambut="pendek", sandal="Hitam", perut=5.0, lengan="panjang", alis=1.4, hidung=4.0, tangan="depan", kumis_hitam=True),
    "E": dict(atas="Gorden", bawah="Kain_Merah", kaki="kain", rambut="kerudung", sandal="Sandal_Hijau", perut=1.5, lengan="panjang", alis=0.8, hidung=2.7, tangan="lambai", kerudung="Kain_Emas"),
    "F": dict(atas="Sarung_Muda", bawah="Sarung_Tua", kaki="kain", rambut="peci", sandal="Kayu", perut=3.5, lengan="pendek", alis=1.4, hidung=4.2, tangan="bawa", tua=True),
}


def nama(who):
    return "SM_" + NAMES.get(who, "Warga" + who)


def shifted(obj, pivot):
    for v in obj.data.vertices:
        v.co.x, v.co.y, v.co.z = v.co.x - pivot[0] / 100, v.co.y + pivot[1] / 100, v.co.z - pivot[2] / 100
    return obj


def satu(name, parts):
    """Menyatukan beberapa obyek jadi satu model."""
    parts = [p for p in parts if p]
    bentuk.select(parts, parts[0])
    if len(parts) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = obj.data.name = name
    return obj


def lipat(p, seed, size=1.0):
    """Lipatan kain: gelombang yang saling membelokkan."""
    x, y, z = p[:, 0] / size, p[:, 1] / size, p[:, 2] / size
    a = np.sin(z * 0.50 + 2.1 * np.sin(y * 0.21 + seed) + 1.7 * np.sin(x * 0.27))
    c = np.sin(y * 0.33 - z * 0.41 + 1.5 * np.sin(x * 0.31 + seed * 2))
    return 0.6 * a + 0.4 * c


def lekuk(s, seed, size=1.0):
    """Celah lipatannya sedikit lebih gelap, seperti kain yang sudah dipakai seharian."""
    return lambda p: np.clip(0.28 - 0.5 * lipat(p, seed, size), 0, 0.75)


def lonjong(profile):
    """Batang yang penampangnya elips: daftar (z, jari-jari depan, jari-jari samping, geser depan)."""
    zs = np.array([r[0] for r in profile], float)
    fine = np.linspace(zs[0], zs[-1], 60)
    cols = []
    for k in (1, 2, 3):
        v = np.interp(fine, zs, [r[k] if len(r) > k else 0.0 for r in profile])
        for _ in range(4):
            v[1:-1] = 0.25 * v[:-2] + 0.5 * v[1:-1] + 0.25 * v[2:]
        cols.append(v)

    def make(p):
        z = p[..., 2]
        rx, ry, cx = (np.interp(z, fine, v) for v in cols)
        d = (np.hypot((p[..., 0] - cx) / rx, p[..., 1] / ry) - 1) * np.minimum(rx, ry)
        return np.maximum(d, np.maximum(zs[0] - z, z - zs[-1]))
    return make


def kotak(s):
    axes = [s.lo[i] + s.voxel * np.arange(s.shape[i]) for i in range(3)]
    return np.stack(np.meshgrid(*axes, indexing="ij"), -1)


def lapis(dasar, name, mat, region, out=0.9, thick=0.55, soft=0.5, tint=None, keep=0.25, **more):
    """Kain tipis yang membungkus bentuk dasarnya, dibatasi region (negatif = di dalam)."""
    s = Soft(dasar.lo, dasar.lo + dasar.voxel * (dasar.shape - 1), dasar.voxel)
    a, b = np.abs(dasar.d - out) - thick, region(kotak(dasar)).astype(np.float32)
    h = np.maximum(soft - np.abs(a - b), 0) / soft
    s.d = (np.maximum(a, b) + h * h * soft * 0.25).astype(np.float32)
    return s.object(name, mat, tint=tint, keep=keep, **more)


def telapak(sandal):
    out, m = [], Model("sandal")
    for side in (-1, 1):
        y = side * 9.6
        s = Soft((-14, y - 9, 0), (20, y + 9, 22), 0.42)
        s.ellipsoid((-4.5, y, 5.6), (5.4, 4.4, 4.2), 0)
        s.ellipsoid((5.5, y + side * 0.4, 4.6), (8.6, 5.0, 3.0), 4)
        s.capsule((-2.5, y, 7), (-3.5, y, 21), 3.9, 4.2, 4)
        for k, (dx, dy, r) in enumerate(((13.2, -3.0, 2.0), (13.6, -0.6, 1.5), (12.9, 1.4, 1.4), (11.9, 3.1, 1.3), (10.6, 4.6, 1.2))):
            s.capsule((dx - 4, y + side * dy * 0.92, 3.8), (dx, y + side * dy, 3.2), r * 1.05, r, 1.2)
        out.append(s.object("kaki", "Kulit", tint=lambda p: 0.45 * ramp(10, 15, p[:, 0]), keep=0.3))
        m.blob((3.2, y + side * 0.6, 1.0), (13.2, 6.2, 1.25), sandal, 2.6, 26, 8)
        for a, b in (((2.0, -5.6, 1.8), (8.6, -1.5, 7.3)), ((0.5, 5.7, 1.8), (8.6, -1.5, 7.3)), ((8.6, -1.5, 7.3), (12.4, -1.8, 1.9))):
            a, b = V(a[0], y + side * a[1], a[2]), V(b[0], y + side * b[1], b[2])
            mid = (a + b) / 2 + V(0.4, side * 0.6 * np.sign(a[1] - y) * side, 1.7)
            m.tube([a, mid, b], 0.8, sandal, 9)
    return out + [m.build(0, save=False)]


def badan(who, join=True):
    st = ORANG[who]
    lo, hi = (-34, -34, 4), (38, 34, 110)
    out = telapak(st["sandal"])
    perut = st["perut"]
    # Bawahan.
    b = Soft(lo, hi, 0.62)
    if st["kaki"] == "kain":
        b.custom(lonjong([(8, 17.5, 18.5), (20, 18.5, 19.5), (40, 19.5, 20.6), (56, 18.5, 20.0), (64, 17.5, 19)]), 0)
        # Wiru: lipatan berjajar di depan, tempat kainnya bertemu.
        ang = lambda p: np.arctan2(p[:, 1], p[:, 0])
        b.bend(lambda p: 1.15 * np.sin(np.clip((ang(p) - 0.05) * 21, -9.4, 9.4)) * np.exp(-((ang(p) - 0.12) / 0.34) ** 2) * ramp(60, 46, p[:, 2]) + 0.85 * np.sin(ang(p) * 6 + 1.3 * np.sin(p[:, 2] * 0.07)) * ramp(58, 14, p[:, 2]) + 0.22 * lipat(p, 2.0))
    else:
        low = 30 if st["kaki"] == "pendek" else 11
        b.custom(lonjong([(44, 15, 18.5), (54, 17.5, 19.5), (64, 17.0, 19)]), 0)
        for side in (-1, 1):
            b.capsule((0, side * 8.6, 50), (0.6, side * 9.6, low), 9.4, 8.2 if low > 20 else 7.2, 5, flat=False)
        b.custom(lambda p: low - p[..., 2], 0.7, "cut")
        b.bend(lambda p: 0.42 * lipat(p, 3.0, 0.9) + 0.45 * np.sin(p[:, 2] * 1.1 + 0.4 * p[:, 1]) * ramp(low + 13, low, p[:, 2]))
        if low > 20:
            for side in (-1, 1):
                k = Soft((-12, side * 9.6 - 9, 14), (12, side * 9.6 + 9, 42), 0.5)
                k.chain([(0.4, side * 9.6, 40), (1.0, side * 9.6, 29), (-1.8, side * 9.6, 16)], [5.6, 5.3, 4.2], 2)
                k.ellipsoid((3.6, side * 9.6, 29.5), (2.6, 3.4, 3.2), 2.5)
                k.ellipsoid((-3.6, side * 9.6, 23.5), (2.8, 3.8, 5.0), 3)
                out.append(k.object("betis", "Kulit", tint=lambda p: 0.5 * np.exp(-((p[:, 2] - 29.5) / 3) ** 2) * (p[:, 0] > 2), keep=0.3))
    more = dict(uv=0.03) if st["bawah"] == "Batik" else {}
    out.append(b.object("bawahan", st["bawah"], tint=lekuk(b, 2.0), keep=0.22, **more))
    # Atasan.
    t = Soft(lo, hi, 0.62)
    t.custom(lonjong([(48 if st["kaki"] == "kain" else 51, 19.6 + perut * 0.25, 21.4, perut * 0.22), (58, 19.0 + perut * 0.4, 20.8, perut * 0.35), (70, 16.6 + perut * 0.45, 19.4, perut * 0.4), (86, 14.6, 19.0, 0.6), (96, 12.0, 17.0, 0), (103, 7.4, 9.2, 0), (107, 6.6, 7.4, 0)]), 0)
    for side in (-1, 1):
        t.ellipsoid((0, side * 16.4, 94.6), (8.0, 7.2, 7.0), 6)
        if who in ("minah", "A", "C", "E"):
            t.ellipsoid((9.6, side * 6.6, 83.5), (6.4, 7.0, 6.4), 7)
    hem = 48 if st["kaki"] == "kain" else 51
    t.custom(lambda p: hem + 1.0 + 0.7 * np.sin(np.arctan2(p[..., 1], p[..., 0]) * 5) - p[..., 2], 0.8, "cut")
    t.bend(lambda p: 0.36 * lipat(p, 1.0) + 0.42 * np.sin(p[:, 2] * 0.9 + 0.35 * np.abs(p[:, 1])) * ramp(64, 52, p[:, 2]) + 0.4 * np.sin((np.abs(p[:, 1]) * 0.6 - p[:, 2] * 0.5)) * ramp(80, 92, p[:, 2]) * ramp(8, 14, np.abs(p[:, 1])))
    out.append(t.object("atasan", st["atas"], tint=lekuk(t, 1.0), keep=0.22))
    dasar = Soft(lo, hi, 0.62)
    dasar.d = np.minimum(b.d, t.d)
    # Kerah dan belahan depan dengan kancing.
    trim = {"minah": "Kain_Emas", "ucup": "Kain_Emas", "darto": "Kain_Putih", "B": "Kain_Putih", "D": "Kain_Putih"}.get(who, "Kain_Putih")
    if who != "ucup" and st["rambut"] != "kerudung":
        out.append(lapis(t, "belahan", st["atas"] if who in ("darto", "B", "D") else trim, lambda p: np.maximum(np.maximum(np.abs(p[..., 1]) - 1.7, hem + 2.5 - p[..., 2]), np.maximum(p[..., 2] - 101, -p[..., 0])), 0.55, 0.5))
        m = Model("kancing")
        for z in np.linspace(hem + 8, 97, 5):
            at = t.front(0, z, 36, axis=0)
            m.ball(at + V(1.2, 0, 0), (0.55, 0.95, 0.95), "Kain_Putih" if trim != "Kain_Putih" else "Kayu_Muda", 12, 7)
        out.append(m.build(0, save=False))
    if st["rambut"] != "kerudung":
        # Kerah yang rebah mengikuti lehernya.
        out.append(lapis(t, "kerah", trim if who != "ucup" else "Kain_Emas", lambda p: np.maximum(np.hypot(p[..., 0] - 0.5, p[..., 1] * 0.92) - 10.6 - 0.10 * p[..., 0], p[..., 2] - 105.4), 0.7, 0.62))
    if who == "minah":
        apron = lambda p: np.maximum(np.maximum(np.abs(p[..., 1]) - (13.5 + 0.06 * (86 - p[..., 2])), np.maximum(24 + 0.012 * p[..., 1] ** 2 - p[..., 2], p[..., 2] - 85)), -p[..., 0])
        out.append(lapis(dasar, "celemek", "Kain_Putih", apron, 1.3, 0.5, tint=lekuk(dasar, 1.0)))
        out.append(lapis(dasar, "saku", "Kain_Merah", lambda p: np.maximum(np.maximum(np.abs(p[..., 1]) - 8.2, np.abs(p[..., 2] - 50) - 5.6 + 0.02 * p[..., 1] ** 2), -p[..., 0]), 2.1, 0.5))
        out.append(lapis(dasar, "tali", "Kain_Putih", lambda p: np.abs(p[..., 2] - 66 + 0.1 * p[..., 0]) - 1.5, 1.35, 0.6))
        out.append(lapis(t, "serbet", "Kain_Emas", lambda p: np.maximum(np.abs(p[..., 1] + 11.5 + 0.05 * (95 - p[..., 2])) - 4.2, 70 + 0.4 * p[..., 0] - p[..., 2]), 1.7, 0.75, tint=lekuk(t, 5.0, 0.6)))
    if who == "ucup":
        out.append(lapis(t, "garis", "Kain_Emas", lambda p: np.abs(p[..., 2] - 74) - 3.0, 0.05, 0.35))
    if who == "darto" or st.get("selendang"):
        mat, lean = ("Sarung_Muda", 0.75) if who == "darto" else (st["selendang"], -0.85)
        band = lambda p: np.abs((p[..., 2] - 77) - lean * p[..., 1]) - 4.6 - 0.7 * np.sin(p[..., 1] * 0.3)
        out.append(lapis(dasar, "selempang", mat, lambda p: band(p) * 0.8, 1.9, 1.0, 1.2, tint=lekuk(dasar, 4.0, 0.45)))
    if st["rambut"] == "kerudung":
        s = Soft((-34, -34, 74), (38, 34, 112), 0.62)
        s.d = np.full(s.shape, 50.0, np.float32)
        s.custom(lonjong([(78, 20.0, 28.5), (88, 19.0, 28.5), (97, 15.5, 24.0), (101, 12.5, 16.0), (104, 11.5, 12.5), (110, 11.0, 11.5)]), 0)
        s.custom(lambda p: 80 + 0.022 * p[..., 1] ** 2 - 0.25 * p[..., 0] - p[..., 2], 0.8, "cut")
        s.bend(lambda p: 0.7 * np.sin(np.arctan2(p[:, 1], p[:, 0]) * 9 + p[:, 2] * 0.12) * ramp(106, 90, p[:, 2]))
        out.append(s.object("kerudung_bawah", st["kerudung"], tint=lekuk(s, 6.0), keep=0.25))
    return satu(nama(who) + "Badan", out) if join else out


def muka(who):
    """Tengkoraknya. Dipakai juga untuk menempelkan alis dan mulut tepat di kulitnya."""
    st = ORANG[who]
    tua = st.get("tua")
    s = Soft(C + V(-26, -28, -28), C + V(28, 28, 26), 0.46)
    s.ellipsoid(C + V(-0.8, 0, 4.0), (19.2, 19.0, 19.4), 0)
    s.ellipsoid(C + V(2.4, 0, -7.4), (15.6, 15.2 + (1.2 if st["perut"] > 4 else 0), 11.8), 9)
    s.ellipsoid(C + V(12.0, 0, -15.0), (5.4, 6.6, 4.2), 6)
    for side in (-1, 1):
        s.ellipsoid(C + V(12.4, side * 9.4, -5.6), (5.4, 6.0, 5.2), 5)
        s.ellipsoid(C + V(18.8, side * EYE_Y, 4.0), (2.6, 4.8, 4.8), 2.4, "sub")
        s.ellipsoid(C + V(-1.0, side * 19.0, -0.6), (3.6, 2.6, 5.4), 1.4)
        s.ellipsoid(C + V(0.6, side * 20.9, -0.4), (2.0, 1.5, 3.4), 1.0, "sub")
    r = st["hidung"]
    nose = C + V(18.4 + 0.15 * r, 0, -2.6)
    s.capsule(C + V(16.6, 0, 3.2), nose + V(-0.8, 0, 0.4), 0.9, r * 0.70, 2.4)
    s.ellipsoid(nose, (r * 0.98, r, r * 0.86), 1.6)
    for side in (-1, 1):
        s.ellipsoid(nose + V(-0.9, side * r * 0.85, -0.45), (r * 0.6, r * 0.54, r * 0.48), 1.0)
        # Kelopak bawah: tempurung tipis yang memangku bola matanya.
        e = EYES + V(0, side * EYE_Y, 0)
        s.custom(lambda p, e=e: np.maximum(np.linalg.norm(p - e, axis=-1) - EYE_R - 0.45, (p[..., 2] - e[2]) + 3.0 - 0.02 * (p[..., 1] - e[1]) ** 2), 0.6, "add", e - 8, e + 8)
        if tua:
            for k in (0, 1):
                a = C + V(15.2 - 1.2 * k, side * (13.6 + 1.0 * k), 2.4 - 2.6 * k)
                s.capsule(a, a + V(-2.6, side * 1.6, 1.0 - 1.6 * k), 0.32, 0.12, 0.5, "sub")
            s.chain([C + V(17.6, side * 5.2, -5.4), C + V(17.2, side * 8.0, -9.0), C + V(14.6, side * 8.8, -12.6)], [0.42, 0.5, 0.2], 0.9, 0.3, "sub")
    if tua:
        for k in range(2):
            z = 15.0 + 2.2 * k
            s.chain([C + V(math.sqrt(max(0, 18.6 ** 2 - y * y - (z - 4) ** 2 * 0.95)) - 0.3, y, z + 0.4 * math.sin(y)) for y in np.linspace(-6, 6, 7)], [0.12, 0.3, 0.36, 0.36, 0.36, 0.3, 0.12], 0.6, 0.0, "sub")
    s.capsule(NECK + V(-1.5, 0, -4), C + V(-1.0, 0, -9), 7.0, 6.6, 3)
    return s, nose, r


def rambut(who, s):
    st = ORANG[who]
    kind, out = st["rambut"], []
    mat = "Bulu_Putih" if st.get("tua") else "Rambut"
    h = Soft(C + V(-40, -34, -26), C + V(38, 34, 34), 0.5)
    if kind == "sanggul":
        h.ellipsoid(C + V(-1.8, 0, 4.6), (20.4, 20.4, 20.4), 0)
        h.ellipsoid(C + V(20.5, 0, -4.5), (17.0, 21.0, 21.0), 2.0, "sub")
        h.custom(lambda q: (C[2] - 9.0) - q[..., 2] + 0.35 * q[..., 0], 1.6, "cut")
        for side in (-1, 1):
            h.ellipsoid(C + V(0.5, side * 21.0, -2.0), (4.6, 4.0, 7.0), 1.0, "sub")
        bun = C + V(-23.5, 0, 3.0)
        h.ellipsoid(bun, (8.4, 10.8, 9.6), 2.0)
        # Disisir ke belakang: alurnya semua menuju gelungnya, dan gelungnya sendiri melingkar.
        h.bend(lambda q: np.where(q[:, 0] > bun[0] + 6, 0.26 * np.sin(np.arctan2(q[:, 1], q[:, 2] - bun[2] + 4) * 34), 0.42 * np.sin(np.hypot(q[:, 1], q[:, 2] - bun[2]) * 2.1 + np.arctan2(q[:, 1], q[:, 2] - bun[2]))))
        out.append(h.object("rambut", mat, keep=0.35))
        m = Model("tusuk")
        m.tube([bun + V(-5, -15, 6), bun + V(-6, 14, -1)], 0.75, "Logam", 9)
        m.ball(bun + V(-6, 15, -1.4), (1.7, 1.7, 1.7), "Kain_Merah", 14, 9)
        for side in (-1, 1):
            m.ball(C + V(0.4, side * 21.8, -6.6), (1.1, 1.0, 1.7), "Kain_Emas", 12, 8)
        out.append(m.build(0, save=False))
    elif kind in ("pendek", "topi"):
        h.ellipsoid(C + V(-1.8, 0, 5.0), (20.2, 20.2, 20.2), 0)
        h.ellipsoid(C + V(20.0, 0, -5.5), (17.0, 21.0, 20.0), 1.6, "sub")
        h.custom(lambda q: (C[2] - 7.0) - q[..., 2] + 0.35 * q[..., 0], 1.2, "cut")
        for side in (-1, 1):
            h.ellipsoid(C + V(0.5, side * 21.0, -2.0), (4.8, 4.0, 7.2), 1.0, "sub")
        # Helai pendek berlapis, tidak pernah rata seperti helm.
        for row, (high, count, spread) in enumerate(((21.0, 9, 1.9), (15.5, 17, 2.45), (8.5, 17, 2.1), (1.5, 15, 1.75))):
            for i in range(count):
                a = math.pi + (i / (count - 1) * 2 - 1) * spread + 0.06 * math.sin(i * 5.1 + row)
                wide = math.sqrt(max(0.03, 1 - ((high - 5.0) / 20.2) ** 2))
                at = lambda z, o: C + V(-1.8 + math.cos(a) * (20.2 * math.sqrt(max(0.03, 1 - ((z - 5.0) / 20.2) ** 2)) + o), math.sin(a + 0.08 * math.sin(i * 3.3)) * (20.2 * math.sqrt(max(0.03, 1 - ((z - 5.0) / 20.2) ** 2)) + o), z)
                drop = 7.0 + 1.6 * math.sin(i * 2.7 + row)
                h.chain([at(high, 0.0), at(high - drop * 0.5, 0.7), at(high - drop, 1.5 + 0.5 * math.sin(i * 4.3))], [2.0, 1.7, 0.4], 0.5, 0.1)
        if kind == "pendek":
            for i in range(7):
                y = -11 + i * 3.6
                h.chain([C + V(8, y * 0.7, 23.0), C + V(15.5, y * 0.95 + 1.0, 20.0), C + V(18.2, y + 2.6, 14.2 + 0.9 * math.sin(i * 2.1))], [2.4, 2.1, 0.4], 0.6, 0.2)
        out.append(h.object("rambut", mat, keep=0.3))
        if kind == "topi":
            k = Soft(C + V(-40, -26, 6), C + V(26, 26, 30), 0.5)
            k.ellipsoid(C + V(-1.8, 0, 7.6), (21.8, 21.8, 19.0), 0)
            k.custom(lambda q: C[2] + 12.2 + 0.12 * q[..., 0] - q[..., 2], 0.8, "cut")
            base = k.d.copy()
            k.custom(lambda q: np.maximum((np.hypot((q[..., 0] + 21) / 17.0, q[..., 1] / 15.5) - 1) * 15, np.abs(q[..., 2] - C[2] - 11.4 - 0.10 * (q[..., 0] + 20) + 0.012 * q[..., 1] ** 2) - 0.8), 1.0)
            k.bend(lambda q: -0.42 * np.exp(-(np.sin(np.arctan2(q[:, 1], q[:, 0] + 1.8) * 3) * 6) ** 2) * ramp(C[2] + 13, C[2] + 15, q[:, 2]))
            out.append(k.object("topi", "Kain_Biru", tint=lekuk(k, 3.0, 0.7), keep=0.3))
            m = Model("kancing_topi")
            m.ball(C + V(-1.8, 0, 26.8), (1.7, 1.7, 1.2), "Kain_Emas", 14, 8)
            for a in (-1.3, -0.45, 0.45):
                p = s.front(12.2 + a, C[2] - 7.4 + 1.1 * a, 40, axis=0)
            rows = [[tuple(s.front(y, C[2] - 6.6 + w + 0.5 * (y - 11.5), 40, axis=0) + V(0.32, 0, 0)) for y in np.linspace(8.6, 14.6, 9)] for w in (-1.2, 0, 1.2)]
            m.sheet(rows, "Luka")
            out.append(m.build(0, save=False))
    elif kind in ("peci", "caping"):
        h.ellipsoid(C + V(-1.8, 0, 3.0), (20.1, 20.1, 19.2), 0)
        h.ellipsoid(C + V(19.0, 0, -4.5), (17.0, 21.0, 21.5), 1.6, "sub")
        h.custom(lambda q: (C[2] - 7.5) - q[..., 2] + 0.4 * q[..., 0], 1.2, "cut")
        for side in (-1, 1):
            h.ellipsoid(C + V(0.5, side * 21.0, -2.0), (4.8, 4.0, 7.2), 1.0, "sub")
        h.bend(lambda q: 0.3 * np.sin(np.arctan2(q[:, 1], q[:, 0] + 1.8) * 40 + q[:, 2] * 0.3))
        out.append(h.object("rambut", mat, keep=0.3))
        if kind == "peci":
            k = Soft(C + V(-26, -26, 4), C + V(26, 26, 36), 0.5)
            k.custom(lambda q: np.maximum((np.hypot((q[..., 0] + 1.6) / (20.6 - 0.10 * (q[..., 2] - C[2] - 10)), q[..., 1] / (20.4 - 0.16 * (q[..., 2] - C[2] - 10))) - 1) * 20, np.maximum(C[2] + 13.0 - 0.10 * q[..., 0] - q[..., 2], q[..., 2] - C[2] - 27.5 + 0.004 * q[..., 1] ** 2 * 2)), 1.2)
            k.bend(lambda q: -0.35 * np.exp(-((q[:, 2] - C[2] - 24.6) / 0.6) ** 2) - 0.8 * np.exp(-(q[:, 1] / 1.8) ** 2) * ramp(C[2] + 25, C[2] + 27.5, q[:, 2]))
            out.append(k.object("peci", "Hitam_Kain", keep=0.3))
        else:
            # Caping anyaman, tertekuk sedikit di tepinya, dengan tali di dagu.
            m = Model("caping")
            n, prof = 40, [(0.6, 40.5), (6, 37.2), (14, 31.4), (24, 24.0), (34, 17.0), (41, 12.4), (43, 11.4)]
            for up, order in ((0.0, 1), (-1.0, -1)):
                part = m.begin(kind="sheet", size=0)
                for (r0, z0), (r1, z1) in zip(prof, prof[1:]):
                    for i in range(n):
                        pt = lambda r, z, i: (C[0] - 1 + r * math.cos(math.tau * i / n), r * math.sin(math.tau * i / n), C[2] + z + up + 0.7 * math.sin(3 * math.tau * i / n) * (r / 43) ** 2)
                        q = [pt(r0, z0, i), pt(r1, z1, i), pt(r1, z1, i + 1), pt(r0, z0, i + 1)]
                        m.poly(q[::order], "Rotan", part)
            for r, z, w in ((43, 11.0, 0.9), (30, 19.4, 0.5), (16, 29.6, 0.5)):
                m.tube([(C[0] - 1 + r * math.cos(a), r * math.sin(a), C[2] + z + 0.7 * math.sin(3 * a) * (r / 43) ** 2) for a in np.linspace(0, math.tau, 41)], w, "Bambu", 8)
            for side in (-1, 1):
                m.tube([C + V(1, side * 21, 19), C + V(3.0, side * 21.0, 3), C + V(6.5, side * 15.0, -13), C + V(8.5, 0, -20)], 0.5, "Kain_Merah", 7)
            out.append(m.build(0, save=False))
    elif kind == "kerudung":
        h.ellipsoid(C + V(-2.0, 0, 3.4), (21.8, 21.6, 22.0), 0)
        h.ellipsoid(C + V(0, 0, -11.0), (19.0, 19.0, 12.5), 8)
        h.ellipsoid(C + V(-1, 0, -22), (13, 13.5, 8), 6)
        h.ellipsoid(C + V(20.0, 0, -1.8), (13.5, 16.6, 17.8), 1.8, "sub")
        h.custom(lambda q: C[2] - 25 - q[..., 2], 0.5, "cut")
        way = lambda q: np.arctan2(q[:, 1], q[:, 0] - 12)
        h.bend(lambda q: 0.5 * np.sin(np.hypot(q[:, 1] * 0.95, q[:, 2] - C[2] + 1) * 1.0 + 0.7 * np.sin(q[:, 0] * 0.25)) * ramp(14, 6, q[:, 0]) + 0.35 * lipat(q, 5.0, 0.8))
        out.append(h.object("kerudung", st["kerudung"], tint=lekuk(h, 5.0, 0.8), keep=0.3))
    if st.get("kumis") or st.get("kumis_hitam"):
        big = 1.0 if st.get("kumis") else 0.62
        k = Soft(C + V(8, -16, -18), C + V(26, 16, 2), 0.3)
        for side in (-1, 1):
            for i in range(7):
                t = i / 6
                a = s.front(side * (0.7 + 5.0 * t), C[2] - 6.6 + 0.5 * t, 40, axis=0)
                b = s.front(side * (2.6 + 8.6 * t * big + 1.2), C[2] - 9.6 - 1.6 * t * big, 40, axis=0)
                k.chain([a + V(0.5, 0, 0), (a + b) / 2 + V(1.5 * big + 0.3, 0, 0.4), b + V(0.7, 0, 0)], [1.3 * big, 1.45 * big, 0.3], 0.5, 0.2)
        out.append(k.object("kumis", "Bulu_Putih" if st.get("tua") else "Rambut", keep=0.35))
    return out


def kepala(who, join=True):
    s, nose, r = muka(who)
    blush = lambda p: 0.75 * np.maximum(*[np.exp(-(((p[:, 1] - side * 11.0) / 4.0) ** 2 + ((p[:, 2] - C[2] + 5.4) / 3.0) ** 2)) for side in (-1, 1)]) * (p[:, 0] > 4) \
        + 0.45 * np.exp(-(np.linalg.norm(p - nose - V(1, 0, 0), axis=1) / (r + 0.8)) ** 2) + 0.4 * (np.abs(p[:, 1]) > 19.2)
    out = [s.object("wajah", "Kulit", tint=blush, keep=0.32), *rambut(who, s)]
    if who == "minah":
        m = Model("tahi_lalat")
        m.ball(s.front(-8.4, C[2] - 9.6, 40, axis=0), (0.5, 0.75, 0.75), "Hitam", 10, 7)
        out.append(m.build(0, save=False))
    if who == "D":
        # Kacamata Pak Surya.
        m = Model("kacamata")
        for side in (-1, 1):
            m.tube([(22.0, side * EYE_Y + 6.6 * math.cos(a), EYES[2] + 6.0 * math.sin(a)) for a in np.linspace(0, math.tau, 29)], 0.6, "Hitam", 9)
            m.tube([(21.8, side * 14.4, EYES[2] + 1), (14, side * 19.8, EYES[2] + 1.4), (0, side * 21.0, EYES[2] + 0.6)], 0.5, "Hitam", 8)
        m.tube([(22.2, -1.6, EYES[2] + 1), (23.0, 0, EYES[2] + 1.8), (22.2, 1.6, EYES[2] + 1)], 0.55, "Hitam", 8)
        out.append(m.build(0, save=False))
    return shifted(satu(nama(who) + "Kepala", out), NECK) if join else out


def mata():
    """Kedua bola mata. Titik asalnya di poros yang sama dengan kelopaknya."""
    m = Model("SM_WargaMata")
    for side in (-1, 1):
        e = EYES + V(0, side * EYE_Y, 0)
        look = V(1, -side * 0.09, -0.02)
        look /= np.linalg.norm(look)
        right = np.cross(look, V(0, 0, 1))
        right /= np.linalg.norm(right)
        up = np.cross(right, look)
        part = m.begin("turned", center=e, size=0)
        m.parts[part]["axis"] = 0
        angles = np.radians([0, 10, 19, 27, 34, 37.5, 48, 62, 80, 100])
        for lo, hi in zip(angles, angles[1:]):
            mid = np.degrees((lo + hi) / 2)
            for i in range(32):
                low = np.sin(math.tau * (i + 0.5) / 32) < -0.2
                mat = "Hitam" if mid < 18 or 34 < mid < 37.5 else ("Iris_Terang" if low else "Iris") if mid < 34 else "Mata"
                pt = lambda t, a: tuple(e + EYE_R * (np.cos(t) * look + np.sin(t) * (np.cos(a) * right + np.sin(a) * up)))
                a0, a1 = math.tau * i / 32, math.tau * (i + 1) / 32
                m.poly([pt(lo, a0), pt(hi, a0), pt(hi, a1), pt(lo, a1)], mat, part)
        m.ball(e + V(EYE_R - 0.85, -side * 0.45 + 1.2, 1.5), (0.45, 0.85, 0.95), "Kilau", 12, 8)
    return shifted(m.build(0, save=False), EYES)


def kelopak():
    """Kelopak atas kedua mata, diputar turun mengitari poros Y waktu berkedip. Tepinya di arah lurus ke depan."""
    m = Model("SM_WargaKelopak")
    r = EYE_R + 0.42
    for side in (-1, 1):
        e = EYES + V(0, side * EYE_Y, 0)
        at = lambda turn, wide, rr=r: tuple(e + rr * V(math.cos(wide) * math.cos(turn), math.sin(wide), math.cos(wide) * math.sin(turn)))
        m.sheet([[at(t, w) for w in np.linspace(-1.5, 1.5, 17)] for t in np.linspace(0, 2.7, 15)], "Kulit")
        m.tube([at(0.0, w, r + 0.1) for w in np.linspace(-1.35, 1.35, 15)], 0.62 * np.sqrt(np.clip(1.05 - np.linspace(-1, 1, 15) ** 2, 0.06, 1)), "Hitam", 9)
    return shifted(m.build(0, save=False), EYES)


def tempat(who):
    """Titik alis kanan dan mulutnya di kulit."""
    s, _, _ = muka(who)
    return s, s.front(EYE_Y + 0.4, C[2] + 10.4, 40, axis=0), s.front(0, C[2] - 11.2, 40, axis=0)


def alis(who):
    st = ORANG[who]
    s, at, _ = tempat(who)
    thick = st["alis"] * 1.25
    pts = []
    for t in np.linspace(-1, 1, 11):
        pts.append(s.front(at[1] + 5.2 * t, at[2] + 1.3 * (1 - t * t) - 0.5 * t, 40, axis=0) + V(0.45, 0, 0) - at)
    m = Model(nama(who) + "Alis")
    m.tube(pts, thick * np.array([0.7, 0.95, 1.08, 1.12, 1.1, 1.05, 1.0, 0.9, 0.75, 0.55, 0.28]), "Bulu_Putih" if st.get("tua") else "Rambut", 10)
    return m.build(0, save=False)


def mulut(who):
    s, _, at = tempat(who)
    wide, curve = (5.6, 2.2) if who != "darto" else (4.6, 1.4)
    pts = [s.front(wide * t, at[2] - 1.1 + curve * t * t, 40, axis=0) + V(0.15, 0, 0) - at for t in np.linspace(-1, 1, 19)]
    m = Model(nama(who) + "Mulut")
    m.tube(pts, 0.62 * np.sqrt(np.clip(1.08 - np.linspace(-1, 1, 19) ** 2, 0.08, 1)), "Mulut_Warga", 10)
    return m.build(0, save=False)


def mulut_buka(who):
    s, _, at = tempat(who)
    q = Soft(at + V(-8, -9, -9), at + V(6, 9, 8), 0.3)
    q.ellipsoid(at + V(-0.6, 0, -0.8), (1.6, 5.0, 4.2), 0)
    q.custom(lambda p: p[..., 2] - at[2] - 1.6 - 0.03 * p[..., 1] ** 2, 0.8, "cut")
    lips = q.object("rongga", "Mulut_Dalam", tint=lambda p: ramp(at[2] - 1.6, at[2] - 3.6, p[:, 2]), keep=0.5)
    m = Model("gigi")
    if who == "ucup":
        # Gigi depannya tinggal satu.
        m.blob(at + V(0.8, -1.6, 0.6), (0.5, 1.25, 1.3), "Putih", 4, 14, 8)
    else:
        m.blob(at + V(0.7, 0, 0.9), (0.5, 3.0, 0.9), "Putih", 4, 18, 8)
    return shifted(satu(nama(who) + "MulutBuka", [lips, m.build(0, save=False)]), at)


def tangan(s, wrist, along, palm, side, size=1.0, curl=24.0, spread=1.0):
    """Tangan berjari lima di ujung lengan. palm = arah hadap telapaknya. Mengembalikan tengah genggamannya."""
    d = V(*along) / np.linalg.norm(along)
    n = V(*palm) - d * np.dot(palm, d)
    n /= np.linalg.norm(n)
    b = np.cross(n, d) * side
    b = b if np.dot(b, V(1, 0, 0.2)) > 0 else -b
    w = V(*wrist)
    s.capsule(w - d * 2, w + d * 2, 2.9 * size, 2.9 * size, 2)
    knuckles = []
    for k, (off, long_, r) in enumerate(((3.1, 0.95, 1.32), (1.1, 1.05, 1.36), (-0.9, 1.0, 1.32), (-2.8, 0.82, 1.18))):
        a = w + (d * 7.0 + b * off * spread) * size
        s.capsule(w + (d * 1.5 + b * off * 0.55) * size, a, 2.0 * size, 1.75 * size, 1.6)
        pts, turn = [a], 0.0
        for seg in (3.3, 2.7, 2.2):
            turn += math.radians(curl)
            pts.append(pts[-1] + (d * math.cos(turn) + n * math.sin(turn)) * seg * long_ * size)
        s.chain(pts, [r * size * q for q in (1.12, 1.05, 1.0, 0.9)], 0.5, 0.25)
        knuckles.append(a)
    t0 = w + (d * 2.2 + b * 2.6) * size
    bend = math.radians(curl) * 0.6
    t1 = t0 + (b * 0.62 + d * 0.72 + n * (0.25 + 0.4 * math.sin(bend))) * 3.4 * size
    t2 = t1 + (b * (0.30 - 0.5 * math.sin(bend)) + d * 0.80 + n * (0.3 + 0.7 * math.sin(bend))) * 3.0 * size
    s.capsule(w + (d * 0.5 + b * 1.2) * size, t0, 2.2 * size, 1.8 * size, 1.6)
    s.chain([t0, t1, t2], [1.7 * size, 1.5 * size, 1.2 * size], 0.8, 0.3)
    return w + (d * 8.6 + n * 3.0) * size


def lengan_bentuk(who, side, points, along, palm, curl=24.0):
    """Lengan lengkap lewat bahu, siku, dan pergelangan. Mengembalikan obyeknya dan titik genggamnya."""
    st = ORANG[who]
    a, e, w = (V(*p) for p in points)
    pts = np.array([a, e, w, w + V(*along) / np.linalg.norm(along) * 18])
    lo, hi = pts.min(0) - 14, pts.max(0) + 14
    out = []
    short = st["lengan"] == "pendek"
    k = Soft(lo, hi, 0.4)
    k.capsule(a + (e - a) * 0.4, e, 4.6, 4.2, 0)
    k.capsule(e, e + (w - e) * 0.4, 4.2, 4.3, 2)
    k.capsule(e + (w - e) * 0.4, w, 4.3, 2.9, 2)
    grip = tangan(k, w, along, palm, side, 1.0 if who != "ucup" else 0.9, curl)
    if not short:
        cut = w - (w - e) * 0.42
        way = (w - e) / np.linalg.norm(w - e)
        k.custom(lambda p: (cut - p) @ way, 0.3, "cut")
    tip = w + V(*along) / np.linalg.norm(along) * 13
    out.append(k.object("kulit", "Kulit", tint=lambda p: 0.4 * np.clip(1 - np.linalg.norm(p - tip, axis=1) / 7, 0, 1), keep=0.3))
    s = Soft(lo, hi, 0.5)
    s.ellipsoid(a, (7.0, 6.6, 6.8), 0)
    end = a + (e - a) * 0.78 if short else e + (w - e) * 0.80
    if short:
        s.capsule(a, end, 6.6, 6.9, 3, flat=False)
        way = (e - a) / np.linalg.norm(e - a)
    else:
        s.capsule(a, e, 6.5, 5.6, 3)
        s.capsule(e, end, 5.6, 5.0 if who != "darto" else 5.8, 2.5)
        way = (w - e) / np.linalg.norm(w - e)
    s.custom(lambda p: (p - end) @ way, 0.6, "cut")
    bone = lambda p: (p - e) @ way
    s.bend(lambda p: 0.36 * lipat(p, 2.0 + side, 0.6) + 0.42 * np.sin(bone(p) * 1.15 + 0.8 * np.sin(p[:, 0] * 0.4)) * np.exp(-(np.linalg.norm(p - e, axis=1) / 9) ** 2))
    base = s.d.copy()
    # Manset: kelim tebal di ujungnya.
    q = kotak(s)
    s.d = np.where(np.abs((q - end) @ way + 1.6) < 1.5, np.minimum(s.d, np.maximum(base - 0.45, (q - end) @ way)), s.d).astype(np.float32)
    out.append(s.object("lengan", st["atas"], tint=lekuk(s, 2.0 + side, 0.6), keep=0.25))
    return out, grip


def lengan(who, side):
    """side 1 kanan, -1 kiri. Titik asal di bahu, tangannya menggantung ke bawah dengan siku sedikit menekuk."""
    holds = (who, side) in (("minah", 1), ("ucup", -1), ("darto", 1))
    parts, grip = lengan_bentuk(who, side, ((0, 0, 0), (-1.6, side * 2.6, -20), (3.4, side * 3.4, -36)), (0.22, 0, -1), (0.1, -side, 0), 62 if holds else 24)
    m = Model("pegangan")
    if who == "minah" and side > 0:
        d = V(-0.79, 0.05, -0.6) / np.linalg.norm((0.79, 0.05, 0.6))
        m.tube([grip - d * 9, grip, grip + d * 14, grip + d * 31], [1.0, 1.15, 1.0, 1.05], "Kayu", 12)
        m.blob(grip + d * 36, (5.2, 3.8, 5.6), "Kayu_Muda", 2.3, 22, 12)
    if who == "ucup" and side < 0:
        # Gulungan benang layangan.
        m.lathe([(0, -7), (6.4, -7), (6.8, -6.4), (6.4, -5.6), (3.0, -4.6), (3.0, 4.6), (6.4, 5.6), (6.8, 6.4), (6.4, 7), (0, 7)], "Kayu_Muda", 28, tuple(grip + V(5.0, 0, -1)), 1)
        m.lathe([(4.6, -4.6), (5.4, -2), (5.0, 0), (5.5, 2), (4.6, 4.6)], "Kain_Putih", 28, tuple(grip + V(5.0, 0, -1)), 1)
        print("GULUNGAN", grip + V(5.0, 0, -1))
    if who == "darto" and side > 0:
        # Senter kuningan yang tidak pernah jauh dari tangannya.
        g = grip - V(6, 0, 0)
        m.lathe([(0, 0), (2.3, 0.2), (2.7, 1.2), (2.7, 14), (3.0, 14.6), (3.0, 16), (4.8, 20.5), (5.2, 21), (5.2, 24.4), (4.5, 24.6), (4.4, 23.4)], "Logam", 28, tuple(g), 0)
        m.ball(g + V(23.4, 0, 0), (0.8, 4.4, 4.4), "Jendela_Senja", 20, 9)
    if m.parts:
        parts.append(m.build(0, save=False))
    return satu(f"{nama(who)}Lengan{'Kanan' if side > 0 else 'Kiri'}", parts)


# Letak bahu, siku, pergelangan, arah tangan, arah telapak, tekuk jari, untuk tiap sikap warga yang diam.
SIKAP = {
    "bawa": {1: ((3, 24, 75), (20, 17, 74), (0.9, -0.4, 0.15), (0, -0.3, 1), 30), -1: ((3, -24, 75), (20, -17, 74), (0.9, 0.4, 0.15), (0, 0.3, 1), 30)},
    "pinggang": {1: ((-5, 34, 78), (2, 25, 62), (0.75, -0.75, -0.2), (0.1, -1, -0.2), 26), -1: ((-1, -23, 74), (5, -24, 58), (0.2, 0, -1), (0.1, 1, 0), 24)},
    "depan": {1: ((1, 25, 76), (17, 12, 68), (0.35, -0.9, -0.1), (-1, 0, -0.2), 30), -1: ((1, -25, 76), (15.5, -11, 67), (0.3, 0.95, 0.0), (-1, 0, -0.1), 30)},
    "lambai": {1: ((6, 33, 88), (10, 36, 107), (0.1, 0.15, 1), (1, 0, 0), 10), -1: ((-1, -23, 74), (6, -23, 59), (0.25, 0.1, -1), (0.1, 1, 0), 24)},
}


def lengan_diam(who):
    out, m = [], Model("bawaan")
    for side in (1, -1):
        e, w, along, palm, curl = SIKAP[ORANG[who]["tangan"]][side]
        parts, grip = lengan_bentuk(who, side, (SHOULDER * V(1, side, 1), e, w), along, palm, curl)
        out += parts
    if who == "A":
        # Tampah berisi pisang dan sayur.
        m.lathe([(0, 78.5), (17, 78.5), (20, 80), (21.5, 84), (20.4, 84), (19, 81), (16.5, 79.8), (0, 79.8)], "Rotan", 34, (32, 0, 0))
        for k in range(4):
            m.tube([(24 + k * 3.6, -9, 82), (26 + k * 3.6, -4, 85.4), (26 + k * 3.6, 3, 85.6), (24 + k * 3.6, 8, 83)], [0.9, 2.1, 2.1, 0.7], "Kain_Emas", 10)
        for p, r in (((40, 7, 83.5), 4.2), ((42, -6, 83.2), 3.8), ((30, 11, 83), 3.4)):
            m.ball(p, (r, r, r * 0.86), "Apel" if r > 4 else "Sandal_Hijau", 18, 12)
    if who == "F":
        m.lathe([(0, 77), (5.0, 77), (5.8, 78), (6.2, 86), (5.8, 86), (5.2, 79), (0, 79)], "Kaleng", 26, (27, 0, 0))
        m.tube([(27, 6, 84), (27, 10, 83), (27, 10, 79), (27, 6, 78.6)], 0.8, "Kaleng", 9)
    if m.parts:
        out.append(m.build(0, save=False))
    return out


def pasang(who, buka=0.98):
    """Mata, kelopak, alis, dan mulut yang sudah menempel, untuk warga yang tidak bergerak."""
    out = []
    eyes, lids = mata(), kelopak()
    put(eyes, EYES), put(lids, EYES, (0, -(-38 + 72 * buka), 0))
    _, brow, lips = tempat(who)
    for side in (1, -1):
        a = alis(who)
        put(a, brow * (1, -side, 1), size=(1, side, 1))
        out.append(a)
    smile = mulut(who)
    put(smile, lips)
    out += [eyes, lids, smile]
    for o in out:
        bentuk.select([o])
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return out


def warga_diam(who):
    head = kepala(who)
    put(head, NECK, (0, 2, 0))
    bentuk.select([head])
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return satu(nama(who), badan(who, False) + [head] + pasang(who) + lengan_diam(who))


def bocah(name, cloth, girl):
    """Anak yang tidur berselimut sarung, jadi jalannya seperti penguin. Kepalanya besar, matanya setengah terpejam."""
    out = []
    ORANG["bocah"] = dict(atas=cloth, bawah=cloth, kaki="kain", rambut="kuncir" if girl else "pendek", sandal="Kayu", perut=0.0, lengan="panjang", alis=0.7, hidung=2.1)
    size, top = 0.98, V(0, 0, 87 - 129 * 0.98)
    head = []
    s, nose, r = muka("bocah")
    s.custom(lambda p: C[2] - 19 - p[..., 2], 0.5, "cut")
    blush = lambda p: 0.9 * np.maximum(*[np.exp(-(((p[:, 1] - side * 11.0) / 4.4) ** 2 + ((p[:, 2] - C[2] + 5.4) / 3.4) ** 2)) for side in (-1, 1)]) * (p[:, 0] > 4)
    head.append(s.object("wajah", "Kulit", tint=blush, keep=0.32))
    if girl:
        ORANG["bocah"]["rambut"] = "pendek"
    head += rambut("bocah", s)
    m = Model("pernik")
    if girl:
        k = Soft(C + V(-20, -40, 0), C + V(16, 40, 30), 0.5)
        for side in (-1, 1):
            for i in range(9):
                a = i * math.tau / 9
                k.chain([C + V(-4, side * 19, 15), C + V(-4 + 5 * math.cos(a), side * (24 + 1.5 * math.sin(i * 2.0)), 16 + 5 * math.sin(a)), C + V(-4 + 7.4 * math.cos(a), side * 29, 11 + 6.4 * math.sin(a))], [2.0, 3.0, 0.6], 0.8, 0.2)
            m.lathe([(2.4, -1.3), (3.4, 0), (2.4, 1.3)], "Kain_Emas", 18, tuple(C + V(-4, side * 20, 15)), 1)
        head.append(k.object("kuncir", "Rambut", keep=0.3))
        head.append(m.build(0, save=False))
    head += pasang("bocah", 0.42)
    head = satu("kepala_bocah", head)
    put(head, top, size=(size, size, size))
    bentuk.select([head])
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    out.append(head)
    for side in (-1, 1):
        k = Soft((-8, side * 7 - 7, 0), (18, side * 7 + 7, 12), 0.4)
        k.ellipsoid((3, side * 7, 3.4), (8.4, 4.6, 3.0), 0)
        for j, (dx, dy, rr) in enumerate(((11.2, -2.6, 1.7), (11.6, -0.4, 1.3), (10.9, 1.4, 1.2), (9.9, 2.9, 1.1), (8.6, 4.0, 1.0))):
            k.ellipsoid((dx, side * (7 + dy), 2.6), (rr * 1.2, rr, rr), 1.0)
        out.append(k.object("kaki", "Kulit", tint=lambda p: 0.5 * ramp(8, 12, p[:, 0]), keep=0.35))
    b = Soft((-28, -28, 2), (32, 28, 82), 0.55)
    b.custom(lonjong([(4.5, 18.5, 19.5), (12, 20, 21), (32, 19.5, 20.5), (50, 16.5, 18.5), (60, 14, 16.5), (66, 14.5, 16.5), (72, 14.0, 15.5)]), 0)
    b.ellipsoid((13.5, 2.0, 58), (5.4, 8.0, 6.2), 5)
    b.custom(lambda p: 5.5 + 1.0 * np.sin(np.arctan2(p[..., 1], p[..., 0]) * 5) - p[..., 2], 1.0, "cut")
    b.ellipsoid((3, 0, 74), (12.5, 13.5, 6), 1.5, "sub")
    ang = lambda p: np.arctan2(p[:, 1] - 2, p[:, 0] + 2)
    # Semua lipatannya berkumpul di genggaman di bawah dagu.
    b.bend(lambda p: 0.95 * np.sin(ang(p) * 9 + 0.06 * (60 - p[:, 2])) * ramp(8, 40, p[:, 2]) * ramp(74, 60, p[:, 2]) + 0.5 * np.sin(ang(p) * 5) * ramp(36, 8, p[:, 2]) + 0.35 * lipat(p, 2.0))
    more = dict(uv=0.03) if cloth == "Batik" else {}
    out.append(b.object("selimut", cloth, tint=lekuk(b, 2.0), keep=0.22, **more))
    k = Soft((6, -10, 48), (30, 14, 70), 0.4)
    for j in range(4):
        k.chain([(16.5, -2.6 + j * 2.4, 61.5), (20.4, -2.4 + j * 2.3, 60.6), (20.8, -2.2 + j * 2.3, 57.8)], [1.5, 1.45, 1.2], 0.6, 0.2)
    out.append(k.object("jari", "Kulit", keep=0.35))
    return satu(name, out)


BOCAH = {"SM_BocahA": ("Sarung_Muda", False), "SM_BocahB": ("Batik", False), "SM_BocahC": ("Kain_Merah", True)}


def put(obj, at, turn=(0, 0, 0), size=(1, 1, 1)):
    """at dalam sumbu Blender: Y-nya tercermin, jadi sisi kanan orangnya di Y negatif."""
    from mathutils import Euler, Matrix, Vector
    obj.matrix_world = Matrix.Translation(Vector(at) / 100) @ Euler([math.radians(t) for t in turn]).to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1))


# Naik turunnya alis, miringnya, tinggi mata, dan apakah mulutnya cemberut. Sama dengan Face di RdtFolk.cpp.
FACE = {"biasa": (0, 0, 1.0, False), "marah": (-2.6, -17, 0.86, True), "kaget": (4.6, 6, 1.26, False), "senang": (1.8, 7, 0.8, False), "sedih": (0.4, 16, 0.86, True)}


def whole(who, mood="biasa", talking=False, blink=False, pose=(8, -8)):
    if who not in NAMES:
        return warga_diam(who) if who in ORANG else bocah(who, *BOCAH[who])
    badan(who)
    up, tilt, wide, frown = FACE[mood]
    _, BROW, MOUTH = tempat(who)
    put(kepala(who), NECK)
    put(mata(), EYES)
    put(kelopak(), EYES, (0, -(-38 if blink else min(48, -38 + 76 * wide)), 0))
    for s in (-1, 1):
        put(alis(who), BROW * (1, -s, 1) + (0, 0, up * 0.7), (s * tilt, 0, 0), (1, s, 1))
    if talking or mood == "kaget":
        size = {"kaget": (1, 0.72, 1.25 if talking else 0.8), "marah": (1, 1.05, 0.95), "sedih": (1, 0.75, 0.6)}.get(mood, (1, 1, 0.85))
        put(mulut_buka(who), MOUTH, size=size)
    else:
        put(mulut(who), MOUTH, (180 if frown else 0, 0, 0))
    put(lengan(who, 1), SHOULDER * (1, -1, 1), (-pose[0], 0, 0))
    put(lengan(who, -1), SHOULDER, (-pose[1], 0, 0))


def scene_up(size):
    scene = bpy.context.scene
    potret.dress()
    # Di permainan muka yang membelakangi kamera tidak digambar. Pratinjaunya disamakan, supaya permukaan yang terbalik ketahuan di sini.
    for paint in bpy.data.materials:
        paint.use_backface_culling = True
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
    if who not in NAMES:
        for name in BOCAH if who == "bocah" else (who,):
            bentuk.reset()
            save(bocah(name, *BOCAH[name]) if who == "bocah" else warga_diam(who))
        return
    bentuk.reset()
    save(badan(who))
    save(kepala(who))
    save(alis(who))
    save(mulut(who))
    save(mulut_buka(who))
    _, brow, lips = tempat(who)
    print("LETAK", who, "alis", brow.round(2), "mulut", lips.round(2))
    save(lengan(who, 1))
    save(lengan(who, -1))
    if who == "minah":
        save(mata())
        save(kelopak())


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["semua"]
    for person in (args[1].split(",") if len(args) > 1 else [*list(ORANG), "bocah"]):
        for name, run in (("model", models), ("lihat", look), ("potret", portraits)):
            if args[0] in (name, "semua") and not (run is portraits and person not in NAMES):
                run(person)
    print("SELESAI")
