"""Suasana dan musik: alas suara tiap tempat, bunyi kecil yang muncul acak, dan satu lagu untuk tiap bagian bab.

Semua lagu memakai tangga nada slendro dan potongan lagu Nenek yang sama, hanya alat dan iramanya yang berbeda.
Semua alas bisa diulang tanpa sambungan. Dipanggil oleh game lewat RdtAmbience.cpp.

Jalankan: python Tools/buat_suasana.py  (perlu numpy)
"""
import os
import wave

import numpy as np

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "suara")
RATE = 44100
rng = np.random.default_rng(2024)
TAU = 2 * np.pi


def time(seconds):
    return np.arange(int(round(seconds * RATE))) / RATE


def noise(seconds):
    return rng.uniform(-1, 1, int(round(seconds * RATE)))


def band(signal, low, high):
    """Saringan pita di ranah frekuensi, jadi hasilnya mulus kalau diulang."""
    spectrum = np.fft.rfft(signal)
    freq = np.fft.rfftfreq(len(signal), 1 / RATE)
    gain = 1 / (1 + (freq / high) ** 6) * (1 - 1 / (1 + (freq / max(low, 1)) ** 6))
    return np.fft.irfft(spectrum * gain, len(signal))


def add(track, signal, at, gain=1.0):
    """Menumpuk bunyi. Ekor yang lewat ujung kembali ke awal, supaya bisa diulang tanpa putus."""
    index = (int(at * RATE) + np.arange(len(signal))) % len(track)
    np.add.at(track, index, signal * gain)


def swell(seconds, *waves):
    """Naik turun pelan. Tiap gelombang (banyaknya per putaran, besar, geser), jadi ujungnya bertemu awalnya."""
    t = time(seconds)
    return 1 + sum(size * np.sin(TAU * count * t / seconds + shift) for count, size, shift in waves)


def room(signal, seconds, wet, low=250, high=4200):
    """Gema ruangan. Dua gema yang berbeda untuk telinga kiri dan kanan membuatnya lapang."""
    ears = []
    for _ in range(2):
        tail = np.zeros(len(signal))
        long = min(len(signal), int(seconds * RATE))
        t = np.arange(long) / RATE
        tail[:long] = rng.normal(0, 1, long) * np.exp(-6.9 * t / seconds) * np.minimum(1, t / 0.012)
        tail = band(tail, low, high)
        tail /= np.sqrt(np.sum(tail ** 2))
        ears.append(signal + wet * np.fft.irfft(np.fft.rfft(signal) * np.fft.rfft(tail), len(signal)))
    return np.stack(ears, 1)


def lean(signal, side):
    """Satu bunyi ke kiri (-1) atau kanan (1), dengan kekuatan total yang tetap."""
    angle = (side + 1) * np.pi / 4
    return np.stack([signal * np.cos(angle), signal * np.sin(angle)], 1) * np.sqrt(2)


def save(name, pair, loud, loop=False):
    """loud = kekuatan rata-rata yang dituju. Puncaknya ditahan supaya tidak pernah pecah."""
    pair = np.array(pair, dtype=float)
    if not loop:
        a, b = int(0.004 * RATE), int(0.04 * RATE)
        pair[:a] *= np.linspace(0, 1, a)[:, None]
        pair[-b:] *= np.linspace(1, 0, b)[:, None]
    pair -= pair.mean(0)
    pair *= loud / np.sqrt(np.mean(pair ** 2))
    peak = np.max(np.abs(pair))
    if peak > 0.8:
        pair *= 0.8 / peak
    path, data = os.path.join(OUT, f"S_{name}.wav"), (pair * 32767).astype("<i2").tobytes()
    if os.path.exists(path):
        with wave.open(path, "rb") as file:
            if file.readframes(file.getnframes()) == data:
                return
    with wave.open(path, "wb") as file:
        file.setnchannels(2)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(data)
    seam = np.max(np.abs(pair[0] - pair[-1])) / max(np.max(np.abs(np.diff(pair, axis=0))), 1e-9)
    print(f"SUASANA {name} {len(pair) / RATE:.1f} dtk rms={np.sqrt(np.mean(pair ** 2)):.3f} puncak={np.max(np.abs(pair)):.2f} sambungan={seam:.2f}")


# ---- Alas suara. Damar di kiri, Kirana di kanan, tetapi tidak pernah penuh di satu telinga. ----
LEFT, RIGHT = -0.55, 0.55


def bed(name, signal, side, loud):
    """Alas sedikit melebar: dua salinan bergeser waktu, supaya terasa di sekeliling dan bukan dari satu titik."""
    pair = lean(signal, side) + 0.55 * lean(np.roll(signal, int(0.37 * len(signal))), side * 0.1)
    save(name, pair, loud, loop=True)


long = 24.0
wind = band(noise(long), 90, 520) * swell(long, (1, 0.35, 0), (3, 0.22, 1.1), (5, 0.12, 2.0))
leaves = band(noise(long), 2200, 7800) * swell(long, (2, 0.45, 0.4), (5, 0.3, 2.2), (9, 0.15, 0.3)) ** 2
bed("alam_halaman", wind + 0.10 * leaves, LEFT, 0.040)

# Sungai: desis airnya rata, lalu ratusan gelembung kecil yang nadanya naik saat pecah.
river = band(noise(long), 350, 2600) * swell(long, (3, 0.10, 0.2), (7, 0.08, 1.7)) + 0.6 * band(noise(long), 120, 420)
river *= 0.18 / np.std(river)
for at in rng.uniform(0, long, 520):
    q = time(rng.uniform(0.03, 0.10))
    base = rng.uniform(380, 1500)
    add(river, np.sin(TAU * np.cumsum(base * (1 + 2.2 * q)) / RATE) * np.exp(-q * 45) * np.minimum(1, q / 0.003), at, rng.uniform(0.05, 0.26))
bed("alam_sungai", river, LEFT, 0.045)
bed("alam_lembah", wind * 0.8 + 0.22 * leaves, LEFT, 0.034)

# Loteng: angin menyelinap lewat celah genteng dan bersiul pelan di dua nada.
whistle = sum(band(noise(long), f * 0.985, f * 1.015) * np.maximum(0, swell(long, (n, 0.9, p)) - 0.7) for f, n, p in ((392, 2, 0.0), (523, 3, 1.9)))
bed("alam_loteng", band(noise(long), 70, 340) * swell(long, (2, 0.4, 0.8), (5, 0.2, 0.1)) + 1.1 * whistle, RIGHT, 0.036)

# Gudang bawah: dengung rendah dan udara lembap.
t = time(long)
drone = sum(np.sin(TAU * round(f * long) / long * t + p) * swell(long, (n, 0.5, p)) * g for f, n, p, g in ((55, 1, 0.3, 1.0), (82.5, 2, 1.4, 0.5), (110, 3, 2.6, 0.3)))
bed("alam_gudang", 0.35 * drone * np.std(wind) + band(noise(long), 60, 260) * 0.9, RIGHT, 0.036)

# Ruang raksasa: detak jam dinding yang jadi sebesar menara, dan gemuruh ruangan yang luas.
giant = band(noise(long), 40, 180) * swell(long, (1, 0.3, 0.0), (3, 0.2, 1.0))
giant /= np.std(giant)
for beat in range(int(long / 1.5)):
    q = time(0.9)
    low = 104 if beat % 2 else 131
    tock = np.sin(TAU * low * q) * np.exp(-q * 9) + 0.5 * np.sin(TAU * low * 3.9 * q) * np.exp(-q * 26) + 0.3 * band(noise(0.9), 500, 2400) * np.exp(-q * 60)
    add(giant, tock, beat * 1.5, 2.2)
save("alam_raksasa", room(giant, 1.6, 0.5, 80, 1800) * np.array([0.62, 1.3]), 0.040, loop=True)

high = band(noise(long), 160, 1100) * swell(long, (2, 0.35, 0.0), (5, 0.25, 0.9), (11, 0.12, 0.2))
bed("alam_langit", high + 0.25 * band(noise(long), 1200, 4200) * swell(long, (3, 0.5, 0.0)), -0.15, 0.045)


# ---- Bunyi kecil. Tiap nama punya beberapa rekaman dari arah yang berbeda. ----
def chirp(notes, wobble=0.0):
    """notes = (mulai, panjang, nada awal, nada akhir, keras)."""
    track = np.zeros(int((max(at + size for at, size, *_ in notes) + 0.05) * RATE))
    for at, size, start, end, loud in notes:
        q = time(size)
        pitch = start + (end - start) * (q / size) + wobble * start * np.sin(TAU * 34 * q)
        phase = TAU * np.cumsum(pitch) / RATE
        add(track, (np.sin(phase) + 0.18 * np.sin(2 * phase)) * np.sin(np.pi * q / size) ** 1.3 * loud, at)
    return track


def far(name, signal, side, loud, seconds=1.1, wet=0.45):
    """Bunyi di tempat terbuka atau di ruangan: ditambah ekor gema, lalu diarahkan."""
    padded = np.concatenate([signal, np.zeros(int(seconds * RATE))])
    save(name, room(padded, seconds, wet) * lean(np.ones(1), side), loud)


# Kutilang: siulan pendek yang meloncat-loncat. Tiap rekaman kalimatnya berbeda.
songs = [((0, .10, 2300, 2700, 1), (.14, .08, 3100, 2600, .8), (.26, .16, 2500, 3300, 1)),
         ((0, .07, 3300, 2900, .8), (.11, .07, 3300, 2900, .9), (.22, .07, 3300, 2900, 1), (.36, .20, 2600, 2200, .8)),
         ((0, .18, 2100, 2900, 1), (.24, .10, 3400, 3000, .7), (.38, .10, 3400, 2500, .8)),
         ((0, .09, 2800, 3500, .8), (.13, .09, 2500, 3100, .9), (.27, .09, 2800, 3500, 1), (.40, .24, 3000, 2300, .7)),
         ((0, .30, 2400, 2550, .7), (.38, .06, 3600, 3300, 1), (.46, .06, 3600, 3300, .8))]
for index, song in enumerate(songs):
    far(f"alam_burung{index}", chirp(song, 0.004), (-0.9, -0.25, -0.65, -0.1, -0.8)[index], 0.035)
# Tekukur: rendah dan bulat, "te-kuk-kuuur".
for index, base in enumerate((560, 520)):
    q = ((0, .15, base, base * 1.06, .7), (.22, .15, base * 1.05, base * 1.10, .8), (.45, .62, base * 1.12, base * 0.94, 1))
    far(f"alam_tekukur{index}", chirp(q, 0.012), (-0.35, -0.85)[index], 0.045, 1.4, 0.6)
# Burung lembah: lebih tinggi dan lebih cepat, bersahutan dengan gemanya.
for index, (count, base) in enumerate(((6, 4100), (4, 3700), (8, 4500))):
    far(f"alam_pipit{index}", chirp([(n * .075, .05, base * (1 + .05 * (n % 3)), base * .86, .6 + .4 * n / count) for n in range(count)]), (-0.7, -0.2, -0.45)[index], 0.028, 1.6, 0.7)
# Kodok: deretan letupan rendah yang diayak rongga mulut.
for index, (count, rate, low) in enumerate(((9, 26, 480), (7, 19, 360), (12, 31, 610))):
    long = count / rate + 0.15
    q = time(long)
    pulses = np.maximum(0, np.cos(TAU * rate * q)) ** 6 * (q < count / rate)
    voice = band(pulses * (np.sin(TAU * low * q) + 0.6 * np.sin(TAU * low * 2.3 * q) + 0.2 * noise(long)), 200, 2400)
    far(f"alam_kodok{index}", np.concatenate([voice, voice * 0.8]), (-0.85, -0.3, -0.6)[index], 0.045, 0.9, 0.35)
# Lebah lewat: dengung yang mendekat lalu menjauh, nadanya turun setelah lewat.
for index, base in enumerate((205, 236)):
    q = time(2.4)
    pass_by = np.tanh((q - 1.2) * 3)
    phase = TAU * np.cumsum(base * (1 - 0.05 * pass_by) * (1 + 0.012 * np.sin(TAU * 7 * q))) / RATE
    buzz = sum(np.sin(n * phase) / n for n in range(1, 14)) / (1 + ((q - 1.2) * 3.2) ** 2)
    across = (0.75 * pass_by) * (1 if index else -1) - 0.2
    angle = (np.clip(across, -1, 1) + 1) * np.pi / 4
    save(f"alam_lebah{index}", np.stack([buzz * np.cos(angle), buzz * np.sin(angle)], 1), 0.030)
# Embusan angin yang membawa daun. Panjangnya sama dengan embusan di RdtLife.
for index, peak in enumerate((1.1, 1.5, 0.9)):
    q = time(3.4)
    shape = (q / peak) ** 1.6 * np.exp(1.6 * (1 - q / peak))
    gust = band(noise(3.4), 140, 900) * shape + 0.34 * band(noise(3.4), 1900, 7600) * shape ** 1.7 * (0.7 + 0.3 * np.sin(TAU * 6 * q))
    save(f"alam_embus{index}", lean(gust, (-0.6, -0.2, -0.8)[index]), 0.060)
# Lonceng bambu di teras: dua sampai empat bilah berbenturan.
SLENDRO = [2 ** (c / 1200) for c in (0, 240, 480, 720, 960)]


def step(degree, base=261.6):
    return base * SLENDRO[degree % 5] * 2.0 ** (degree // 5)


def bamboo(freq, seconds=0.5):
    q = time(seconds)
    return (np.sin(TAU * freq * q) * np.exp(-q * 13) + 0.45 * np.sin(TAU * freq * 2.71 * q) * np.exp(-q * 26) + 0.2 * band(noise(seconds), 900, 4200) * np.exp(-q * 120))


for index, knocks in enumerate((((0, 7), (.16, 9), (.41, 6)), ((0, 9), (.21, 8)), ((0, 6), (.12, 8), (.30, 7), (.62, 9)))):
    track = np.zeros(int(1.3 * RATE))
    for at, degree in knocks:
        add(track, bamboo(step(degree)), at, rng.uniform(0.6, 1.0))
    far(f"alam_bambu{index}", track, (-0.5, -0.9, -0.3)[index], 0.030, 1.0, 0.35)

# Di dalam: kayu tua yang mengendur, gelas yang bersentuhan, tetes air, dan tikus kecil di loteng.
for index, base in enumerate((172, 140)):
    q = time(0.5)
    knock = np.sin(TAU * base * q) * np.exp(-q * 32) + 0.6 * np.sin(TAU * base * 2.6 * q) * np.exp(-q * 55) + 0.25 * band(noise(0.5), 400, 2400) * np.exp(-q * 90)
    far(f"alam_ketuk{index}", np.concatenate([knock, np.zeros(int((0.05 + 0.1 * index) * RATE)), 0.6 * knock]), (0.8, 0.2)[index], 0.030, 0.8, 0.5)
for index, base in enumerate((2350, 2790)):
    q = time(0.9)
    glass = sum(np.sin(TAU * base * r * q) * np.exp(-q * d) * g for r, d, g in ((1, 7, 1), (2.32, 12, 0.5), (3.9, 20, 0.25)))
    far(f"alam_gelas{index}", glass, (0.35, 0.85)[index], 0.022, 0.8, 0.4)
for index, base in enumerate((980, 1240, 820)):
    q = time(0.22)
    drop = np.sin(TAU * np.cumsum(base * (0.72 + 1.3 * q / 0.22)) / RATE) * np.exp(-q * 24) * np.minimum(1, q / 0.002)
    far(f"alam_tetes{index}", drop, (0.25, 0.85, 0.55)[index], 0.026, 2.0, 1.1)
for index, count in enumerate((3, 5)):
    far(f"alam_cicit{index}", chirp([(n * .09, .045, 5200 + 240 * (n % 2), 5900, 1) for n in range(count)]), (0.9, 0.4)[index], 0.016, 0.7, 0.5)


# ---- Musik ----
def bell(freq, seconds=2.4, soft=0.6):
    q = time(seconds)
    return sum(g * np.sin(TAU * freq * r * q) * np.exp(-d * q) for r, g, d in ((1.0, 1.0, 1.6), (2.01, 0.35, 2.6), (2.76, 0.22 * soft, 4.0), (5.40, 0.10 * soft, 7.0)))


def pluck(freq, seconds=0.7):
    """Petikan senar kecil: nada tinggi padam lebih dulu."""
    q = time(seconds)
    return sum(np.sin(TAU * freq * n * (1 + 0.0004 * n * n) * q) / n * np.exp(-q * (4.0 + 2.6 * n)) for n in range(1, 9)) * np.minimum(1, q / 0.002)


def gambang(freq, seconds=0.45):
    q = time(seconds)
    return np.sin(TAU * freq * q) * np.exp(-q * 9) + 0.32 * np.sin(TAU * freq * 3.93 * q) * np.exp(-q * 24) + 0.10 * np.sin(TAU * freq * 9.2 * q) * np.exp(-q * 50)


def suling(freq, seconds):
    """Seruling bambu: napas di awal, getar yang baru muncul setelah nadanya mantap."""
    q = time(seconds + 0.12)
    shake = 0.007 * np.clip((q - 0.22) * 3, 0, 1) * np.sin(TAU * 5.1 * q)
    scoop = -0.030 * np.exp(-q * 32)
    phase = TAU * np.cumsum(freq * (1 + shake + scoop)) / RATE
    shape = np.minimum(1, q / 0.07) * np.minimum(1, (seconds + 0.12 - q) / 0.12)
    air = band(rng.uniform(-1, 1, len(q)), freq * 0.9, freq * 2.4)
    return (np.sin(phase) + 0.30 * np.sin(2 * phase) + 0.10 * np.sin(3 * phase) + air * (0.10 + 0.5 * np.exp(-q * 26))) * shape


def pad(freqs, seconds):
    q = time(seconds)
    shape = np.sin(np.pi * np.clip(q / seconds, 0, 1)) ** 0.7
    return sum(np.sin(TAU * f * n * (1 + d) * q + n) / n ** 1.8 for f in freqs for n in range(1, 5) for d in (-0.0016, 0.0016)) * shape / len(freqs)


def bass(freq, seconds=0.6):
    q = time(seconds)
    return (np.sin(TAU * freq * q) + 0.45 * np.sin(TAU * freq * 2 * q) * np.exp(-q * 6) + 0.2 * np.sin(TAU * freq * 3 * q) * np.exp(-q * 12)) * np.exp(-q * 3.4) * np.minimum(1, q / 0.004)


def dung(seconds=0.32):
    q = time(seconds)
    return np.sin(TAU * np.cumsum(78 + 60 * np.exp(-q * 34)) / RATE) * np.exp(-q * 11)


def tak(seconds=0.12):
    q = time(seconds)
    return (np.sin(TAU * 410 * q) * np.exp(-q * 48) + 0.8 * band(noise(seconds), 900, 4200) * np.exp(-q * 70))


def shaker(seconds=0.07):
    q = time(seconds)
    return band(noise(seconds), 4800, 11000) * np.exp(-q * 60) * np.minimum(1, q / 0.006)


# Potongan lagu Nenek (ketukan, nada, panjang), delapan birama. Semua lagu memutarnya dengan caranya sendiri.
THEME = [(0, 4, 1), (1, 3, .5), (1.5, 4, .5), (2, 5, 2), (4, 3, 1), (5, 2, 1), (6, 3, 2), (8, 1, 1), (9, 2, .5), (9.5, 3, .5), (10, 2, 2), (12, 0, 2), (14, 1, 2),
         (16, 4, 1), (17, 5, .5), (17.5, 6, .5), (18, 5, 2), (20, 4, 1), (21, 3, 1), (22, 4, 2), (24, 2, 1), (25, 3, .5), (25.5, 2, .5), (26, 1, 2), (28, 0, 2), (30, 2, 2)]
# Jawabannya, dan bagian tengah yang lebih lapang.
REPLY = [(0, 5, 1.5), (1.5, 6, .5), (2, 7, 2), (4, 6, 1), (5, 5, 1), (6, 4, 2), (8, 3, 1.5), (9.5, 4, .5), (10, 5, 2), (12, 4, 1), (13, 3, 1), (14, 2, 2),
         (16, 5, 1.5), (17.5, 6, .5), (18, 7, 1), (19, 8, 1), (20, 7, 2), (22, 5, 2), (24, 4, 1), (25, 3, 1), (26, 2, 1), (27, 1, 1), (28, 0, 4)]
ROOTS = (0, 2, 1, 0, 3, 2, 1, 0)
CHORDS = {0: (0, 2, 4), 1: (1, 3, 5), 2: (2, 4, 6), 3: (3, 5, 7)}


class Score:
    """Selembar lagu: bars birama, tempo ketukan per menit."""

    def __init__(self, bars, tempo):
        self.beat = 60 / tempo
        self.dry = np.zeros(int(round(bars * 4 * self.beat * RATE)))

    def put(self, sound, at, gain, swing=0.0):
        # Setengah ketukan sedikit ditunda, dan kerasnya tidak pernah persis sama, seperti dimainkan tangan.
        late = swing if abs(at % 1 - 0.5) < 0.01 else 0.0
        add(self.dry, sound, (at + late) * self.beat + rng.uniform(0, 0.007), gain * rng.uniform(0.86, 1.0))

    def tune(self, notes, start, voice, gain, up=0, every=1.0):
        for at, degree, size in notes:
            self.put(voice(step(degree + up), size * every * self.beat), start + at * every, gain)

    def finish(self, name, seconds=1.8, wet=0.30, loud=0.085):
        save(name, room(self.dry, seconds, wet), loud, loop=True)


struck = lambda tone, long=None: (lambda freq, seconds: tone(freq, long) if long else tone(freq))

# Rumah (lemari dan keran): petikan jenaka, kotak musik menyahut.
s = Score(32, 100)
for part in range(4):
    start = part * 32
    s.tune(REPLY if part == 2 else THEME, start, struck(pluck, 0.9) if part % 2 == 0 else struck(bell, 1.8), 0.34 if part % 2 == 0 else 0.20, up=5)
    for bar, root in enumerate(ROOTS):
        at = start + bar * 4
        s.put(bass(step(root) / 2), at, 0.42)
        s.put(bass(step(root + 2) / 2), at + 2, 0.30)
        for half in (1, 3):
            for degree in CHORDS[root][:2]:
                s.put(pluck(step(degree), 0.35), at + half, 0.13)
        if part != 0:
            for half in (0.5, 1.5, 2.5, 3.5):
                s.put(shaker(), at + half, 0.05, 0.06)
s.finish("lagu_rumah")

# Lembah (kincir): seruling berjalan di atas gambang.
s = Score(32, 92)
for part in range(4):
    start = part * 32
    if part != 2:
        s.tune(THEME if part != 1 else REPLY, start, suling, 0.20, up=5)
    for bar, root in enumerate(ROOTS):
        at = start + bar * 4
        s.put(bass(step(root) / 2, 1.0), at, 0.36)
        for k, pick in enumerate((0, 2, 1, 2, 0, 2, 1, 2)):
            s.put(gambang(step(CHORDS[root][pick])), at + k * 0.5, 0.15 if k % 2 == 0 else 0.10, 0.05)
        s.put(dung(), at, 0.20)
        s.put(tak(), at + 2, 0.06)
        s.put(tak(), at + 3.5, 0.04)
    if part == 2:
        s.tune([(at, degree, size) for at, degree, size in REPLY if at % 2 == 0], start, struck(bell, 2.2), 0.16, up=5)
s.finish("lagu_lembah", 2.2, 0.38)

# Dapur (sup): bas melompat, bunyi panci kecil, lagu Nenek dipotong pendek-pendek.
s = Score(32, 116)
for part in range(4):
    start = part * 32
    s.tune(THEME if part in (0, 3) else REPLY, start, struck(gambang), 0.30, up=5)
    if part in (1, 3):
        s.tune([(at + 0.5, degree, size) for at, degree, size in THEME if size >= 1], start, struck(pluck, 0.3), 0.12, up=8)
    for bar, root in enumerate(ROOTS):
        at = start + bar * 4
        for half, degree in ((0, 0), (1, 2), (2, 0), (3, 3)):
            s.put(bass(step(root + degree) / 2, 0.35), at + half, 0.40 if half % 2 == 0 else 0.26)
        for half in range(8):
            s.put(shaker(), at + half * 0.5, 0.06 if half % 2 else 0.035, 0.07)
        s.put(tak(), at + 1, 0.10)
        s.put(tak(), at + 3, 0.10)
        if bar % 4 == 3:
            q = time(0.5)
            s.put(sum(np.sin(TAU * f * q) * np.exp(-q * 12) for f in (1240, 2870)), at + 3.5, 0.06)
s.finish("lagu_dapur", 1.2, 0.22)

# Langit (balon): seruling tinggi, nada berputar seperti baling-baling.
s = Score(32, 84)
for part in range(4):
    start = part * 32
    if part != 1:
        s.tune(REPLY if part in (0, 3) else THEME, start, suling, 0.19, up=5)
    for bar, root in enumerate(ROOTS):
        at = start + bar * 4
        s.put(pad([step(d) for d in CHORDS[root]], 4.4 * s.beat), at, 0.15)
        s.put(bass(step(root) / 2, 1.6), at, 0.34)
        for k in range(8):
            s.put(bell(step(CHORDS[root][k % 3] + 5), 1.0, 0.3), at + k * 0.5, 0.075 if part else 0.05)
        if part in (2, 3):
            s.put(dung(), at, 0.24)
            s.put(dung(), at + 2.5, 0.14)
s.finish("lagu_langit", 2.8, 0.45)

# Kebun (Kirana kecil hati): lagu yang sama, setengah kecepatan, hampir hanya kotak musik.
s = Score(32, 76)
slow = [(at, degree, size) for at, degree, size in THEME if at % 1 == 0]
for part in range(4):
    start = part * 32
    s.tune(slow if part != 2 else [(at, degree, size) for at, degree, size in REPLY if at % 1 == 0], start, struck(bell, 2.8), 0.24, up=5)
    if part in (1, 3):
        s.tune([(at + 2, degree, 2) for at, degree, size in slow if size >= 2], start, suling, 0.08, up=5)
    for bar, root in enumerate(ROOTS):
        s.put(pad([step(d) / 2 for d in CHORDS[root]], 4.6 * s.beat), start + bar * 4, 0.20)
        s.put(pluck(step(root), 1.0), start + bar * 4 + 2, 0.10)
s.finish("lagu_kebun", 2.6, 0.45, 0.075)

# Oyen (bos): bas mengendap-endap, kendang makin rapat di paruh kedua.
s = Score(32, 132)
SNEAK = [(0, 0, .5), (1, 0, .5), (1.5, 2, .5), (2.5, 1, .5), (3.5, 3, .5), (4, 2, .5), (5, 2, .5), (5.5, 1, .5), (6.5, 0, 1)]
for part in range(4):
    start = part * 32
    for pair in range(4):
        shift = (0, 0, 3, 1)[pair]
        for at, degree, size in SNEAK:
            s.put(bass(step(degree + shift) / 2, 0.30), start + pair * 8 + at, 0.44)
            if part in (1, 3):
                s.put(pluck(step(degree + shift + 5), 0.25), start + pair * 8 + at, 0.12)
    if part >= 1:
        s.tune(THEME if part != 2 else REPLY, start, struck(gambang) if part != 3 else (lambda f, z: suling(f, z) * 0.6), 0.26, up=5)
    for bar in range(8):
        at = start + bar * 4
        for half, loud in ((0, .34), (1.5, .20), (2, .26), (3, .16)) if part < 2 else ((0, .36), (.75, .16), (1.5, .24), (2, .30), (2.75, .16), (3.25, .22), (3.5, .16)):
            s.put(dung(), at + half, loud)
        for half in (1, 3) if part < 2 else (1, 2.5, 3):
            s.put(tak(), at + half, 0.13)
        for half in range(8):
            s.put(shaker(), at + half * 0.5, 0.05)
s.finish("lagu_oyen", 0.9, 0.16, 0.095)

# Teka-teki terpecahkan: ujung lagu Nenek naik ke rumahnya. Semua lagu memakai tangga nada yang sama, jadi sentuhan ini cocok di mana pun.
s = Score(3, 126)
for at, degree in ((0, 5), (0.5, 7), (1, 9), (1.5, 10), (2.5, 12)):
    s.put(bell(step(degree), 2.4), at, 0.34 if degree < 12 else 0.42)
    s.put(pluck(step(degree - 5), 0.6), at, 0.16)
for degree in CHORDS[0]:
    s.put(pluck(step(degree), 1.2), 2.5, 0.18)
s.put(bass(step(0) / 2, 1.4), 2.5, 0.40)
s.put(suling(step(9), 1.6), 2.5, 0.07)
save("tuntas", room(s.dry, 1.8, 0.32), 0.12)


# ---- Kampung di luar pagar: gamelan latihan di balai, dan genta kayu serta lenguh kerbau. Ditaruh paling akhir supaya bunyi lain tidak berubah.
def saron(freq, seconds=1.6):
    q = time(seconds)
    return sum(np.sin(TAU * freq * r * q) * np.exp(-q * d) * g for r, d, g in ((1, 2.6, 1.0), (2.76, 5.5, 0.35), (5.4, 11, 0.12))) * np.minimum(1, q / 0.003)


def kendang(freq, seconds=0.34):
    q = time(seconds)
    return np.sin(TAU * np.cumsum(freq * (1 + 0.5 * np.exp(-q * 34))) / RATE) * np.exp(-q * 13) + 0.12 * band(noise(seconds), 500, 2200) * np.exp(-q * 60)


for index, (notes, pace) in enumerate((((5, 6, 5, 3, 2, 3, 5, 2, 0, 2, 3, 5), 0.40), ((7, 5, 6, 5, 3, 5, 6, 7, 8, 7, 5, 3), 0.36), ((2, 2, 3, 5, 5, 3, 6, 5, 3, 2, 3, 0), 0.44))):
    track = np.zeros(int((len(notes) * pace + 3.2) * RATE))
    for n, degree in enumerate(notes):
        add(track, saron(step(degree, 293.7)), 0.05 + n * pace, 0.7 + 0.3 * (n % 4 == 0))
        if n % 2 == 0:
            add(track, saron(step(degree, 146.8), 2.2), 0.05 + n * pace, 0.5)
        add(track, kendang(88 if n % 4 else 66), 0.05 + n * pace, 0.9 if n % 4 == 0 else 0.5)
        if n % 4 == 3:
            add(track, kendang(140, 0.2), 0.05 + (n + 0.5) * pace, 0.45)
    q = time(3.0)
    gong = sum(np.sin(TAU * 73.4 * r * q + 0.6 * np.sin(TAU * 2.2 * q)) * np.exp(-q * d) * g for r, d, g in ((1, 1.2, 1), (1.52, 2.0, 0.4), (2.05, 2.6, 0.25)))
    add(track, gong, 0.05 + (len(notes) - 1) * pace, 1.6)
    # Terdengar dari jauh: yang tinggi hilang di jalan, gemanya lebih banyak daripada bunyinya.
    shape = np.clip(time(len(track) / RATE) / 0.7, 0, 1) * np.clip((len(track) / RATE - time(len(track) / RATE)) / 1.6, 0, 1)
    save(f"alam_balai{index}", (room(band(track, 90, 1500) * shape, 1.8, 1.5, 120, 1700) * np.array([1.25, 0.75])), 0.026)
for index, (base, long) in enumerate(((96, 1.5), (82, 1.9))):
    track = np.zeros(int((long + 2.4) * RATE))
    for at, high in ((0.0, 1.0), (0.17, 0.86), (0.52, 1.0), (0.70, 0.9), (1.18, 0.84)):
        q = time(0.3)
        add(track, (np.sin(TAU * 610 * high * q) * np.exp(-q * 30) + 0.5 * np.sin(TAU * 1490 * high * q) * np.exp(-q * 55)), at, 0.5)
    q = time(long)
    glide = base * (1 + 0.32 * np.sin(np.pi * np.clip(q / long, 0, 1)) ** 0.8)
    buzz = sum(np.sin(n * TAU * np.cumsum(glide) / RATE) / n for n in range(1, 16))
    mouth = q / long
    voice = band(buzz, 90, 420) * (1 - 0.5 * mouth) + 0.6 * band(buzz, 420, 900) * mouth
    add(track, voice * np.sin(np.pi * np.clip(mouth, 0, 1)) ** 0.6, 1.0, 0.9)
    far(f"alam_kerbau{index}", track, (-0.75, -0.3)[index], 0.034, 1.3, 0.8)
print("SUASANA kampung")


# ---- Gua Mata Air Kakek. Acakannya sendiri, supaya bunyi lain tidak berubah. ----
rng = np.random.default_rng(83)
long = 24.0
t = time(long)
# Udara di ruang batu yang besar: sangat rendah, dan aliran air yang tertahan jauh di balik dinding.
hollow = band(noise(long), 45, 190) * swell(long, (1, 0.35, 0.4), (3, 0.2, 1.9))
hollow /= np.std(hollow)
behind = band(noise(long), 260, 900) * swell(long, (2, 0.25, 0.0), (5, 0.15, 1.2))
behind /= np.std(behind)
hum = sum(np.sin(TAU * round(f * long) / long * t + p) * swell(long, (n, 0.6, p)) * g for f, n, p, g in ((65.4, 1, 0.0, 1.0), (98.0, 2, 1.3, 0.5)))
save("alam_gua", room(hollow + 0.30 * behind + 0.55 * hum, 2.4, 0.7, 70, 1600) * np.array([1.25, 0.72]), 0.040, loop=True)

# Lagu gua: lagu Nenek dipukul satu-satu di bilah kaca, ruang di antaranya diisi gema. Makin lama makin banyak temannya.
s = Score(32, 80)
for part in range(4):
    start = part * 32
    s.tune([(at, degree, size) for at, degree, size in (REPLY if part == 2 else THEME) if part > 0 or at % 2 == 0], start, struck(bell, 2.8), 0.22, up=5)
    if part in (1, 3):
        s.tune([(at, degree, size) for at, degree, size in THEME if size >= 2], start, suling, 0.10, up=0 if part == 1 else 5)
    for bar, root in enumerate(ROOTS):
        at = start + bar * 4
        s.put(pad([step(root) / 2, step(root + 2) / 2, step(root + 4) / 2], 4.4 * s.beat), at, 0.16)
        s.put(bass(step(root) / 2, 1.4), at, 0.34)
        if part > 0:
            for k, pick in enumerate((0, 1, 2, 1)):
                s.put(gambang(step(CHORDS[root][pick] + 5), 0.4), at + k + 0.5, 0.075)
        if part == 3:
            s.put(dung(), at, 0.20)
            s.put(tak(), at + 2.5, 0.05)
s.finish("lagu_gua", 3.2, 0.62, 0.075)
print("SUASANA gua")

# Cicak di dinding: lima decak pendek, makin rapat.
decak, letak = np.zeros(int(0.95 * RATE)), 0.02
for index in range(5):
    q = time(0.05)
    ketuk = band(noise(0.05), 1500, 5200) * np.exp(-q * 130) + 0.7 * np.sin(TAU * (2350 - 60 * index) * q) * np.exp(-q * 95)
    a = int(letak * RATE)
    decak[a:a + len(ketuk)] += ketuk * (0.75 + 0.07 * index)
    letak += 0.165 - 0.013 * index
save("cicak", room(decak, 0.5, 0.16), 0.05)

# Hujan sedang: desis rata, ditambah tetes yang satu-satu kena daun dan genteng.
n = int(9.0 * RATE)
desis = band(noise(9.0), 900, 9000) * 0.55 + band(noise(9.0), 250, 900) * 0.30
tetes = np.zeros(n)
for at in rng.integers(0, n, 520):
    q = time(0.018)
    ketuk = np.sin(TAU * rng.uniform(900, 3600) * q) * np.exp(-q * rng.uniform(160, 420)) * rng.uniform(0.15, 0.9)
    tetes[(at + np.arange(len(ketuk))) % n] += ketuk
bed("alam_hujan", desis + 0.9 * tetes, LEFT, 0.05)
