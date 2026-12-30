"""Tebing dan talang air Kakek di rangkaian 1. Jalurnya dari jalur_talang.py.

Jalankan: E:/Blender/blender.exe --background --python Tools/buat_talang.py -- semua
Semua yang menempel di tebing memakai koordinat GutterOrigin, jadi aktornya tinggal menaruhnya di titik nol.
Benda lepas (celah, tiang, dudukan) menghadap X+ menyusuri talang, Y+ ke kanan, nol di dasar talang.
Letak tumbuhannya ditulis ke Source/RumahDiTangan/RdtGutterPlants.inl.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bentuk
import jalur_talang
from bentuk import Model
from buat_model import leaf_cluster

rng = np.random.default_rng(208)
TAU = 2 * math.pi
RUAS = jalur_talang.semua()
ATAS, BAWAH = jalur_talang.TOP - 6.0, -560.0
JARI, DALAM = 56.0, 40.0  # setengah lebar talang dan dalamnya

# ---- Tanah ----
TITIK = np.concatenate([t["xyz"][::4] for t in RUAS])


def bebas(track, s):
    """Jarak talang dari tanah: menempel di halaman dan di dasar lembah, lebih tinggi di tengah tebing."""
    first = track is RUAS[0]
    high = 95 + 55 * np.sin(s / 610.0) ** 2
    return np.where(first, np.minimum(high, 8 + s * 0.16), high)


_low = np.concatenate([t["xyz"][:, 2] - bebas(t, t["s"]) for t in RUAS])
_all = np.concatenate([t["xyz"] for t in RUAS])
_low4, _all4 = _low[::3], _all[::3]


def lereng(x, y):
    """Penampang tebing jauh dari talangnya. Lembahnya terbuka ke barat, tempat kedua cabangnya berakhir."""
    y = y + np.clip((3600 - x) / 3000, 0, 1.2) * np.clip((y - 2700) / 2000, 0, 1) * 5000
    t = np.clip((y + 250) / 8000.0, 0, 1)
    return ATAS + (BAWAH - ATAS) * (0.35 * t + 0.65 * (t * t * (3 - 2 * t)))


def tanah(x, y):
    x, y = np.atleast_1d(np.asarray(x, float)), np.atleast_1d(np.asarray(y, float))
    out = np.empty(x.shape)
    for k in range(0, len(x), 4000):
        px, py = x[k:k + 4000, None], y[k:k + 4000, None]
        d = np.hypot(px - _all4[None, :, 0], py - _all4[None, :, 1])
        w = 1 / (d + 45) ** 3.2
        far = lereng(px[:, 0], py[:, 0])
        base = (w * _low4[None]).sum(1) / w.sum(1)
        near = d.min(1)
        blend = np.clip((near - 500) / 1900, 0, 1)
        blend = blend * blend * (3 - 2 * blend)
        z = base * (1 - blend) + far * blend
        # Batu berlapis: makin jauh dari talang makin kasar.
        rough = np.clip((near - 90) / 500, 0, 1)
        nx, ny = px[:, 0], py[:, 0]
        z = z + rough * (60 * np.sin(nx * 0.0061 + 1.3 * np.sin(ny * 0.0043)) + 38 * np.sin(ny * 0.0125 + nx * 0.0052) + 20 * np.sin(nx * 0.021 + 2.0 * np.sin(ny * 0.017)))
        # Halaman di atas tetap rata sampai bibirnya, lalu putus.
        edge = np.clip((-ny - 130) / 170, 0, 1) if False else np.clip((-(ny + 150)) / 120, 0, 1)
        z = np.maximum(z * (1 - edge) + ATAS * edge, 0 * z + BAWAH)
        start = (nx < 260) & (ny < 330) & (ny > -400)
        z = np.where(start & (near < 330), ATAS, z)
        # Tidak pernah lebih tinggi dari bawah talang mana pun di dekatnya.
        cone = (_low4[None] + 1.9 * np.maximum(0, d - 85)).min(1)
        out[k:k + 4000] = np.minimum(np.minimum(z, cone), ATAS)
    return out


def garis(lo, hi, step, far, grow=1.28):
    mid = list(np.arange(lo, hi + 1, step))
    left, right, s = [], [], step
    a, b = lo, hi
    while a > lo - far:
        s *= grow
        a -= s
        b += s
        left.append(a)
        right.append(b)
    return np.array(left[::-1] + mid + right)


def tebing():
    m = Model("SM_TebingTalang")
    xs, ys = garis(-900, 9000, 75, 16000), garis(-500, 9100, 75, 9000)
    gx, gy = np.meshgrid(xs, ys, indexing="ij")
    z = tanah(gx.ravel(), gy.ravel()).reshape(gx.shape)
    dx, dy = np.gradient(z, xs, axis=0), np.gradient(z, ys, axis=1)
    steep = np.hypot(dx, dy)
    for _ in range(2):
        soft = np.pad(steep, 1, mode="edge")
        steep = (soft[1:-1, 1:-1] * 2 + soft[:-2, 1:-1] + soft[2:, 1:-1] + soft[1:-1, :-2] + soft[1:-1, 2:]) / 6
    # Titiknya ikut digeser mendatar di tempat curam, supaya tebingnya bergerigi seperti batu dan bukan seperti kain.
    push = np.clip(steep - 0.8, 0, 1.4) * 26
    wx = gx + push * np.sin(z * 0.021 + gy * 0.006)
    wy = gy + push * np.sin(z * 0.017 + gx * 0.008)
    rocky = steep + 0.16 * np.sin(gx * 0.011) * np.sin(gy * 0.013) + 0.07 * np.sin(gx * 0.031 + gy * 0.023) - 0.66 + 1e-6
    parts = {}
    for mat in ("Rumput", "Batu"):
        parts[mat] = m.begin(kind="sheet", size=0)
        m.parts[parts[mat]]["halus"] = True
    for i in range(len(xs) - 1):
        for j in range(len(ys) - 1):
            # Batas batu dan rumput memotong di tengah petaknya, supaya tidak berundak seperti tangga.
            quad = [((wx[a, b], wy[a, b], z[a, b]), rocky[a, b]) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))]
            for mat, sign in (("Batu", 1), ("Rumput", -1)):
                cut = []
                for (p, s), (q, t) in zip(quad, quad[1:] + quad[:1]):
                    if s * sign >= 0:
                        cut.append(p)
                    if (s >= 0) != (t >= 0):
                        k = s / (s - t)
                        cut.append(tuple(p[n] + (q[n] - p[n]) * k for n in range(3)))
                if len(cut) > 2:
                    m.poly(cut, mat, parts[mat])
    return m.build(0)


# ---- Talang ----
def kerangka(track):
    """Titik, arah, dan kanan di tiap titik jalur."""
    p = track["xyz"]
    d = np.gradient(p, axis=0)
    d /= np.linalg.norm(d, axis=1)[:, None]
    # Kanan Unreal: X ke depan, Y ke kanan, Z ke atas.
    right = np.column_stack([-d[:, 1], d[:, 0], np.zeros(len(d))])
    right /= np.linalg.norm(right, axis=1)[:, None]
    return p, d, right, np.cross(d, right)


def talang(index):
    m = Model(f"SM_Talang_{index}")
    track = RUAS[index]
    p, d, right, up = kerangka(track)
    joints = [s for kind, s, _ in track["halang"] if kind == "Joint"]
    cross = [(-JARI, DALAM), (-JARI * 0.97, DALAM * 0.62), (-JARI * 0.80, DALAM * 0.26), (-JARI * 0.48, DALAM * 0.05), (0, 0), (JARI * 0.48, DALAM * 0.05), (JARI * 0.80, DALAM * 0.26), (JARI * 0.97, DALAM * 0.62), (JARI, DALAM)]
    # Lembaran seng tiga meteran yang saling tindih.
    step = 6
    for a in range(0, len(p) - 1, step):
        b = min(a + step, len(p) - 1)
        if b <= a:
            continue
        m.tint = rng.random()
        lift = (a // step) % 2 * 0.9
        rows = [[tuple(p[i] + right[i] * x * (1 + lift * 0.012) + up[i] * (h - lift)) for x, h in cross] for i in range(a, b + 1)]
        m.sheet(rows, "Logam")
        rib = a
        m.tint = rng.random()
        m.tube([tuple(p[rib] + right[rib] * x * 1.07 + up[rib] * (h - 3.5) + d[rib] * 2) for x, h in cross], 3.2, "Kayu", 6)
    m.tint = 0.4
    for side in (-1, 1):
        rail = [tuple(p[i] + right[i] * side * (JARI + 2.5) + up[i] * (DALAM + 1.5)) for i in range(0, len(p) - 1, 2)] + [tuple(p[-1] + right[-1] * side * (JARI + 2.5) + up[-1] * (DALAM + 1.5))]
        m.tube(rail, 3.6, "Bambu", 7)
    # Kaki: dua tiang kayu dan silangnya, turun sampai ke tanah.
    gap = 12
    for i in range(gap // 2, len(p) - 2, gap):
        feet = [p[i] + right[i] * side * (JARI + 14) for side in (-1, 1)]
        floor = tanah([f[0] for f in feet], [f[1] for f in feet])
        tops = [p[i] + right[i] * side * (JARI - 4) + up[i] * 2 for side in (-1, 1)]
        ends = []
        for f, z, t in zip(feet, floor, tops):
            m.tint = rng.random()
            low = np.array((f[0], f[1], z - 25))
            if t[2] - low[2] < 34:
                continue
            m.beam(low, t, 11, 11, "Kayu")
            ends.append((low, t))
        m.beam(p[i] - right[i] * (JARI + 8) - up[i] * 6, p[i] + right[i] * (JARI + 8) - up[i] * 6, 12, 9, "Kayu")
        if len(ends) == 2 and min(t[2] - l[2] for l, t in ends) > 90:
            (l0, t0), (l1, t1) = ends
            m.beam(l0 + (t0 - l0) * 0.35, l1 + (t1 - l1) * 0.86, 7, 5, "Kayu_Muda")
    # Sambungan longgar: gelang karet, tali yang tinggal separuh, dan karat.
    for s in joints:
        i = int(round(s / track["total"] * (len(p) - 1)))
        for off in (-1, 1):
            q = min(max(i + off, 0), len(p) - 1)
            m.tube([tuple(p[q] + right[q] * x * 1.12 + up[q] * (h - 4)) for x, h in cross], 5.5, "Besi", 7)
        m.tube([tuple(p[i] + right[i] * (JARI * 1.1 * math.cos(a)) + up[i] * (8 + 30 * math.sin(a)) + d[i] * 7 * math.sin(a * 5)) for a in np.linspace(math.pi * 0.95, TAU * 1.02, 30)], 1.8, "Rafia", 5)
    return m.build(0.5)


def air():
    """Sisa air hujan di dasar talang."""
    m = Model("SM_AirTalang")
    for track in RUAS:
        p, d, right, up = kerangka(track)
        part = m.begin(kind="sheet", size=0)
        for i in range(len(p) - 1):
            # Airnya mengisi lengkung dasarnya, dan bibirnya naik turun kena sambungan seng.
            a, b = [[tuple(p[k] + right[k] * s * (34 + 3.5 * math.sin(k * 0.7 + s) + 2 * math.sin(k * 1.9 - s)) + up[k] * (5.2 + 0.5 * math.sin(k * 1.3 + 2 * s) + 1.2 * abs(s) ** 4)) for s in (-1, -0.55, 0, 0.55, 1)] for k in (i, i + 1)]
            for e in range(4):
                m.poly([a[e], a[e + 1], b[e + 1], b[e]], "M_Air", part)
    return m.build(0)


# ---- Benda di jalur. Rumah yang dijunjung: setengah lebar 32, dari 145 sampai 189 cm di atas dasar talang ----
def celah():
    """Celah untuk rumah yang miring ke kanan: gigi batu di kiri naik dari bawah, dan bibir batu di kanan turun dari atas."""
    m = Model("SM_TalangCelah")
    slope = math.tan(math.radians(20))
    for i, (y, r) in enumerate(((-66, 27), (-86, 34), (-118, 42))):
        m.tint = rng.random()
        top = 128 - (y + 46) * slope - i * 3
        m.blob((rng.uniform(-6, 6), y, top / 2 - 60), (38 + 5 * i, r, top / 2 + 60), "Batu", 3.4, 16, 12, 0.14)
    for i, (y, r) in enumerate(((58, 24), (84, 32), (122, 40))):
        m.tint = rng.random()
        low = 206 - y * slope + i * 4
        m.blob((rng.uniform(-6, 6), y, low + 62), (36 + 5 * i, r, 62), "Batu", 3.4, 16, 12, 0.14)
    # Batang tua yang rebah di atasnya, menyambung kedua batu, dan tiang batu di kanan yang memikulnya.
    a, b = np.array((4.0, -150.0, 300.0)), np.array((-4.0, 168.0, 196.0))
    m.tube([a + (b - a) * t + (0, 0, 7 * math.sin(t * 9)) for t in np.linspace(0, 1, 12)], [21 - 5 * t for t in np.linspace(0, 1, 12)], "Kulit_Kayu", 12)
    m.tint = 0.3
    m.blob((0, 158, 20), (44, 30, 190), "Batu", 3.4, 16, 14, 0.16)
    m.blob((0, -156, 90), (42, 30, 220), "Batu", 3.4, 16, 14, 0.16)
    for k in range(26):
        y = rng.uniform(-150, 160)
        z = 318 - (y + 150) * 0.33
        leaf_cluster(m, (rng.uniform(-16, 16), y, z), rng.uniform(10, 20), 5, "Daun_Semak")
    for k in range(7):
        y, long = rng.uniform(-30, 130), rng.uniform(14, 34)
        z = 296 - (y + 150) * 0.33
        m.tube([(14 + 3 * math.sin(t * 5), y, z - long * t) for t in np.linspace(0, 1, 5)], 1.0, "Daun_Gelap", 5)
    return m.build(0.4)


def tiang():
    """Tiang tikungan di sisi kanan: ujung dahannya tepat di luar atap rumah yang tegak."""
    m = Model("SM_TalangTiang")
    m.tube([(0, 78, -260), (0, 76, -40), (2, 70, 110), (0, 60, 196), (-2, 62, 268)], [13, 12, 11, 9.5, 8], "Kulit_Kayu", 12)
    m.tube([(0, 62, 188), (-3, 53, 182), (-5, 46.5, 178)], [7, 5.5, 4.2], "Kulit_Kayu", 9)
    m.tube([(0, 62, 246), (14, 92, 274), (20, 118, 282)], [6, 4, 2], "Kulit_Kayu", 8)
    for z in (30, 36, 42):
        m.tube([(13.5 * math.cos(a), 74 + 13.5 * math.sin(a), z) for a in np.linspace(0, TAU, 18)], 2.0, "Rafia", 5)
    m.tube([(0, 70, 36), (0, 58, 40)], 2.2, "Rafia", 5)
    # Kain merah diikat Kakek di tiap tiang tikungan.
    m.sheet([[(9 + 16 * v, 55 + 3 * math.sin(v * 5 + w * 3), 214 - 9 * w - 5 * v * v) for w in np.linspace(0, 1, 4)] for v in np.linspace(0, 1, 7)], "Kain_Merah")
    for k in range(12):
        leaf_cluster(m, (rng.uniform(-10, 26), rng.uniform(60, 120), rng.uniform(262, 292)), rng.uniform(12, 20), 5, "Daun")
    return m.build(0.3)


def dudukan():
    """Dua tiang bercabang di kiri dan kanan talang. Dasar rumah hinggap di atasnya, 141 cm dari dasar talang."""
    m = Model("SM_TalangDudukan")
    for side in (-1, 1):
        m.tint = rng.random()
        y = side * 73
        m.box((-9, y - 9, -120), (9, y + 9, 126), "Kayu")
        m.beam((0, y, 96), (0, side * 24, 139), 9, 9, "Kayu")
        m.box((-26, side * 33 - 12, 133), (26, side * 33 + 12, 139), "Kayu_Muda")
        m.box((-26, side * 33 - 12, 139), (26, side * 33 + 12, 141), "Kain_Merah")
        for z in (16, 90):
            m.box((-11, y - 11, z), (11, y + 11, z + 5), "Besi")
    # Lentera kecil bekas Kakek di tiang kiri, tempat mereka menarik napas.
    m.tube([(0, -78, 126), (0, -96, 138), (0, -104, 128)], 1.6, "Besi", 6)
    m.lathe([(0, 104), (7, 104), (8, 107), (6, 109), (6, 121), (8, 123), (3, 129), (0, 129)], "Besi", 14, (0, -104, 0))
    m.ball((0, -104, 115), (4.6, 4.6, 5.4), "Nyala_Kuning", 12, 8)
    return m.build(0.5)


def kait():
    """Kait besi di sisi kanan dudukan. Porosnya di titik nol, terbuka kalau berputar ke atas."""
    m = Model("SM_TalangKait")
    m.lathe([(0, -4), (4.5, -4), (4.5, 4), (0, 4)], "Besi", 14, axis=0, soft=False)
    m.tube([(0, 0, 0), (0, -3, 12), (0, -9, 21), (0, -17, 23), (0, -21, 18)], [3, 2.8, 2.5, 2.2, 1.6], "Besi", 9)
    m.tube([(0, 0, 0), (0, 14, -5), (0, 27, -8)], [2.6, 2.4, 2.8], "Kayu", 8)
    return m.build(0.2)


def tetes():
    """Air yang merembes dari sambungan longgar, menggantung satu meter di bawahnya."""
    m = Model("SM_TalangTetes")
    for k in range(9):
        y, x, long = rng.uniform(-30, 30), rng.uniform(-9, 9), rng.uniform(50, 105)
        m.tube([(x, y, -long * t) for t in np.linspace(0, 1, 5)], [0.9, 0.7, 0.55, 0.45, 0.2], "Percik", 5)
        m.ball((x, y, -long - 5), (1.3, 1.3, 2.2), "Percik", 7, 5)
    return m.build(0)


def tambalan():
    """Papan bekas tangga yang dipasang Kirana menutup lubang lantai: x -104..204, y -250..250, permukaannya di nol. Satuannya cm rumah."""
    m = Model("SM_PapanTambalan")
    y = -249.0
    while y < 245:
        wide = min(rng.uniform(26, 38), 249 - y)
        m.tint = rng.random()
        a, b = -112 + rng.uniform(-22, 4), 212 + rng.uniform(-4, 24)
        m.box((a, y + 0.6, -0.4), (b, y + wide - 0.6, 3.0), "Kayu_Muda" if rng.random() < 0.4 else "Kayu", grain=0)
        for x in (a + 9, b - 9):
            m.ball((x, y + wide / 2, 3.0), (1.6, 1.6, 0.7), "Besi", 8, 5)
        y += wide
    m.hull((-126, -249, -14), (226, 249, 3.0))
    return m.build(0.5)


def bukit_pohon():
    """Bukit di seberang jurang tempat pohon baikan berdiri. Puncaknya di titik nol."""
    m = Model("SM_BukitPohon")
    part = m.begin(kind="sheet", size=0)
    m.parts[part]["halus"] = True
    radii = [0, 300, 700, 1200, 1800, 2600, 3600, 4800, 6400, 8400, 10800, 14000]
    drop = [0, 6, 40, 150, 420, 1000, 2000, 3300, 4900, 6900, 9400, 13200]

    def titik(k, a):
        """Lerengnya berlekuk seperti punggung bukit, bukan kerucut."""
        far = min(1.0, k / 5)
        r = radii[k] * (1 + far * (0.13 * math.sin(3 * a + 0.4 * k) + 0.07 * math.sin(7 * a + 1.3)))
        z = -drop[k] + far * (radii[k] * 0.05 * math.sin(5 * a + 0.7) + radii[k] * 0.025 * math.sin(11 * a + 2.1))
        return (r * math.cos(a), r * math.sin(a), z)

    rows = [[titik(k, a) for a in np.linspace(0, TAU, 97)[:-1]] for k in range(len(radii))]
    for k, (up_, low) in enumerate(zip(rows, rows[1:])):
        for i in range(96):
            j = (i + 1) % 96
            # Tebing batunya hanya di kaki bukit, di punggung yang curam.
            m.poly([up_[i], up_[j], low[j], low[i]], "Batu" if k > 6 and math.sin(5 * i * TAU / 96 + 0.7) > 0.2 else "Rumput", part)
    return m.build(0)


ENDS = [RUAS[4]["xyz"][-1], RUAS[5]["xyz"][-1]]


def tanaman():
    """Pohon, semak, dan batu di tebingnya, tidak ada yang menghalangi talang."""
    out = []
    kinds = [("SM_Pohon_A", 46, 430, (0.8, 1.3), 0.75), ("SM_Pohon_B", 40, 430, (0.8, 1.3), 0.75), ("SM_Semak_A", 190, 135, (0.8, 1.7), 1.6), ("SM_Semak_B", 190, 135, (0.8, 1.7), 1.6),
             ("SM_Batu_A", 90, 150, (0.9, 2.6), 9), ("SM_Batu_B", 90, 150, (0.9, 2.6), 9)]
    for index, (name, count, clear, size, most) in enumerate(kinds):
        made = tries = 0
        while made < count and tries < 40:
            tries += 1
            n = 700
            x, y = rng.uniform(-2300, 10200, n), rng.uniform(-1500, 9900, n)
            near = np.hypot(x[:, None] - _all4[None, :, 0], y[:, None] - _all4[None, :, 1]).min(1)
            z = tanah(x, y)
            slope = np.hypot(tanah(x + 40, y) - tanah(x - 40, y), tanah(x, y + 40) - tanah(x, y - 40)) / 80
            # Tempat mendarat dan arah kameranya dibiarkan lapang.
            for end in ENDS:
                gap = np.hypot(x - end[0], y - np.clip(y, end[1] + 300, end[1] + 3300))
                near = np.where(gap < (1000 if index < 2 else 620), 0, near)
            fine = (near > clear) & (slope < most) & ~((x < 420) & (np.abs(y) < 420)) & (near < 2600)
            for k in np.flatnonzero(fine):
                if made < count:
                    out.append((index, x[k], y[k], z[k] - (14 if slope[k] > 0.7 else 5), rng.uniform(0, 360), rng.uniform(*size)))
                    made += 1
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "RumahDiTangan", "RdtGutterPlants.inl")
    with open(path, "w", encoding="utf-8", newline="\n") as file:
        file.write("// Dibuat oleh Tools/buat_talang.py: jenis, letak dari GutterOrigin, arah hadap, ukuran. Jangan diubah tangan.\n\n")
        file.write("static const TCHAR* const GutterPlantNames[] = {" + ", ".join(f'TEXT("{k[0]}")' for k in kinds) + "};\n")
        file.write("static const struct { int32 Kind; float X, Y, Z, Yaw, Size; } GutterPlants[] = {\n")
        for k in range(0, len(out), 5):
            file.write("\t" + ", ".join("{%d, %.0f, %.0f, %.0f, %.0f, %.2f}" % o for o in out[k:k + 5]) + ",\n")
        file.write("};\n")
    print("TANAMAN", len(out))


# ---- Loteng dan jari ----
def jari_damar():
    """Empat jari Damar yang mencengkeram ambang jendela, dalam cm rumah. Titik nol di bidang jendela, X+ ke dalam rumah, ambangnya 39 cm di bawah titik nol."""
    s = bentuk.Soft((-420, -110, -125), (75, 100, 70), 2.6)
    # Punggung tangannya tertahan di luar: lebih lebar daripada jendelanya.
    s.ellipsoid((-170, 0, 14), (90, 76, 34), 18)
    s.chain([(-230, 0, 8), (-405, 0, -10)], [42, 50], 22, 6)
    fingers = ((-44, -80, 12.0), (-15, -100, 13.0), (15, -96, 13.0), (44, -72, 11.5))
    for y, tip, r in fingers:
        s.chain([(-130, y * 1.2, 22), (-62, y * 1.04, 20), (4, y, 4), (28, y, -20), (37, y, (tip - 24) * 0.55 - 8), (36, y, tip)], [r + 4, r + 2, r + 2.4, r + 1.6, r + 1.2, r - 1], 3, 1)
    m = Model("SM_JariDamar")
    m.extra.append(s.object("jari", "Kulit", keep=0.35))
    for y, tip, r in fingers:
        m.blob((36 + r - 2.6, y, tip + 5), (3.0, r - 3.6, 10.5), "Kertas", 2.8, 22, 9)
    return m.build(0.4)


def tangan_kirana():
    """Tangan Kirana dan lengan sweternya, seukuran badannya sendiri. Titik nol di bidang jendela, jarinya ke X+."""
    s = bentuk.Soft((-6, -15, -9), (30, 16, 11), 0.42)
    s.capsule((-4, 0, 0), (9, 0, 0), 3.3, 3.6, 0)
    s.ellipsoid((13, 0, 0), (6.2, 6.0, 2.9), 2.5)
    for k, (y, long) in enumerate(((-4.7, 9.0), (-1.6, 11.0), (1.7, 10.4), (4.8, 8.2))):
        s.chain([(16, y * 0.8, 0), (17 + long * 0.45, y * 1.15, 0.7), (17 + long, y * 1.45, -0.4)], [1.75, 1.6, 1.4], 1.2, 0.4)
    s.chain([(9, -4, 0), (13, -9.0, 0.4), (17, -11.6, 0)], [2.0, 1.75, 1.5], 1.4, 0.4)
    m = Model("SM_TanganKirana")
    m.extra.append(s.object("tangan", "Kulit", keep=0.45))
    m.lathe([(0, -46), (8.4, -46), (8.8, -20), (8.2, -2), (8.9, 0.6), (8.4, 3.0), (6.8, 3.2), (6.6, -4), (0, -4)], "Baju_Kirana", 26, (0, 0, 0), 0)
    return m.build(0)


def lampu_jauh():
    """Dua cahaya yang harus terbaca dari seberang lembah: lampu putih kincir dan layar tancap di balai. Layarnya menghadap X+."""
    m = Model("SM_LampuKincir")
    m.ball((0, 0, 0), (62, 62, 62), "Nyala_Putih", 20, 12)
    m.lathe([(0, 60), (92, 34), (96, 30), (0, 46)], "Besi", 24, (0, 0, 20))
    m.tube([(0, 0, 70), (0, 0, 150), (-90, 0, 170), (-90, 0, -700)], 9, "Kayu", 8)
    m.build(0)
    m = Model("SM_LayarTancap")
    m.quad((0, 0, 420), (0, 430, 0), (0, 0, 250), (1, 0, 0), "Nyala_Putih")
    m.quad((-3, 0, 420), (0, 430, 0), (0, 0, 250), (-1, 0, 0), "Kain_Putih")
    for y in (-450, 450):
        m.tube([(0, y, -60), (0, y, 760)], 11, "Kayu", 8)
    m.tube([(0, -470, 690), (0, 470, 690)], 7, "Kayu", 8)
    return m.build(0)


def peta_lampu():
    """Gambar Kakek yang ditempel di dinding loteng: pohon berlampion, kincir berlampu, dan balai. Menghadap X-, tengahnya di nol."""
    m = Model("SM_PetaLampu")
    m.box((-1.2, -46, -32), (0, 46, 32), "Kayu")
    m.box((-1.7, -43, -29), (-1.2, 43, 29), "Kertas")
    at = lambda y, z: (-2.0, y, z)
    line = lambda pts, mat="Besi", r=0.55: m.tube([at(*p) for p in pts], r, mat, 6)
    ring = lambda cy, cz, ry, rz, n=20: [(cy + ry * math.cos(TAU * i / n), cz + rz * math.sin(TAU * i / n)) for i in range(n + 1)]
    line(ring(-26, 6, 12, 9))
    line([(-27, -3), (-27.5, -14)]), line([(-24.5, -3), (-24, -14)])
    for i in range(7):
        m.ball(at(-26 + (i - 3) * 3.6, -4.5 - 1.2 * (i % 2)), (0.8, 1.35, 1.6), "Lampion_Nyala", 10, 7)
    line(ring(2, -6, 9, 9))
    for i in range(6):
        a = TAU * i / 6 + 0.2
        line([(2, -6), (2 + 9 * math.cos(a), -6 + 9 * math.sin(a))], r=0.4)
    m.ball(at(12, 6), (0.8, 2.0, 2.0), "Keramik", 12, 8)
    line([(20, -14), (20, 0), (28, 9), (36, 0), (36, -14), (20, -14)])
    m.quad((-2.3, 28, -5), (0, 5.4, 0), (0, 0, 3.6), (-1, 0, 0), "Keramik")
    line([(28, 13), (26.4, 16), (29.4, 17.6), (27.6, 21)], r=0.5)
    line([(-40, -17), (-14, -21), (8, -18), (40, -20)], "Rotan", 0.45)
    return m.build(0)


MADE = {"jari": jari_damar, "tangan": tangan_kirana, "lampu": lampu_jauh, "peta": peta_lampu, "tebing": tebing, "air": air, "celah": celah, "tiang": tiang, "dudukan": dudukan, "kait": kait, "tetes": tetes, "tambalan": tambalan, "bukit": bukit_pohon, "tanaman": tanaman}
MADE.update({f"talang{i}": (lambda i=i: talang(i)) for i in range(len(RUAS))})
if __name__ == "__main__":
    which = sys.argv[-1]
    bentuk.reset()
    made = {}
    for name, make in MADE.items():
        if which == "semua" or name in which.split(","):
            made[name] = make()
    small = [made[k] for k in ("celah", "tiang", "dudukan", "kait") if made.get(k)]
    if len(small) == 4:
        for k, obj in made.items():
            if obj and obj not in small:
                obj.hide_render = True
        for k, obj in enumerate(small):
            obj.location = (0, -k * 3.6, 0)
        bentuk.preview(os.path.join(bentuk.OUT, "pratinjau_talang.png"), [], (-1150, 540, 260), (0, 540, 110), 40, (2000, 900))
    if which.startswith("tebing"):
        far = (4000, 4000, 1800)
        for index, eye in enumerate(((3500, 17500, 7500), (-5200, 9000, 5200))):
            bentuk.preview(os.path.join(bentuk.OUT, f"pratinjau_tebing{index}.png"), [], eye, far, 40, (1500, 900))
    print("SELESAI")
