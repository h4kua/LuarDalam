"""Membuat keluarga huruf "Perca" untuk game ini: potongan kain bersudut tumpul, titik i berbentuk rumah.

Jalankan: python Tools/buat_huruf.py  (hanya perlu numpy, sekitar 20 detik)
Hasil di Tools/huruf: F_Perca.ttf (kalimat), F_PercaTebal.ttf (judul), F_PercaJahit.ttf (jahitan jelujur di atas huruf tebal).

Tiap huruf ditulis sebagai garis tengah, lalu ditebalkan lewat medan jarak dan diubah ke lengkung kuadrat TrueType.
"""
import math
import os
import struct
import sys

import numpy as np

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "huruf")
os.makedirs(OUT, exist_ok=True)
CAP, MID, DOWN = 700, 500, -190


def L(*p):
    return [np.array(q, float) for q in p]


def A(cx, cy, rx, ry, a0, a1, n=None):
    """Busur elips dari sudut a0 ke a1 (derajat, berlawanan jarum jam)."""
    n = n or max(4, int(abs(a1 - a0) / 12))
    return [np.array((cx + rx * math.cos(math.radians(a)), cy + ry * math.sin(math.radians(a)))) for a in np.linspace(a0, a1, n + 1)]


def J(*parts):
    """Menyambung beberapa potong jadi satu goresan."""
    out = []
    for part in parts:
        out += part if not out else [q for q in part if np.linalg.norm(q - out[-1]) > 1]
    return out


def DOT(x, y):
    return ("titik", x, y)


def HOME(x, y):
    return ("rumah", x, y)


# Lebar tubuh huruf (tanpa jarak samping) tidak perlu ditulis: dihitung dari bentuknya.
G = {
    "A": [J(L((20, 0), (225, CAP)), L((225, CAP), (430, 0))), L((95, 215), (355, 215))],
    "B": [L((0, 0), (0, CAP)), J(L((0, CAP), (170, CAP)), A(170, 530, 175, 170, 90, -90), L((0, 360))), J(L((0, 360), (195, 360)), A(195, 180, 195, 180, 90, -90), L((0, 0)))],
    "C": [A(250, 350, 250, 350, 48, 312)],
    "D": [J(L((0, 0), (0, CAP), (150, CAP)), A(150, 350, 280, 350, 90, -90), L((0, 0)))],
    "E": [J(L((350, CAP), (0, CAP), (0, 0), (360, 0))), L((0, 360), (290, 360))],
    "F": [J(L((350, CAP), (0, CAP), (0, 0))), L((0, 350), (290, 350))],
    "G": [J(A(260, 350, 260, 350, 50, 335), L((500, 320), (300, 320)))],
    "H": [L((0, 0), (0, CAP)), L((410, 0), (410, CAP)), L((0, 355), (410, 355))],
    "I": [L((0, 0), (0, CAP))],
    "J": [J(L((250, CAP), (250, 190)), A(110, 190, 140, 190, 0, -140))],
    "K": [L((0, 0), (0, CAP)), J(L((370, CAP), (20, 320))), L((130, 430), (390, 0))],
    "L": [L((0, CAP), (0, 0), (340, 0))],
    "M": [L((0, 0), (45, CAP), (270, 230), (495, CAP), (540, 0))],
    "N": [L((0, 0), (0, CAP), (410, 0), (410, CAP))],
    "O": [A(270, 350, 270, 350, 90, 450)],
    "P": [J(L((0, 0), (0, CAP), (180, CAP)), A(180, 505, 195, 195, 90, -90), L((0, 310)))],
    "Q": [A(270, 350, 270, 350, 90, 450), L((330, 170), (520, -60))],
    "R": [J(L((0, 0), (0, CAP), (180, CAP)), A(180, 510, 190, 190, 90, -90), L((0, 320))), L((180, 320), (390, 0))],
    "S": [J(A(190, 520, 185, 180, 40, 250), A(185, 180, 200, 180, 70, -145))],
    "T": [L((0, CAP), (430, CAP)), L((215, CAP), (215, 0))],
    "U": [J(L((0, CAP), (0, 220)), A(205, 220, 205, 220, 180, 360), L((410, CAP)))],
    "V": [L((0, CAP), (215, 0), (430, CAP))],
    "W": [L((0, CAP), (150, 0), (310, 480), (470, 0), (620, CAP))],
    "X": [L((0, CAP), (400, 0)), L((400, CAP), (0, 0))],
    "Y": [L((0, CAP), (210, 330), (420, CAP)), L((210, 330), (210, 0))],
    "Z": [L((10, CAP), (390, CAP), (0, 0), (400, 0))],
    "a": [A(190, 240, 190, 240, 40, 400), L((380, MID), (380, 0))],
    "b": [L((0, CAP + 20), (0, 0)), A(195, 240, 190, 240, 150, 510)],
    "c": [A(190, 240, 190, 240, 48, 312)],
    "d": [A(190, 240, 190, 240, 30, 390), L((380, CAP + 20), (380, 0))],
    "e": [J(L((15, 250), (380, 250)), A(195, 240, 190, 240, 5, 315))],
    "f": [J(A(230, 560, 140, 160, 60, 180), L((90, 0))), L((0, 450), (230, 450))],
    "g": [A(190, 245, 190, 235, 40, 400), J(L((380, MID), (380, -30)), A(195, -30, 185, 160, 0, -145))],
    "h": [L((0, CAP + 20), (0, 0)), J(L((0, 250)), A(170, 300, 170, 185, 170, 0), L((340, 0)))],
    "i": [L((0, 470), (0, 0)), HOME(0, 668)],
    "j": [J(L((130, 470), (130, -40)), A(10, -40, 120, 150, 0, -120)), HOME(130, 668)],
    "k": [L((0, CAP + 20), (0, 0)), L((300, 480), (20, 210)), L((125, 310), (320, 0))],
    "l": [J(L((0, CAP + 20), (0, 110)), A(100, 110, 100, 110, 180, 275))],
    "m": [L((0, 480), (0, 0)), J(L((0, 280)), A(145, 320, 145, 165, 170, 0), L((290, 0))), J(L((290, 280)), A(435, 320, 145, 165, 170, 0), L((580, 0)))],
    "n": [L((0, 480), (0, 0)), J(L((0, 250)), A(170, 300, 170, 185, 170, 0), L((340, 0)))],
    "o": [A(205, 240, 205, 240, 90, 450)],
    "p": [L((0, 480), (0, DOWN)), A(195, 240, 190, 240, 150, 510)],
    "q": [A(190, 240, 190, 240, 30, 390), L((380, 480), (380, DOWN))],
    "r": [L((0, 480), (0, 0)), J(L((0, 260)), A(170, 290, 170, 190, 170, 58))],
    "s": [J(A(150, 362, 142, 122, 38, 250), A(148, 122, 155, 122, 70, -145))],
    "t": [J(L((95, 640), (95, 130)), A(205, 130, 110, 130, 180, 290)), L((0, 465), (235, 465))],
    "u": [J(L((0, 480), (0, 190)), A(170, 190, 170, 190, 180, 360)), L((340, 480), (340, 0))],
    "v": [L((0, 480), (170, 0), (340, 480))],
    "w": [L((0, 480), (125, 0), (255, 350), (385, 0), (510, 480))],
    "x": [L((0, 480), (320, 0)), L((320, 480), (0, 0))],
    "y": [L((0, 480), (175, 20)), J(L((350, 480), (150, -70)), A(50, -60, 100, 125, -20, -110))],
    "z": [L((5, 480), (315, 480), (0, 0), (325, 0))],
    "0": [A(215, 350, 215, 350, 90, 450)],
    "1": [L((0, 560), (150, CAP), (150, 0))],
    "2": [J(A(190, 505, 185, 195, 165, -30), L((0, 0), (390, 0)))],
    "3": [J(A(175, 525, 175, 175, 145, -80)), J(A(175, 185, 200, 185, 80, -145))],
    "4": [J(L((300, 0), (300, CAP), (0, 200), (400, 200)))],
    "5": [J(L((350, CAP), (50, CAP), (25, 390)), A(180, 220, 200, 220, 130, -140))],
    "6": [J(A(330, 370, 330, 330, 95, 180), A(205, 215, 205, 215, 180, 540))],
    "7": [L((0, CAP), (390, CAP), (130, 0))],
    "8": [A(190, 535, 165, 165, 90, 450), A(190, 185, 195, 185, 90, 450)],
    "9": [J(A(205, 485, 205, 215, 0, 360), A(80, 330, 330, 330, 0, -85))],
    ".": [DOT(0, 25)], ",": [J(L((25, 30), (0, -110)))], ":": [DOT(0, 60), DOT(0, 400)], ";": [J(L((25, 60), (0, -90))), DOT(20, 400)],
    "!": [L((0, CAP), (0, 230)), DOT(0, 25)], "?": [J(A(170, 530, 170, 170, 165, -40), L((170, 330), (170, 230))), DOT(170, 25)],
    "'": [L((0, CAP + 10), (0, 560))], '"': [L((0, CAP + 10), (0, 560)), L((130, CAP + 10), (130, 560))],
    "-": [L((0, 275), (210, 275))], "/": [L((0, -40), (260, CAP + 40))], "+": [L((0, 300), (330, 300)), L((165, 465), (165, 135))],
    "=": [L((0, 380), (320, 380)), L((0, 200), (320, 200))], "%": [A(110, 560, 110, 130, 90, 450), A(430, 140, 110, 130, 90, 450), L((430, CAP), (110, 0))],
    "(": [A(260, 330, 260, 470, 140, 220)], ")": [A(-60, 330, 260, 470, 40, -40)],
    "\u2190": [L((0, 320), (430, 320)), L((180, 500), (0, 320), (180, 140))], "\u2192": [L((0, 320), (430, 320)), L((250, 500), (430, 320), (250, 140))],
    "\u2191": [L((190, 90), (190, 560)), L((0, 380), (190, 560), (380, 380))], "\u2193": [L((190, 560), (190, 90)), L((0, 270), (190, 90), (380, 270))],
    "\u2014": [L((0, 275), (420, 275))], "\u2026": [DOT(0, 25), DOT(190, 25), DOT(380, 25)],
}


def field(strokes, half, px, py):
    """Jarak bertanda ke huruf. Goresan tegak sedikit lebih tebal dan ujungnya agak kotak, seperti potongan gunting."""
    d = np.full(px.shape, 1e9)
    for stroke in strokes:
        if isinstance(stroke, tuple):
            kind, x, y = stroke
            r = half * (1.18 if kind == "titik" else 1.42)
            u, v = px - x, py - y
            if kind == "titik":
                e = (np.abs(u) ** 2.6 + np.abs(v) ** 2.6) ** (1 / 2.6) - r
            else:
                # Titik i dan j: rumah kecil beratap.
                wall = np.maximum(np.abs(u) - r * 0.80, np.abs(v + r * 0.40) - r * 0.62)
                roof = np.maximum((np.abs(u) * 0.86 + v - r * 0.95) * 0.76, -(v + r * 0.06))
                e = np.minimum(wall, roof)
            d = np.minimum(d, e)
            continue
        for a, b in zip(stroke, stroke[1:]):
            s = b - a
            t = np.clip(((px - a[0]) * s[0] + (py - a[1]) * s[1]) / max(s @ s, 1e-6), 0, 1)
            u, v = np.abs(px - a[0] - t * s[0]), np.abs(py - a[1] - t * s[1])
            d = np.minimum(d, (u ** 2.35 + (v * 1.13) ** 2.35) ** (1 / 2.35) - half)
    return d


def outlines(d, x0, y0, cell):
    """Garis luar d = 0 lewat marching squares. Luar dan lubang otomatis berlawanan arah."""
    h, w = d.shape
    inside = d < 0
    nxt = {}

    def cross(p, q):
        a, b = d[p], d[q]
        t = a / (a - b)
        return (x0 + cell * (p[1] + (q[1] - p[1]) * t), y0 + cell * (p[0] + (q[0] - p[0]) * t))
    code = inside[:-1, :-1] * 1 + inside[:-1, 1:] * 2 + inside[1:, 1:] * 4 + inside[1:, :-1] * 8
    # Sisi sel: 0 bawah, 1 kanan, 2 atas, 3 kiri. Bagian dalam selalu di kanan arah jalan.
    table = {1: [(0, 3)], 2: [(1, 0)], 3: [(1, 3)], 4: [(2, 1)], 5: [(0, 3), (2, 1)], 6: [(2, 0)], 7: [(2, 3)], 8: [(3, 2)], 9: [(0, 2)], 10: [(1, 0), (3, 2)], 11: [(1, 2)], 12: [(3, 1)], 13: [(0, 1)], 14: [(3, 0)]}
    for i, j in zip(*np.nonzero((code > 0) & (code < 15))):
        ends = (("h", i, j), ("v", i, j + 1), ("h", i + 1, j), ("v", i, j))
        for a, b in table[int(code[i, j])]:
            nxt[ends[a]] = ends[b]
    loops = []
    while nxt:
        start = here = next(iter(nxt))
        loop = []
        while here in nxt:
            k, i, j = here
            loop.append(cross((i, j), (i, j + 1)) if k == "h" else cross((i, j), (i + 1, j)))
            here = nxt.pop(here)
        if len(loop) > 6:
            loops.append(np.array(loop))
    return loops


def spline(loop, step):
    """Titik kendali berjarak rata. Semuanya di luar kurva, jadi TrueType menyambungnya sendiri dengan halus."""
    seg = np.linalg.norm(np.roll(loop, -1, 0) - loop, axis=1)
    total = seg.sum()
    n = max(8, int(total / step))
    s = np.concatenate([[0], np.cumsum(seg)])
    t = np.linspace(0, total, n, endpoint=False)
    closed = np.vstack([loop, loop[:1]])
    return [(np.interp(q, s, closed[:, 0]), np.interp(q, s, closed[:, 1]), 0) for q in t]


def dashes(strokes, half):
    """Jahitan jelujur: ruas pendek sepanjang garis tengah goresan."""
    out = []
    for stroke in strokes:
        if isinstance(stroke, tuple):
            continue
        pts = np.array(stroke)
        seg = np.linalg.norm(np.diff(pts, axis=0), axis=1)
        s = np.concatenate([[0], np.cumsum(seg)])
        count = max(1, round(s[-1] / 92))
        for i in range(count):
            mid = (i + 0.5) * s[-1] / count
            a, b = (np.array([np.interp(q, s, pts[:, k]) for k in (0, 1)]) for q in (mid - 24, mid + 24))
            d = (b - a) / max(np.linalg.norm(b - a), 1e-6)
            n = np.array((-d[1], d[0])) * half
            ring = [a - d * half * 0.6 - n * 0.7, a + n * 0 - d * half - n * 0.0, a - d * half * 0.6 + n * 0.7, a + n, b + n, b + d * half * 0.6 + n * 0.7, b + d * half, b + d * half * 0.6 - n * 0.7, b - n, a - n]
            out.append([(p[0], p[1], 1) for p in ring])
    return out


def build(name, style, half, gap, stitch=False, bounce=0.0):
    rng = np.random.default_rng(12)
    chars = [" ", *G]
    glyphs, advances, lefts = [[]], [500], [0]
    cell = 9.0
    for ch in chars:
        if ch == " ":
            glyphs.append([]); advances.append(255); lefts.append(0)
            continue
        strokes = G[ch]
        if ch in "ij":
            # Rumah di atas i dan j: selalu berjarak dari tiangnya, setebal apa pun hurufnya.
            stem = [np.array((strokes[0][0][0], 520.0 - half)), *strokes[0][1:]]
            strokes = [stem, HOME(strokes[1][1], 572 + 1.02 * 1.42 * half)]
        # Tiap huruf miring dan naik turun sedikit, seperti ditempel tangan.
        a, up = math.radians(rng.uniform(-1, 1) * 1.9 * bounce), rng.uniform(-1, 1) * 11 * bounce
        turn = lambda p: np.array((p[0] * math.cos(a) - (p[1] - 250) * math.sin(a), p[0] * math.sin(a) + (p[1] - 250) * math.cos(a) + 250 + up))
        strokes = [(q[0], *turn(q[1:])) if isinstance(q, tuple) else [turn(p) for p in q] for q in strokes]
        pts = np.array([p for q in strokes for p in ([q[1:]] if isinstance(q, tuple) else q)])
        lo, hi = pts.min(0) - half * 2 - 20, pts.max(0) + half * 2 + 20
        gx, gy = np.arange(lo[0], hi[0], cell), np.arange(lo[1], hi[1], cell)
        px, py = np.meshgrid(gx, gy)
        d = field(strokes, half, px, py)
        solid = np.nonzero((d < 0).any(0))[0]
        x0, x1 = gx[solid[0]], gx[solid[-1]]
        if stitch:
            loops = dashes(strokes, 11)
        else:
            loops = [spline(q, 24 if half > 60 else 20) for q in outlines(d, lo[0], lo[1], cell)]
        # Jarak samping mengikuti bentuk: sisi lengkung dan miring dirapatkan.
        open_ = lambda side: np.clip(np.mean([(gx[np.nonzero(row)[0][0]] - x0 if side < 0 else x1 - gx[np.nonzero(row)[0][-1]]) for row, y in zip(d < 0, gy) if row.any() and 0 < y < 520] or [0]), 0, 90)
        l, r = gap - 0.36 * open_(-1), gap - 0.36 * open_(1)
        glyphs.append([[(round(x - x0 + l), round(y), on) for x, y, on in q] for q in loops])
        advances.append(round(x1 - x0 + l + r)); lefts.append(round(l))
    write(os.path.join(OUT, name + ".ttf"), "Perca", style, chars, glyphs, advances)
    print(name, len(glyphs), "huruf", sum(len(q) for g in glyphs for q in g), "titik")


def write(path, family, style, chars, glyphs, advances):
    glyf, loca, boxes, points, contours = b"", [0], [], 0, 0
    for g in glyphs:
        if g:
            flat = [p for q in g for p in q]
            xs, ys = [p[0] for p in flat], [p[1] for p in flat]
            box = (min(xs), min(ys), max(xs), max(ys))
            data = struct.pack(">hhhhh", len(g), *box)
            ends = np.cumsum([len(q) for q in g]) - 1
            data += b"".join(struct.pack(">H", e) for e in ends) + struct.pack(">H", 0)
            # Bit 6 menandai garis yang boleh saling menindih.
            data += bytes([p[2] | (0x40 if i == 0 else 0) for i, p in enumerate(flat)])
            for axis in (0, 1):
                last = 0
                for p in flat:
                    data += struct.pack(">h", p[axis] - last)
                    last = p[axis]
            data += b"\0" * (-len(data) % 4)
            glyf += data
            points, contours = max(points, len(flat)), max(contours, len(g))
            boxes.append(box)
        else:
            boxes.append((0, 0, 0, 0))
        loca.append(len(glyf))
    n = len(glyphs)
    x0, y0, x1, y1 = min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes)
    codes = sorted((ord(c), i + 1) for i, c in enumerate(chars))
    runs = []
    for code, gid in codes:
        if runs and code == runs[-1][1] + 1 and gid - code == runs[-1][2]:
            runs[-1][1] = code
        else:
            runs.append([code, code, gid - code])
    runs.append([0xFFFF, 0xFFFF, 1])
    k = len(runs)
    power = 2 ** int(math.log2(k))
    sub = struct.pack(">HHHH", k * 2, power * 2, int(math.log2(power)), (k - power) * 2)
    sub += b"".join(struct.pack(">H", r[1]) for r in runs) + b"\0\0" + b"".join(struct.pack(">H", r[0]) for r in runs)
    sub += b"".join(struct.pack(">H", r[2] % 65536) for r in runs) + b"\0\0" * k
    cmap = struct.pack(">HHHHI", 0, 1, 3, 1, 12) + struct.pack(">HHH", 4, len(sub) + 6, 0) + sub
    up, down = 930, -250
    names = {1: family + (" " + style if style != "Regular" else ""), 2: "Regular", 3: f"{family}{style}-RumahDiTangan", 4: f"{family} {style}", 5: "Version 1.0", 6: f"{family}-{style}"}
    text, records = b"", b""
    for i, value in names.items():
        raw = value.encode("utf-16-be")
        records += struct.pack(">HHHHHH", 3, 1, 0x409, i, len(raw), len(text))
        text += raw
    tables = {
        b"head": struct.pack(">IIIIHHqqhhhhHHhhh", 0x10000, 0x10000, 0, 0x5F0F3CF5, 3, 1000, 0, 0, x0, y0, x1, y1, 0, 8, 2, 1, 0),
        b"hhea": struct.pack(">IhhhHhhhhhhhhhhhH", 0x10000, up, down, 0, max(advances), min(b[0] for b in boxes), 0, x1, 1, 0, 0, 0, 0, 0, 0, 0, n),
        b"maxp": struct.pack(">IHHHHHHHHHHHHHH", 0x10000, n, points, contours, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0),
        b"OS/2": struct.pack(">HhHHHhhhhhhhhhhh10sIIII4sHHHhhhHHII", 3, int(np.mean(advances)), 700 if style == "Tebal" else 500, 5, 0, 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0, b"\0" * 10, 3, 0, 0, 0, b"RDT ", 64, codes[0][0], codes[-1][0], up, down, 0, up, -down, 1, 0) + struct.pack(">hhHHH", MID, CAP, 0, 32, 0),
        b"hmtx": b"".join(struct.pack(">Hh", a, b[0]) for a, b in zip(advances, boxes)),
        b"cmap": cmap, b"loca": b"".join(struct.pack(">I", v) for v in loca), b"glyf": glyf,
        b"name": struct.pack(">HHH", 0, len(names), 6 + len(records)) + records + text,
        b"post": struct.pack(">IIhhIIIII", 0x30000, 0, -100, 50, 0, 0, 0, 0, 0),
    }
    check = lambda data: sum(struct.unpack(f">{len(data) // 4}I", data)) % 2 ** 32
    count = len(tables)
    power = 2 ** int(math.log2(count))
    where, head, body = 12 + 16 * count, struct.pack(">IHHHH", 0x10000, count, power * 16, int(math.log2(power)), (count - power) * 16), b""
    for tag in sorted(tables):
        data = tables[tag] + b"\0" * (-len(tables[tag]) % 4)
        head += tag + struct.pack(">III", check(data), where + len(body), len(tables[tag]))
        if tag == b"head":
            fix = where + len(body) + 8
        body += data
    full = bytearray(head + body)
    struct.pack_into(">I", full, fix, (0xB1B0AFBA - check(bytes(full))) % 2 ** 32)
    open(path, "wb").write(full)


if __name__ == "__main__":
    build("F_Perca", "Regular", 57, 68, bounce=0.35)
    build("F_PercaTebal", "Tebal", 82, 74, bounce=1.0)
    build("F_PercaJahit", "Jahit", 82, 74, stitch=True, bounce=1.0)
    from PIL import Image, ImageDraw, ImageFont
    art = Image.new("RGB", (1500, 900), (238, 226, 200))
    d = ImageDraw.Draw(art)
    F = lambda n, s: ImageFont.truetype(os.path.join(OUT, n + ".ttf"), s)
    y = 20
    for text in ("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,:;!?'\"-/+=%() \u2190\u2192\u2191\u2193 \u2014 \u2026"):
        d.text((30, y), text, (60, 34, 24), F("F_Perca", 62)); y += 74
    for text in ("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz"):
        d.text((30, y), text, (176, 58, 40), F("F_PercaTebal", 62)); d.text((30, y), text, (250, 236, 206), F("F_PercaJahit", 62)); y += 74
    d.text((30, y), "Nenek nyimpen semua barang penting di kaleng biskuit. Itu, di rak atas!", (60, 34, 24), F("F_Perca", 34)); y += 46
    d.text((30, y), "Kir? KIRANA?! Rumahnya... jadi segede koper. Eh, eh, EH! Pelan-pelan!", (60, 34, 24), F("F_Perca", 34)); y += 56
    d.text((30, y), "Bersambung", (196, 70, 44), F("F_PercaTebal", 170)); d.text((30, y), "Bersambung", (252, 236, 204), F("F_PercaJahit", 170))
    d.text((1010, y + 10), "Damar", (40, 84, 140), F("F_PercaTebal", 80)); d.text((1010, y + 10), "Damar", (250, 236, 206), F("F_PercaJahit", 80))
    d.text((1010, y + 100), "Kirana", (200, 120, 24), F("F_PercaTebal", 80)); d.text((1010, y + 100), "Kirana", (250, 236, 206), F("F_PercaJahit", 80))
    art.save(sys.argv[1] if len(sys.argv) > 1 else os.path.join(OUT, "contoh.png"))
