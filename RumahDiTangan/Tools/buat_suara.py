"""Membuat semua suara sementara dengan sintesis, supaya tidak ada berkas dari luar yang perlu izin.

Jalankan: python Tools/buat_suara.py  (perlu numpy)
"""
import os
import wave

import numpy as np

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "suara")
os.makedirs(OUT, exist_ok=True)
RATE = 44100
rng = np.random.default_rng(7)


def time(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def noise(seconds):
    return rng.uniform(-1, 1, int(seconds * RATE))


def band(signal, low, high):
    """Saringan pita di ranah frekuensi, jadi hasilnya mulus kalau diulang."""
    spectrum = np.fft.rfft(signal)
    freq = np.fft.rfftfreq(len(signal), 1 / RATE)
    gain = 1 / (1 + (freq / high) ** 6) * (1 - 1 / (1 + (freq / max(low, 1)) ** 6))
    return np.fft.irfft(spectrum * gain, len(signal))


def fade(signal, start=0.005, end=0.03):
    a, b = int(start * RATE), int(end * RATE)
    signal = signal.copy()
    signal[:a] *= np.linspace(0, 1, a)
    signal[-b:] *= np.linspace(1, 0, b)
    return signal


def save(name, signal, peak=0.7, edges=True, side=0.0):
    """side = -1 kiri (layar Damar) sampai 1 kanan (layar Kirana)."""
    signal = fade(signal) if edges else signal
    signal = signal / np.max(np.abs(signal)) * peak
    pair = np.stack([signal * min(1.0, 1.0 - side), signal * min(1.0, 1.0 + side)], 1)
    path, data = os.path.join(OUT, f"S_{name}.wav"), ((pair if side else signal) * 32767).astype("<i2").tobytes()
    if os.path.exists(path):
        # Yang tidak berubah tidak ditulis ulang, supaya tidak ikut diimpor lagi.
        with wave.open(path, "rb") as file:
            if file.readframes(file.getnframes()) == data:
                return
    with wave.open(path, "wb") as file:
        file.setnchannels(2 if side else 1)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(data)
    print(f"SUARA {name} {len(signal) / RATE:.2f} dtk rms={np.sqrt(np.mean(signal ** 2)):.3f}")


def creak(seconds, low, high):
    """Kayu berderit: getaran lengket yang lajunya naik turun."""
    t = time(seconds)
    rate = low + (high - low) * (0.5 + 0.5 * np.sin(2 * np.pi * t / seconds * 1.5 - 1))
    phase = np.cumsum(rate * (1 + 0.15 * band(noise(seconds), 1, 9) * 30)) / RATE
    pulses = np.maximum(0, 1 - 7 * (phase % 1.0))
    body = sum(band(pulses, f * 0.9, f * 1.1) * g for f, g in ((420, 1.0), (890, 0.8), (1650, 0.5)))
    return body * np.sin(np.pi * t / seconds) ** 0.5


def bell(freq, seconds, soft=1.0):
    """Bilah logam ala gamelan."""
    t = time(seconds)
    parts = ((1.0, 1.0, 1.6), (2.01, 0.35, 2.6), (2.76, 0.22 * soft, 4.0), (5.40, 0.10 * soft, 7.0))
    return sum(g * np.sin(2 * np.pi * freq * r * t) * np.exp(-d * t) for r, g, d in parts)


def add(track, signal, at):
    """Menumpuk nada. Ekor yang lewat ujung kembali ke awal, supaya lagunya bisa diulang tanpa putus."""
    index = (int(at * RATE) + np.arange(len(signal))) % len(track)
    np.add.at(track, index, signal)


save("derit", creak(1.3, 18, 60))
save("derit_marah", creak(2.4, 12, 95) + 0.4 * band(noise(2.4), 30, 90))

t = time(4.0)
sweep = np.cumsum(520 * np.exp(-t * 0.75) + 40 * np.sin(2 * np.pi * 5 * t) * np.exp(-t * 0.4)) / RATE
save("menyusut", np.sin(2 * np.pi * sweep) * 0.6 + 0.3 * np.sin(4 * np.pi * sweep) + 0.25 * creak(4.0, 15, 80) / 0.3)

t = time(0.9)
save("brak", band(noise(0.9), 60, 900) * np.exp(-t * 9) + 0.8 * np.sin(2 * np.pi * 62 * t) * np.exp(-t * 11), 0.85)
t = time(1.6)
rubble = sum(np.roll(band(noise(1.6), 80, 700) * np.exp(-t * 16), int(k * RATE)) for k in (0, 0.13, 0.22, 0.41, 0.6))
save("runtuh", rubble, 0.8)
t = time(0.5)
save("kaleng", sum(np.sin(2 * np.pi * f * t) * np.exp(-t * d) for f, d in ((710, 12), (1330, 15), (2210, 20), (3470, 26))) + 0.5 * band(noise(0.5), 800, 5000) * np.exp(-t * 40))
save("dapat", np.concatenate([bell(784, 0.09), bell(1175, 0.45)]))
t = time(0.35)
save("ptuih", band(noise(0.35), 300, 2500) * np.exp(-t * 14) + 0.6 * np.sin(2 * np.pi * np.cumsum(260 + 900 * t) / RATE) * np.exp(-t * 12))
t = time(0.3)
save("saklar", band(noise(0.3), 1200, 7000) * np.exp(-t * 90) + 0.5 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 40))
t = time(1.0)
save("cebur", band(noise(1.0), 250, 3500) * np.exp(-t * 5) * (1 - np.exp(-t * 60)))
save("gerbang", creak(2.2, 9, 30))

for name, low, high, length in (("air", 500, 4200, 3.0), ("tumpah", 200, 2600, 3.0)):
    t = time(length)
    save(name, band(noise(length), low, high) * (1 + 0.25 * np.sin(2 * np.pi * 2 * t) + 0.15 * np.sin(2 * np.pi * 5 * t)), 0.5, edges=False)



def syllable(base, vowel, seconds, consonant, bend):
    """Satu suku kata tanpa arti: bunyi awal, lalu suara yang bergeser dari satu bentuk mulut ke bentuk lain."""
    t = time(seconds)
    pitch = base * (1 + bend * np.sin(np.pi * t / seconds) + 0.012 * np.sin(2 * np.pi * 27 * t))
    phase = 2 * np.pi * np.cumsum(pitch) / RATE
    buzz = sum(np.sin(n * phase) / n ** 1.15 for n in range(1, 26))
    a, b = (sum(band(buzz, f * 0.82, f * 1.22) * g for f, g in zip(shape, (1.0, 0.75, 0.35))) for shape in vowel)
    glide = np.clip(t / seconds * 1.6 - 0.2, 0, 1)
    voice = (a * (1 - glide) + b * glide + 0.12 * buzz) * np.minimum(1, t / 0.012) * np.exp(-2.2 * t / seconds)
    if consonant == "s":
        voice += 0.35 * band(noise(seconds), 3500, 9000) * np.exp(-t * 60)
    elif consonant == "b":
        voice += 0.8 * np.sin(2 * np.pi * 120 * t) * np.exp(-t * 90)
    elif consonant == "k":
        voice += 0.5 * band(noise(seconds), 1200, 4000) * np.exp(-t * 160)
    return voice


# Suara bicara tanpa kata. Damar rendah dan malas, Kirana tinggi dan cerewet, Nenek pelan dan hangat.
A, I, U, E, O = (780, 1250, 2600), (320, 2250, 3000), (340, 820, 2300), (520, 1850, 2600), (500, 920, 2500)
for who, base, long, size, side in (("damar", 118, 0.125, 0.92, -0.45), ("kirana", 305, 0.095, 1.22, 0.45), ("nenek", 205, 0.15, 1.05, 0.0)):
    for index, (first, last, hit, bend) in enumerate(((A, O, "b", 0.06), (E, I, "", 0.12), (O, U, "k", -0.05), (U, A, "b", 0.10), (I, E, "s", -0.08), (O, A, "", 0.16))):
        shapes = [tuple(f * size for f in v) for v in (first, last)]
        save(f"suara_{who}{index}", syllable(base * (1 + 0.04 * (index % 3)), shapes, long, hit, bend), 0.5, side=side)

t = time(1.1)
meow = np.cumsum(330 + 260 * np.sin(np.pi * t / 1.1) ** 1.5) / RATE
voice = sum(np.sin(2 * np.pi * meow * n) / n for n in range(1, 10))
save("meong", (band(voice, 500, 1500) + 0.4 * voice) * np.sin(np.pi * t / 1.1) ** 0.6, 0.6)

# Lagu Nenek: melodi baru di tangga nada slendro, 96 ketukan per menit, 8 birama.
slendro = [261.6 * 2 ** (c / 1200) for c in (0, 240, 480, 720, 960, 1200, 1440, 1680)]
beat = 60 / 96
song = np.zeros(int(32 * beat * RATE))
melody = [(0, 4), (1, 3), (1.5, 4), (2, 5), (4, 3), (5, 2), (6, 3), (8, 1), (9, 2), (9.5, 3), (10, 2), (12, 0), (14, 1),
          (16, 4), (17, 5), (17.5, 6), (18, 5), (20, 4), (21, 3), (22, 4), (24, 2), (25, 3), (25.5, 2), (26, 1), (28, 0), (30, 2)]
for at, note in melody:
    add(song, bell(slendro[note] * 2, 2.6, 0.6) * 0.5, at * beat)
for bar, root in enumerate((0, 2, 1, 0, 3, 2, 1, 0)):
    add(song, bell(slendro[root] / 2, 4.0, 0.3) * 0.7, bar * 4 * beat)
    for step, extra in ((1, 2), (2, 4), (3, 2)):
        add(song, bell(slendro[(root + extra) % 8], 1.4, 0.3) * 0.18, (bar * 4 + step) * beat)
save("lagu", song, 0.5, edges=False)


# ---- Langkah, gerak, dan benturan ----
def thud(seconds, freq, decay, low, high, soft):
    """Benturan: badan rendah yang turun sedikit, ditambah desis bahan."""
    t = time(seconds)
    drop = 2 * np.pi * np.cumsum(freq * (1 + 0.6 * np.exp(-t * 60))) / RATE
    return np.sin(drop) * np.exp(-t * decay) + soft * band(noise(seconds), low, high) * np.exp(-t * decay * 1.6)


def late(signal, seconds):
    """Menggeser bunyi ke belakang tanpa mengubah panjangnya."""
    gap = int(seconds * RATE)
    return np.concatenate([np.zeros(gap), signal[:-gap]])


def squeak(seconds, low, high):
    """Karet sepatu berdecit."""
    t = time(seconds)
    phase = 2 * np.pi * np.cumsum(np.linspace(low, high, len(t)) * (1 + 0.03 * np.sin(2 * np.pi * 70 * t))) / RATE
    return (np.sin(phase) + 0.4 * np.sin(2 * phase)) * np.sin(np.pi * t / seconds) ** 2


for n in range(4):
    k = 1 + 0.06 * (n - 1.5)
    # Sandal jepit: tumit jatuh, lalu solnya menampar telapak.
    slap = band(noise(0.20), 900 * k, 4200) * np.exp(-time(0.20) * 75)
    save(f"langkah_tanah{n}", thud(0.20, 92 * k, 34, 200, 1800, 1.3) + late(slap, 0.055 + 0.006 * n) * 1.5, 0.42, side=-0.4)
    rustle = band(noise(0.24), 2200, 8500) * np.sin(np.pi * time(0.24) / 0.24) ** 2 * (1 + 0.6 * np.sin(2 * np.pi * (31 + 5 * n) * time(0.24)))
    save(f"langkah_rumput{n}", thud(0.24, 80 * k, 38, 200, 900, 0.8) * 0.7 + rustle * 0.8 + late(np.pad(slap, (0, int(0.24 * RATE) - len(slap))), 0.06) * 0.7, 0.36, side=-0.4)
    # Bot karet kebesaran: berongga di papan, empuk di karpet, kecipak di air.
    hollow = thud(0.22, 118 * k, 30, 150, 1300, 0.8) + 0.5 * np.sin(2 * np.pi * 236 * k * time(0.22)) * np.exp(-time(0.22) * 42)
    chirp = np.pad(squeak(0.07, 760 * k, 1050 * k), (int(0.05 * RATE), int(0.22 * RATE) - int(0.05 * RATE) - int(0.07 * RATE)))
    save(f"langkah_kayu{n}", hollow + (0.16 if n in (1, 3) else 0.0) * chirp, 0.42, side=0.4)
    save(f"langkah_karpet{n}", thud(0.18, 84 * k, 40, 100, 600, 1.0), 0.34, side=0.4)
    t = time(0.42)
    drops = sum(np.sin(2 * np.pi * np.cumsum(f * (1 + 1.2 * t)) / RATE) * np.exp(-((t - at) / 0.018) ** 2) for f, at in ((620 * k, 0.10), (880 * k, 0.17), (740 * k, 0.26)))
    save(f"langkah_air{n}", band(noise(0.42), 300, 3200) * np.exp(-t * 11) * (1 - np.exp(-t * 80)) + 0.35 * drops, 0.45, side=0.4)

# Seruan loncat, kaget, dan bergumam direkam buat_bicara.py (perintah seru) dengan suara yang sama seperti percakapannya.
save("mendarat", thud(0.30, 70, 22, 100, 1400, 1.0), 0.55)
t = time(0.55)
wobble = 2 * np.pi * np.cumsum(190 + 150 * np.exp(-t * 5) * np.sin(2 * np.pi * 17 * t) + 120 * t) / RATE
save("boing", (np.sin(wobble) + 0.35 * np.sin(2 * wobble)) * np.exp(-t * 6.5), 0.45, side=-0.35)
t = time(0.26)
save("kibas", band(noise(0.26), 500, 2600) * np.sin(np.pi * t / 0.26) ** 2, 0.22, side=0.35)
save("pegang", squeak(0.13, 520, 380) * 0.5 + band(noise(0.13), 400, 2500) * np.exp(-time(0.13) * 30), 0.3, side=0.4)

for n in range(3):
    k = 1 + 0.12 * (n - 1)
    save(f"bentur_kayu{n}", thud(0.24, 210 * k, 34, 300, 2600, 0.8) + 0.5 * np.sin(2 * np.pi * 540 * k * time(0.24)) * np.exp(-time(0.24) * 48), 0.5, side=0.3)
    t = time(0.40)
    save(f"bentur_keramik{n}", sum(np.sin(2 * np.pi * f * k * t) * np.exp(-t * d) * g for f, d, g in ((1240, 16, 1), (2870, 24, 0.6), (4610, 34, 0.4))) + 0.5 * band(noise(0.40), 2000, 9000) * np.exp(-t * 90), 0.34, side=0.3)
    save(f"bentur_logam{n}", sum(np.sin(2 * np.pi * f * k * t) * np.exp(-t * d) * g for f, d, g in ((620, 9, 1), (1480, 12, 0.7), (2350, 16, 0.5), (3900, 22, 0.3))) + 0.4 * band(noise(0.40), 1000, 6000) * np.exp(-t * 60), 0.36, side=0.3)
    save(f"bentur_lunak{n}", thud(0.20, 105 * k, 36, 80, 700, 1.2), 0.4, side=0.3)
    save(f"derit_halus{n}", creak(0.55 + 0.12 * n, 14 + 5 * n, 38 + 9 * n), 0.35)

t = time(2.0)
save("geser", band(noise(2.0), 90, 1100) * (1 + 0.35 * np.sin(2 * np.pi * 9 * t) + 0.2 * np.sin(2 * np.pi * 23 * t)), 0.5, edges=False, side=0.3)
t = time(2.0)
turn = band(noise(2.0), 200, 1500) * 0.25 + sum(late(np.pad(creak(0.5, 22, 50), (0, int(1.5 * RATE))), at) for at in (0.05, 0.55, 1.05, 1.45)) * 2.0
save("kincir", turn, 0.45, edges=False, side=-0.35)

# Suasana halaman: angin yang naik turun dan burung yang bersahutan.
span = 16.0
t = time(span)
field = band(noise(span), 120, 900) * (0.55 + 0.30 * np.sin(2 * np.pi * t / span) + 0.15 * np.sin(2 * np.pi * 3 * t / span)) * 0.6
field += band(noise(span), 2500, 7000) * (0.5 + 0.5 * np.sin(2 * np.pi * 2 * t / span + 1)) * 0.06
for at, base, notes in ((0.8, 2900, 3), (2.6, 3600, 5), (4.9, 2500, 2), (6.4, 3300, 4), (8.7, 2900, 3), (10.1, 4100, 6), (12.4, 2600, 2), (13.6, 3500, 4)):
    loud = rng.uniform(0.05, 0.13)
    for n in range(notes):
        q = time(0.11)
        chirp = 2 * np.pi * np.cumsum(base * (1 + 0.10 * np.sin(np.pi * q / 0.11 * (1 + n % 2)) + 0.03 * n)) / RATE
        add(field, np.sin(chirp) * np.sin(np.pi * q / 0.11) ** 2 * loud * np.max(np.abs(field[:RATE])) * 3, at + n * 0.15)
save("halaman", field, 0.30, edges=False, side=-0.5)

# Suasana ruangan: detak jam dinding dan bara tungku.
room = band(noise(8.0), 60, 260) * 0.10
for beat_at in range(8):
    q = time(0.05)
    add(room, (band(noise(0.05), 1500, 5000) * 0.5 + np.sin(2 * np.pi * (1900 if beat_at % 2 else 1500) * q)) * np.exp(-q * 130) * 0.05, beat_at)
for at in rng.uniform(0, 8, 34):
    q = time(0.03)
    add(room, band(noise(0.03), 900, 6000) * np.exp(-q * 220) * rng.uniform(0.02, 0.12), at)
save("ruangan", room, 0.22, edges=False, side=0.5)

# Antarmuka: semuanya bunyi jahit-menjahit.
q = time(0.10)
save("ui_lanjut", band(noise(0.10), 1800, 7000) * np.exp(-q * 70) + 0.6 * np.sin(2 * np.pi * 620 * q) * np.exp(-q * 60), 0.25)
q = time(0.22)
save("ui_buka", band(noise(0.22), 700, 4200) * np.sin(np.pi * q / 0.22) ** 1.5 * (1 + 0.8 * np.sin(2 * np.pi * 38 * q)), 0.18)
stitch = np.zeros(int(0.62 * RATE))
for n, f in enumerate((659, 784, 988)):
    add(stitch, bell(f, 0.38, 0.4) * 0.7, n * 0.09)
save("ui_tugas", stitch, 0.32)

# ---- Kebun, Oyen, dan foto ----
t = time(0.7)
save("gambang", sum(np.sin(2 * np.pi * 523 * f * t) * np.exp(-t * d) * g for f, d, g in ((1, 7, 1.0), (3.93, 16, 0.35), (9.2, 34, 0.12))) + 0.35 * band(noise(0.7), 700, 4200) * np.exp(-t * 130), 0.55, side=0.4)
t = time(0.9)
ring = sum(np.sin(2 * np.pi * f * t) * g for f, g in ((2093, 1.0), (2637, 0.6), (5230, 0.25)))
save("bel", ring * (np.exp(-(t % 0.13) * 16) * (t < 0.39) + np.exp(-np.maximum(t - 0.39, 0) * 6) * (t >= 0.39)), 0.45, side=-0.4)
t = time(0.16)
save("kayuh", band(noise(0.16), 900, 5200) * np.exp(-t * 55) + 0.25 * np.sin(2 * np.pi * 148 * t) * np.exp(-t * 26), 0.30, side=-0.4)
t = time(0.95)
cluck = np.zeros(len(t))
for start, high, long in ((0.0, 620, 0.10), (0.15, 640, 0.10), (0.30, 660, 0.10), (0.46, 940, 0.40)):
    q = time(long)
    tone = np.cumsum(high * (1 + 0.45 * np.sin(np.pi * q / long))) / RATE
    add(cluck, (np.sin(2 * np.pi * tone) + 0.5 * np.sin(4 * np.pi * tone) + 0.3 * band(noise(long), 800, 3500)) * np.sin(np.pi * q / long) ** 0.7, start)
save("petok", cluck, 0.5, side=-0.35)
t = time(0.8)
save("cakar", thud(0.8, 46, 7.5, 60, 700, 1.0) + 0.35 * band(noise(0.8), 1500, 6000) * np.exp(-t * 34), 0.9, side=0.3)
t = time(2.2)
save("dengkur", band(noise(2.2), 40, 420) * (0.25 + np.maximum(0, np.sin(2 * np.pi * 24 * t)) ** 2) * (0.55 + 0.45 * np.sin(2 * np.pi * 0.9 * t - 1.2)), 0.6)
t = time(1.3)
growl = np.cumsum(82 + 46 * np.sin(np.pi * t / 1.3) + 5 * np.sin(2 * np.pi * 7 * t)) / RATE
save("geram", (band(2 * (growl % 1.0) - 1, 90, 1500) + 0.35 * band(noise(1.3), 300, 2200)) * (0.65 + 0.35 * np.sin(2 * np.pi * 27 * t)) * np.sin(np.pi * t / 1.3) ** 0.5, 0.75)
save("hitung", bell(988, 0.16), 0.35)
t = time(0.42)
click = band(noise(0.42), 1500, 9000) * (np.exp(-t * 120) + 0.8 * np.exp(-np.maximum(t - 0.09, 0) * 120) * (t > 0.09)) + 0.25 * band(noise(0.42), 2500, 6000) * np.exp(-t * 9) * np.sin(2 * np.pi * 34 * t) ** 2
save("jepret", click, 0.55)

# Lembah: ketapel, gagak, tali luncur, dan teratai yang mekar.
t = time(0.45)
save("ketapel", 0.8 * np.sin(2 * np.pi * np.cumsum(150 + 90 * np.exp(-t * 30) + 6 * np.sin(2 * np.pi * 26 * t)) / RATE) * np.exp(-t * 13) + 0.5 * band(noise(0.45), 1200, 5200) * np.sin(np.pi * np.minimum(t / 0.3, 1)) * np.exp(-t * 7), 0.6, side=-0.3)
for i, (low, long) in enumerate(((430, 0.42), (395, 0.5), (470, 0.34))):
    t = time(long)
    tone = np.cumsum(low * (1 + 0.16 * np.sin(np.pi * t / long)) + 24 * np.sin(2 * np.pi * 41 * t)) / RATE
    rasp = band(2 * (tone % 1.0) - 1, 500, 3600) * (0.7 + 0.3 * np.sin(2 * np.pi * 62 * t)) + 0.35 * band(noise(long), 900, 3800)
    save(f"gagak{i}", rasp * np.sin(np.pi * np.minimum(t / long, 1)) ** 0.55, 0.42, side=-0.3)
t = time(1.6)
save("luncur", band(noise(1.6), 700, 4200) * (0.55 + 0.45 * np.sin(2 * np.pi * 33 * t) ** 2) + 0.25 * np.sin(2 * np.pi * np.cumsum(520 + 380 * t) / RATE), 0.35, side=-0.3)
t = time(0.7)
save("mekar", sum(np.exp(-np.maximum(t - k * 0.06, 0) * 9) * (t > k * 0.06) * np.sin(2 * np.pi * f * t) for k, f in enumerate((523, 659, 784, 1047))), 0.35)


# ---- Pak Jago ----
# Di akhir berkas supaya angka acak suara lain tidak bergeser.
for index, (first, last, hit, bend) in enumerate(((A, O, "k", 0.10), (E, I, "k", 0.18), (O, U, "", -0.08), (U, A, "b", 0.14), (I, E, "k", -0.10), (O, A, "", 0.20))):
    shapes = [tuple(f * 1.45 for f in v) for v in (first, last)]
    save(f"suara_jago{index}", syllable(168 * (1 + 0.06 * (index % 3)), shapes, 0.105, hit, bend), 0.5)
crow = np.zeros(int(1.5 * RATE))
for at_, long_, low_, top_ in ((0.0, 0.16, 520, 640), (0.18, 0.13, 640, 720), (0.33, 0.2, 700, 930), (0.55, 0.85, 860, 520)):
    t = time(long_)
    glide = np.cumsum(low_ + (top_ - low_) * (t / long_) + 14 * np.sin(2 * np.pi * 31 * t)) / RATE
    tone = sum(np.sin(2 * np.pi * glide * n) / n for n in range(1, 12))
    add(crow, (band(tone, 900, 3200) + 0.3 * tone + 0.1 * band(noise(long_), 1500, 5000)) * np.sin(np.pi * t / long_) ** 0.5, at_)
save("kokok", crow, 0.55)

# ---- Sup Wangi dan Balon Kompor ----
# Kentongan bambu: ketukan kayu berongga dengan tiga nada. Terdengar di tengah, karena kedua pemain memerlukannya.
for index, base in enumerate((196, 294, 440)):
    t = time(0.55)
    hollow = sum(np.sin(2 * np.pi * base * f * t) * np.exp(-t * d) * g for f, d, g in ((1, 11, 1.0), (2.72, 24, 0.4), (5.1, 46, 0.16)))
    save(f"kentongan{index}", hollow + 0.4 * band(noise(0.55), 600, 3800) * np.exp(-t * 110), 0.75)
# Jamur bernyanyi: nada yang sama, tetapi seperti bisikan mulut kecil.
for index, base in enumerate((392, 588, 880)):
    t = time(0.5)
    glide = np.cumsum(base * (1 - 0.18 * np.exp(-t * 26)) * (1 + 0.012 * np.sin(2 * np.pi * 7 * t))) / RATE
    save(f"jamur{index}", (np.sin(2 * np.pi * glide) + 0.28 * np.sin(4 * np.pi * glide) + 0.10 * np.sin(6 * np.pi * glide)) * np.minimum(t / 0.03, 1) * np.exp(-t * 5.5), 0.5, side=0.35)
# Tepuk tangan: tiga letupan rapat lalu gema telapak yang pendek. Irisan pisau: renyah, lalu ketukan talenan.
t = time(0.3)
save("tepuk", band(noise(0.3), 700, 5200) * (0.5 * np.exp(-t * 260) + 0.7 * np.exp(-np.abs(t - 0.009) * 300) + np.exp(-np.maximum(t - 0.017, 0) * 48) * (t > 0.017)), 0.7, side=0.2)
t = time(0.2)
save("iris", band(noise(0.2), 1800, 7000) * np.exp(-t * 60) * 0.7 + np.sin(2 * np.pi * 410 * t) * np.exp(-np.maximum(t - 0.03, 0) * 60) * (t > 0.03) * 0.8, 0.5)
t = time(0.7)
save("salah", np.sin(2 * np.pi * np.cumsum(240 - 130 * t + 9 * np.sin(2 * np.pi * 17 * t)) / RATE) * np.exp(-t * 4.5) + 0.25 * band(noise(0.7), 200, 1200) * np.exp(-t * 20), 0.45)
t = time(0.5)
save("payung", band(noise(0.5), 250, 3600) * (np.exp(-((t - 0.05) / 0.03) ** 2) + 0.5 * np.exp(-t * 9)) + 0.4 * np.sin(2 * np.pi * 92 * t) * np.exp(-t * 17), 0.6, side=0.35)
t = time(3.0)
save("mendidih", band(noise(3.0), 180, 1300) * (0.5 + 0.2 * np.sin(2 * np.pi * 3 * t / 3) + 0.2 * np.sin(2 * np.pi * 14 * t / 3 + 1)) + sum(late(np.pad(np.sin(2 * np.pi * np.cumsum(220 + 900 * time(0.06)) / RATE) * np.exp(-time(0.06) * 40), (0, int(2.94 * RATE))), at) * 0.8 for at in rng.uniform(0.02, 2.9, 26)), 0.4, edges=False, side=0.3)
t = time(0.42)
save("kipas", band(noise(0.42), 160, 1500) * np.sin(np.pi * np.minimum(t / 0.36, 1)) ** 2 + 0.3 * band(noise(0.42), 1200, 5000) * np.exp(-((t - 0.18) / 0.08) ** 2), 0.5, side=0.3)
t = time(1.1)
save("daun_gugur", band(noise(1.1), 1800, 8500) * (0.4 + 0.6 * np.abs(np.sin(2 * np.pi * 9 * t))) * np.exp(-t * 3.2), 0.4, side=-0.3)
t = time(4.0)
save("terbang", band(noise(4.0), 90, 700) * (0.7 + 0.3 * np.sin(2 * np.pi * t / 4)) + 0.35 * band(noise(4.0), 700, 2600) * (0.5 + 0.5 * np.sin(2 * np.pi * 2 * t / 4 + 1)), 0.4, edges=False)
ring = np.zeros(int(0.9 * RATE))
for n, f in enumerate((784, 988, 1175, 1568)):
    add(ring, bell(f, 0.5, 0.35) * 0.6, n * 0.055)
save("cincin", ring, 0.45)
t = time(2.0)
save("mengembang", band(noise(2.0), 200, 2400) * np.sin(np.pi * t / 2.0) ** 0.7 + 0.5 * np.sin(2 * np.pi * np.cumsum(70 + 80 * t) / RATE) * np.sin(np.pi * t / 2.0), 0.6)

# ---- Suara khas tiap tokoh ----
# Satu bunyi untuk tiap huruf hidup, jadi gumamannya mengikuti kata yang sedang ditulis. bunyi_<tokoh>_<huruf><0 letup, 1 lembut>.
# Damar: berat, malas, agak serak, nadanya turun. Kirana: tinggi, renyah, cepat, nadanya naik.
# Pak Jago: sengau dan berdering seperti seng, tiap suku kata berakhir "tok". Nenek: pelan, hangat, bergetar halus.
def vowel_of(shape, base, seconds, bend, plosive, breath, shake, metal):
    t = time(seconds)
    pitch = base * (1 + bend * (t / seconds - 0.35) + shake * np.sin(2 * np.pi * 5.6 * t) + 0.006 * np.sin(2 * np.pi * 31 * t))
    phase = 2 * np.pi * np.cumsum(pitch) / RATE
    buzz = sum(np.sin(n * phase) / n ** 1.1 for n in range(1, 30)) + breath * noise(seconds)
    near = [shape[0] * 0.62, shape[1] * 0.55 + 700, shape[2]]
    first, last = (sum(band(buzz, f * 0.86, f * 1.16) * g for f, g in zip(form, (1.0, 0.8, 0.4))) for form in (near, shape))
    glide = np.clip(t / 0.045, 0, 1)
    voice = first * (1 - glide) + last * glide + 0.10 * buzz
    voice *= np.minimum(1, t / (0.004 if plosive else 0.022)) * np.minimum(1, (seconds - t) / (seconds * 0.45)) ** 0.8
    if plosive:
        voice += 0.45 * band(noise(seconds), 900, 4200) * np.exp(-t * 190)
    if metal:
        ring = sum(np.sin(2 * np.pi * f * t) * np.exp(-t * d) * g for f, d, g in ((1870, 34, 0.5), (3120, 48, 0.3)))
        voice = voice * (0.72 + 0.28 * np.sin(2 * np.pi * 92 * t)) + 0.35 * np.max(np.abs(voice)) * ring
    return voice


FORMS = {"a": (780, 1300, 2600), "i": (300, 2300, 3050), "u": (330, 800, 2350), "e": (500, 1800, 2600), "o": (520, 900, 2500)}
CAST = {"damar": dict(base=104, seconds=0.17, bend=-0.14, breath=0.22, shake=0.0, metal=False, size=0.90, side=-0.45),
        "kirana": dict(base=292, seconds=0.115, bend=0.16, breath=0.06, shake=0.0, metal=False, size=1.20, side=0.45),
        "jago": dict(base=212, seconds=0.12, bend=0.22, breath=0.04, shake=0.0, metal=True, size=1.38, side=0.0),
        "nenek": dict(base=186, seconds=0.22, bend=-0.05, breath=0.16, shake=0.022, metal=False, size=1.04, side=0.0)}
for who, cast in CAST.items():
    cast = dict(cast)
    size, side = cast.pop("size"), cast.pop("side")
    for letter, form in FORMS.items():
        for soft in (0, 1):
            save(f"bunyi_{who}_{letter}{soft}", vowel_of(tuple(f * size for f in form), plosive=not soft, **cast), 0.5, side=side)
# Ciri di ujung kalimat senang: Damar terkekeh "heh heh", Kirana cekikikan, Pak Jago berkotek.
for who, count, gap, base, form, size in (("damar", 2, 0.19, 112, "e", 0.90), ("kirana", 4, 0.095, 330, "i", 1.2)):
    laugh = np.zeros(int((count * gap + 0.25) * RATE))
    for index in range(count):
        add(laugh, vowel_of(tuple(f * size for f in FORMS[form]), base * (1 - 0.06 * index), 0.14, -0.2, False, 0.7, 0.0, False) * (1 - 0.13 * index), index * gap)
    save(f"tawa_{who}", laugh, 0.45, side=-0.45 if who == "damar" else 0.45)
cluck = np.zeros(int(0.55 * RATE))
for at_, pitch_ in ((0.0, 250), (0.13, 262), (0.27, 390)):
    add(cluck, vowel_of(tuple(f * 1.38 for f in FORMS["o"]), pitch_, 0.10, 0.5, True, 0.05, 0.0, True), at_)
save("tawa_jago", cluck, 0.45)

# ---- Langkah di batu ----
# Ditaruh paling akhir supaya bunyi acak yang lain tidak berubah. Batu tidak bergetar: hantamannya pendek, kering, dan ada butir pasirnya.
for n in range(4):
    k = 1 + 0.07 * (n - 1.5)
    t = time(0.16)
    grit = band(noise(0.16), 2600, 7800) * np.exp(-((t - 0.035) / 0.022) ** 2) * (0.55 + 0.45 * np.sin(2 * np.pi * (58 + 9 * n) * t))
    tap = band(noise(0.16), 900 * k, 3000 * k) * np.exp(-t * 130) * 1.6 + 0.5 * np.sin(2 * np.pi * 410 * k * t) * np.exp(-t * 120)
    save(f"langkah_batu{n}", thud(0.16, 104 * k, 62, 250, 1500, 0.7) * 0.7 + tap + 0.45 * grit + 0.8 * late(band(noise(0.16), 1000 * k, 4200) * np.exp(-t * 85), 0.045), 0.40, side=-0.4)
    save(f"langkah_ubin{n}", thud(0.16, 126 * k, 58, 250, 1400, 0.6) * 0.8 + 0.8 * tap + 0.35 * grit, 0.40, side=0.4)

# ---- Tangga ambruk ----
# Acakannya sendiri, supaya bunyi yang lain tidak berubah.
rng = np.random.default_rng(58)
# Lonceng makan dari kuningan kecil: pukulan logam, lalu dua nada yang saling bergetar.
t = time(1.9)
strike = np.zeros(int(1.9 * RATE))
for at, loud in ((0.0, 1.0), (0.16, 0.75), (0.31, 0.9), (0.47, 0.6)):
    q = time(1.9 - at)
    add(strike, loud * sum(np.sin(2 * np.pi * f * q) * np.exp(-q * d) * g for f, d, g in ((1318, 2.6, 0.8), (1327, 2.9, 0.6), (2790, 4.5, 0.45), (4210, 8.0, 0.25), (6120, 15.0, 0.14)))
        + 0.3 * loud * band(noise(1.9 - at), 3000, 9000) * np.exp(-q * 180), at)
save("lonceng_makan", strike, 0.45, side=0.3)
# Terlempar ke atas: angin yang naik nadanya, cepat datang dan pelan pergi.
t = time(0.62)
rise = np.clip(t / 0.62, 0, 1)
gust = sum(band(noise(0.62), lo, lo * 1.9) * np.exp(-((rise - at) / 0.22) ** 2) for lo, at in ((320, 0.12), (620, 0.30), (1150, 0.48), (2100, 0.66)))
save("wusss", gust * np.sin(np.pi * rise ** 0.6), 0.42, side=0.35)
# Karung jagung jatuh: badan karung yang berat, lalu butirannya berhamburan.
t = time(1.1)
fall = thud(1.1, 62, 11, 90, 900, 1.0) * 1.2 + 0.6 * band(noise(1.1), 300, 2400) * np.exp(-t * 16)
for at in np.sort(rng.exponential(0.22, 60)):
    if at < 0.95:
        q = time(0.03)
        add(fall, band(noise(0.03), 1800, 6500) * np.exp(-q * 240) * rng.uniform(0.05, 0.22), at + 0.05)
save("karung", fall, 0.5, side=-0.35)
# Ayam betina: "kok" pendek beberapa kali, dan yang terakhir melengking kalau kaget.
for n, notes in enumerate((((0.0, 300, 0.5), (0.15, 318, 0.5), (0.29, 470, 0.9)), ((0.0, 330, 0.4), (0.12, 520, 1.0)), ((0.0, 285, 0.5), (0.14, 296, 0.45), (0.27, 306, 0.5), (0.43, 430, 0.8)))):
    call = np.zeros(int(0.72 * RATE))
    for at, pitch, bend in notes:
        add(call, vowel_of((640, 1250, 3300), pitch, 0.12, bend, True, 0.10, 0.03, False), at)
    save(f"kotek{n}", call, 0.4, side=-0.4)

# Biji jagung sebesar bantal menggelinding di papan: gemuruh pendek yang berdenyut tiap bijinya berguling.
rng = np.random.default_rng(71)
t = time(0.5)
roll = band(noise(0.5), 90, 620) * (0.55 + 0.45 * np.sin(2 * np.pi * (5 + 9 * t) * t)) * np.clip(t / 0.05, 0, 1) * np.exp(-((t - 0.2) / 0.17) ** 2)
save("gelinding", roll + 0.25 * band(noise(0.5), 1400, 3600) * np.exp(-((t - 0.24) / 0.08) ** 2), 0.4, side=0.25)
# Paruh mematuk biji di tanah: dua ketukan kecil.
peck = np.zeros(int(0.3 * RATE))
for at, loud in ((0.0, 1.0), (0.13, 0.75)):
    q = time(0.07)
    add(peck, loud * (np.sin(2 * np.pi * 1150 * q) * np.exp(-q * 130) + 0.6 * band(noise(0.07), 1500, 5200) * np.exp(-q * 190)), at)
save("patuk", peck, 0.34, side=-0.2)

# ---- Mata Air Kakek ----
rng = np.random.default_rng(83)
# Roda lori di rel: dengung besi, dan satu ketukan tiap sambungan rel. Diulang terus, kerasnya mengikuti lajunya.
t = time(2.0)
rail = band(noise(2.0), 140, 520) * (1 + 0.3 * np.sin(2 * np.pi * 6 * t)) + 0.35 * band(noise(2.0), 1500, 3200) * (0.5 + 0.5 * np.sin(2 * np.pi * 3 * t)) ** 3
rail = 0.2 * rail / np.std(rail)
for at in (0.0, 0.11, 1.0, 1.11):
    q = time(0.25)
    add(rail, 0.8 * (np.sin(2 * np.pi * 178 * q) * np.exp(-q * 34) + 0.5 * np.sin(2 * np.pi * 690 * q) * np.exp(-q * 45)), at)
save("lori", rail, 0.5, edges=False)
# Air bah: gemuruh yang dalam di bawah desisnya.
t = time(3.0)
rush = band(noise(3.0), 60, 300) * 2.2 + band(noise(3.0), 300, 1800) * (1 + 0.2 * np.sin(2 * np.pi * 2 * t)) + 0.4 * band(noise(3.0), 1800, 6000)
save("deras", rush, 0.6, edges=False)
# Kelelawar: decit pendek yang meluncur turun, beberapa ekor bersamaan.
for n, count in enumerate((3, 5, 4)):
    call = np.zeros(int(0.5 * RATE))
    for k in range(count):
        q = time(0.045 + 0.02 * rng.random())
        high = rng.uniform(5200, 7800)
        add(call, np.sin(2 * np.pi * np.cumsum(high * (1 - 0.42 * q / q[-1])) / RATE) * np.sin(np.pi * q / q[-1]) ** 1.2 * rng.uniform(0.5, 1.0), 0.02 + k * 0.085 + 0.02 * rng.random())
    save(f"kelelawar{n}", call, 0.26, side=-0.25)
# Akar putus: serat-serat kecil berderak makin rapat, lalu patah.
t = time(0.95)
crack = np.zeros(len(t))
for at in np.sort(0.34 * rng.random(26) ** 0.55):
    q = time(0.03)
    add(crack, band(noise(0.03), 700, 4200) * np.exp(-q * 200) * rng.uniform(0.15, 0.6), at)
snap = np.where(t > 0.36, np.exp(-(t - 0.36) * 26), 0)
crack += snap * (1.6 * band(noise(0.95), 300, 3200) + 0.9 * np.sin(2 * np.pi * 96 * t)) + 0.35 * np.where(t > 0.4, np.exp(-(t - 0.4) * 7), 0) * band(noise(0.95), 200, 1200)
save("akar_putus", crack, 0.62)
# Rantai: mata rantai besi berbenturan beruntun.
links = np.zeros(int(1.0 * RATE))
for at in np.cumsum(rng.uniform(0.025, 0.085, 13)):
    q = time(0.22)
    base = rng.uniform(1500, 2500)
    add(links, rng.uniform(0.35, 1.0) * sum(np.sin(2 * np.pi * base * r * q) * np.exp(-q * d) * g for r, d, g in ((1, 26, 1), (1.62, 34, 0.7), (2.71, 48, 0.4))), at)
save("rantai", links + 0.10 * band(noise(1.0), 200, 900) * np.exp(-time(1.0) * 4), 0.42)

# ---- Oyen raksasa ----
# Raungannya dua lapis: geraman rendah yang terasa di dada, dan jeritan kucing di atasnya. Di bawah semuanya ada dengung 38 Hz.
t = time(1.9)
shape = np.minimum(1, t / 0.18) * np.exp(-np.maximum(t - 1.0, 0) * 3.6)
low = np.cumsum(58 + 34 * np.sin(np.pi * np.minimum(t / 1.5, 1)) + 4 * np.sin(2 * np.pi * 6 * t)) / RATE
high = np.cumsum(250 + 170 * np.sin(np.pi * np.minimum(t / 1.3, 1)) ** 2 + 9 * np.sin(2 * np.pi * 31 * t)) / RATE
save("raung", ((band(2 * (low % 1.0) - 1, 45, 1100) + 0.4 * band(noise(1.9), 180, 1900)) * (0.62 + 0.38 * np.sin(2 * np.pi * 23 * t)) + 0.42 * band(2 * (high % 1.0) - 1, 420, 2900) * np.clip((t - 0.1) / 0.3, 0, 1) + 0.5 * np.sin(2 * np.pi * 38 * t)) * shape, 0.92)
# Langkah kaki sebesar gerobak: dentum tumpul dan kerikil yang melompat.
save("langkah_raksasa", thud(0.55, 41, 10, 40, 420, 0.8) + 0.12 * band(noise(0.55), 1800, 5200) * np.exp(-time(0.55) * 16), 0.8, side=-0.2)
# Detak jantung Damar: dua ketukan, yang kedua lebih pelan.
t = time(0.42)
beat_ = lambda at_, g: g * np.sin(2 * np.pi * np.cumsum(46 + 40 * np.exp(-np.maximum(t - at_, 0) * 45)) / RATE) * np.exp(-np.maximum(t - at_, 0) * 24) * (t >= at_)
save("jantung", beat_(0.0, 1.0) + beat_(0.17, 0.62), 0.75, side=-0.5)

# ---- Angkot Bang Togar ----
# Klakson tiga nada: dua corong yang tidak pernah pas nadanya.
t = time(1.05)
horn = np.zeros(len(t))
for start, stop, freq in ((0.0, 0.17, 392.0), (0.21, 0.38, 494.0), (0.42, 0.95, 587.0)):
    on = np.clip((t - start) / 0.012, 0, 1) * np.clip((stop - t) / 0.05, 0, 1)
    phase = 2 * np.pi * freq * t
    horn += on * sum(np.sign(np.sin(phase * k + 0.6 * np.sin(2 * np.pi * 7 * t))) * g for k, g in ((1.0, 1.0), (1.262, 0.7)))
save("klakson", band(horn, 320, 3600), 0.5)
# Mesin tua yang menggerung, berulang tanpa sambungan: semua getarannya kelipatan dari panjangnya.
t = time(2.0)
putt = sum(np.sin(2 * np.pi * 27 * k * t + 1.3 * k) * g for k, g in ((1, 1.0), (2, 0.8), (3, 0.55), (4, 0.4), (6, 0.25), (9, 0.12)))
rattle = band(noise(2.0), 260, 1500) * (0.55 + 0.45 * np.sin(2 * np.pi * 27 * t))
rattle = rattle * np.clip(np.minimum(t, 2.0 - t) / 0.06, 0.25, 1)
save("mesin_angkot", putt * (0.9 + 0.1 * np.sin(2 * np.pi * 3 * t)) + 0.5 * rattle, 0.4)

# ---- Angin naik yang memutar daun: desau yang naik, dengan gemerisik daun kering ----
t = time(1.5)
gust = np.sin(np.pi * np.clip(t / 1.5, 0, 1)) ** 1.6
rustle = np.zeros(len(t))
for start in rng.uniform(0.15, 1.15, 34) if "rng" in globals() else np.linspace(0.15, 1.15, 34):
    rustle += (t >= start) * np.exp(-np.maximum(t - start, 0) * 90)
save("angin_naik", gust * (band(noise(1.5), 240, 1100) * (1 - t / 1.8) + band(noise(1.5), 700, 2600) * (t / 1.5) * 0.7) + 0.35 * gust * np.minimum(rustle, 1.4) * band(noise(1.5), 2600, 7000), 0.55)
