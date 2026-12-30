"""Menyusun video promosi dari rekaman rekam.sh, dalam dua bentuk: tegak 1080x1920 (layar Damar di atas, Kirana di bawah)
dan lebar 1920x1080 (bersebelahan seperti di gamenya). Bentuk lebar dipilih dengan BENTUK=lebar.

Jalankan: python video_promosi.py <folder rekaman> <hasil.mp4>            (seluruh video)
          python video_promosi.py <folder rekaman> <contoh.jpg> 0 2.5 9   (hanya gambar di detik itu, untuk diperiksa)
Musik dan hurufnya buatan sendiri (Tools/suara, Tools/huruf), jadi aman dari klaim hak cipta.
"""
import json
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FILM, OUT, PEEK = sys.argv[1], sys.argv[2], [float(x) for x in sys.argv[3:]]
FPS, RATE = 30, 48000
WIDE = os.environ.get("BENTUK") == "lebar"
W, H = (1920, 1080) if WIDE else (1080, 1920)
# Kotak layar Damar lalu Kirana: x, y, lebar, tinggi.
PANELS = ((0, 0, 960, 1080), (960, 0, 960, 1080)) if WIDE else ((0, 0, 1080, 960), (0, 960, 1080, 960))
# Tempat tulisan, papan nama, dan judul di akhir.
TEXT_Y, TAG_AT, TITLE_Y = (900, ((50, 80), (1010, 80)), 330) if WIDE else (960, ((60, 190), (60, 1190)), 640)
CREAM, DARK, RED, BLUE, GOLD = (240, 227, 200), (56, 30, 24), (196, 68, 44), (38, 84, 140), (196, 112, 20)

PLAN = json.load(open(os.path.join(HERE, "video_promosi.json"), encoding="utf-8"))


def font(size, kind="Tebal"):
    return ImageFont.truetype(f"{HERE}/huruf/F_Perca{kind}.ttf", size)


def patch(lines, size, fill=CREAM, ink=DARK, turn=0.0, pad=(38, 24)):
    """Secarik kain bertulisan dengan jahitan jelujur di tepinya. Kata di antara *bintang* diwarnai merah."""
    f = font(size)
    rows = [[(w.strip("*"), w.startswith("*")) for w in line.split(" ")] for line in lines]
    space = f.getlength(" ")
    wide = [sum(f.getlength(w) for w, _ in r) + space * (len(r) - 1) for r in rows]
    step = int(size * 1.16)
    w, h = int(max(wide)) + 2 * pad[0], step * len(rows) + 2 * pad[1]
    im = Image.new("RGBA", (w + 40, h + 40))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((26, 30, w + 26, h + 30), 26, fill=(20, 8, 4, 110))
    d.rounded_rectangle((20, 20, w + 20, h + 20), 26, fill=fill + (255,))
    thread = tuple(int(a * 0.62 + b * 0.38) for a, b in zip(fill, ink)) + (255,)
    for x in range(48, w - 8, 26):
        for y in (30, h + 9):
            d.line((x, y, x + 14, y), fill=thread, width=3)
    for y in range(48, h - 8, 26):
        for x in (30, w + 9):
            d.line((x, y, x, y + 14), fill=thread, width=3)
    for i, r in enumerate(rows):
        x = 20 + pad[0] + (max(wide) - wide[i]) / 2
        for word, hot in r:
            d.text((x, 20 + pad[1] + i * step), word, font=f, fill=RED if hot else ink)
            x += f.getlength(word) + space
    return im.rotate(turn, Image.BICUBIC, expand=True) if turn else im


def pop(age, left):
    """Membesar cepat, lewat sedikit, lalu diam. Hilang cepat di ujungnya."""
    if age < 0 or left <= 0:
        return 0.0
    grow = 1 - math.exp(-age * 17) * math.cos(age * 21)
    return max(0.0, grow * min(1.0, left / 0.1))


def paste(frame, im, center, scale):
    if scale < 0.03:
        return
    if abs(scale - 1) > 0.004:
        im = im.resize((max(1, int(im.width * scale)), max(1, int(im.height * scale))), Image.BICUBIC)
    frame.paste(im, (int(center[0] - im.width / 2), int(center[1] - im.height / 2)), im)


SEAM = Image.new("RGBA", (W, 22), DARK + (255,))
for x in range(0, W, 36):
    ImageDraw.Draw(SEAM).line((x + 6, 11, x + 26, 11), fill=CREAM + (255,), width=4)
if WIDE:
    SEAM = SEAM.rotate(90, expand=True).crop((0, 0, 22, H))


class Clip:
    """Membaca gambar satu rekaman berurutan mulai detik tertentu."""

    def __init__(self, name, start, frames, speed):
        path = f"{FILM}/{name}.mp4"
        size = subprocess.check_output(["ffprobe", "-v", "error", "-show_entries", "stream=width,height", "-of", "csv=p=0", path], text=True)
        self.w, self.h = map(int, size.strip().split(","))
        chain = f"setpts=PTS/{speed},fps={FPS}" if speed != 1 else "null"
        self.pipe = subprocess.Popen(["ffmpeg", "-loglevel", "error", "-ss", str(start), "-i", path, "-vf", chain, "-frames:v", str(frames + 2),
                                      "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, bufsize=1 << 24)
        self.last = None

    def next(self):
        data = self.pipe.stdout.read(self.w * self.h * 3)
        if len(data) == self.w * self.h * 3:
            self.last = Image.frombuffer("RGB", (self.w, self.h), data)
        return self.last


def fit(im, w, h, focus=0.5, zoom=1.0, up=0.5):
    """Memotong tanpa menggepengkan: focus dan up menentukan bagian yang dipertahankan."""
    k = max(w / im.width, h / im.height) * zoom
    cw, ch = w / k, h / k
    x, y = (im.width - cw) * focus, (im.height - ch) * up
    return im.resize((w, h), Image.LANCZOS if k < 1 else Image.BICUBIC, box=(x, y, x + cw, y + ch))


def shots():
    t = 0.0
    for s in PLAN["potongan"]:
        yield t, s
        t += s["lama"]


TOTAL = sum(s["lama"] for s in PLAN["potongan"])
TAGS = {"damar": patch(["Damar, di luar"], 44, BLUE, CREAM, 0, (26, 14)), "kirana": patch(["Kirana, di dalam"], 44, GOLD, CREAM, 0, (26, 14))}


def draw(t0, s, first, last, sink):
    """Menggambar satu potongan. first..last adalah nomor gambar di seluruh video."""
    a = int(round(t0 * FPS))
    texts = [(x["di"], x["sampai"], patch(x["teks"], x.get("besar", 72), turn=x.get("putar", -1.5)), x.get("y_lebar", TEXT_Y) if WIDE else x.get("y", TEXT_Y), x.get("x", W / 2)) for x in s.get("teks", [])]
    count, speed = int(round((t0 + s["lama"]) * FPS)) - a, s.get("cepat", 1)
    clips = [Clip(name, at, count, *(own or [speed])) for name, at, *own in s["dari"]] if s.get("dari") else []
    for i in range(count):
        images = [c.next() for c in clips]
        age, n = i / FPS, a + i
        if not first <= n < last:
            continue
        frame = Image.new("RGB", (W, H), DARK)
        punch = 1 + s.get("dekat", 0.05) * age / s["lama"] + 0.07 * math.exp(-age * 9)
        kind = s.get("susun", "dua")
        if kind in ("dua", "kartu", "tumpuk"):
            half = images[0].width // 2
            for k, (x, y, w, h) in enumerate(PANELS):
                view = images[k] if kind == "tumpuk" else images[0].crop((k * half, 0, (k + 1) * half, images[0].height))
                frame.paste(fit(view, w, h, s["fokus"][k] if kind == "tumpuk" else 0.5, punch, s.get("up", 0.5)), (x, y))
            if kind == "kartu":
                frame = Image.blend(frame, Image.new("RGB", (W, H), DARK), 0.62 * min(1, age / 0.25))
            else:
                frame.paste(SEAM, (PANELS[1][0] - 11, 0) if WIDE else (0, PANELS[1][1] - 11), SEAM)
        else:
            frame.paste(fit(images[0], W, H, s["fokus"][0], punch, s.get("up", 0.5)), (0, 0))
            if s.get("redup"):
                frame = Image.blend(frame, Image.new("RGB", (W, H), DARK), s["redup"] * min(1, age / 0.25))
        if s.get("judul"):
            card(frame, age)
        if s.get("nama"):
            show = pop(age - 0.1, s["lama"] - age)
            for tag, (x, y) in zip(("damar", "kirana"), TAG_AT):
                paste(frame, TAGS[tag], (x + TAGS[tag].width / 2, y), show)
        for start, stop, im, y, x in texts:
            scale = pop(age - start, stop - age)
            # Tulisan pembuka sudah harus terbaca di gambar pertama, karena itu yang jadi sampul.
            paste(frame, im, (x, y), 1.0 if n < 4 and start == 0 else scale)
        sink(n, frame)
    for c in clips:
        c.pipe.stdout.close()
        c.pipe.kill()


def card(frame, age):
    title = Image.new("RGBA", (W, 330))
    d = ImageDraw.Draw(title)
    f, g = font(160), font(160, "Jahit")
    x = (W - f.getlength("Gendong Rumah")) / 2
    d.text((x + 6, 50), "Gendong Rumah", font=f, fill=(20, 8, 4, 160))
    d.text((x, 42), "Gendong Rumah", font=f, fill=(226, 84, 54, 255), stroke_width=10, stroke_fill=CREAM + (255,))
    d.text((x, 42), "Gendong Rumah", font=f, fill=(226, 84, 54, 255))
    d.text((x, 42), "Gendong Rumah", font=g, fill=CREAM + (255,))
    paste(frame, title, (W / 2, TITLE_Y), pop(age - 0.05, 9))
    for i, item in enumerate(PLAN["kartu"]):
        paste(frame, patch(item["teks"], item["besar"], turn=item["putar"]), (W / 2, item["y_lebar"] if WIDE else item["y"]), pop(age - item["di"], 9))


def read(path, rate=RATE):
    raw = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", path, "-f", "f32le", "-ac", "2", "-ar", str(rate), "-"])
    return np.frombuffer(raw, np.float32).reshape(-1, 2).copy()


def fades(x, a=0.02, b=0.06):
    n, m = int(a * RATE), int(b * RATE)
    x[:n] *= np.linspace(0, 1, n)[:, None]
    x[-m:] *= np.linspace(1, 0, m)[:, None]
    return x


def sound(path):
    size = int((TOTAL + 0.1) * RATE)
    game, music = np.zeros((size, 2)), np.zeros((size, 2))
    cache = {}

    def put(track, x, at, gain):
        a = int(at * RATE)
        x = x[: size - a]
        track[a : a + len(x)] += x * gain

    for t0, s in shots():
        for name, at, gain, *cut in s.get("suara", []):
            x = cache.setdefault(name, read(f"{FILM}/{name}.wav"))
            piece = x[int(at * RATE) : int((at + (cut[0] if cut else s["lama"])) * RATE)].copy()
            if len(piece) > RATE // 4:
                put(game, fades(piece), t0, gain)
        for name, after, gain in s.get("bunyi", []):
            put(game, read(f"{HERE}/suara/S_{name}.wav"), t0 + after, gain)
    for m in PLAN["musik"]:
        x = read(f"{HERE}/suara/S_{m['lagu']}.wav")
        piece = x[int(m["dari"] * RATE) : int((m["dari"] + m["selesai"] - m["mulai"]) * RATE)].copy()
        put(music, fades(piece, 0.01, m.get("redup", 0.08)), m["mulai"], m["keras"])
    # Musiknya mengalah saat ada yang bicara.
    hop = RATE // 50
    level = np.sqrt(np.array([np.mean(game[i : i + hop * 3] ** 2) for i in range(0, size, hop)]) + 1e-9)
    duck, now = [], 1.0
    for v in level:
        goal = 1 - 0.55 * min(1.0, v / 0.09)
        now += (goal - now) * (0.5 if goal < now else 0.07)
        duck.append(now)
    music *= np.interp(np.arange(size), np.arange(len(duck)) * hop, duck)[:, None]
    mix = np.tanh((game + music) * 1.1)
    with open(path + ".raw", "wb") as f:
        f.write(mix.astype(np.float32).tobytes())
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", path + ".raw", "-af", "loudnorm=I=-14:TP=-1.2:LRA=9", "-ar", str(RATE), path])
    os.remove(path + ".raw")


SMALL, ROW = ((768, 432), 3) if WIDE else ((432, 768), 5)
if PEEK:
    got = {}
    for t in PEEK:
        for t0, s in shots():
            if t0 <= t < t0 + s["lama"]:
                n = int(t * FPS)
                draw(t0, s, n, n + 1, lambda _, im, t=t: got.__setitem__(t, im.resize(SMALL, Image.LANCZOS)))
    sheet = Image.new("RGB", (SMALL[0] * min(ROW, len(got)), SMALL[1] * math.ceil(len(got) / ROW)))
    for i, t in enumerate(PEEK):
        sheet.paste(got[t], (SMALL[0] * (i % ROW), SMALL[1] * (i // ROW)))
    sheet.save(OUT, quality=88)
else:
    sound(OUT + ".wav")
    enc = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", "-", "-i", OUT + ".wav",
                            "-c:v", "libx264", "-preset", "slow", "-crf", "17", "-pix_fmt", "yuv420p", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
                            "-vf", "scale=out_color_matrix=bt709:out_range=tv", "-c:a", "aac", "-b:a", "256k", "-movflags", "+faststart", "-shortest", OUT], stdin=subprocess.PIPE)
    for t0, s in shots():
        draw(t0, s, 0, 10**9, lambda _, im: enc.stdin.write(im.tobytes()))
    enc.stdin.close()
    enc.wait()
    os.remove(OUT + ".wav")
    print(f"{OUT}: {TOTAL:.1f} detik")
