"""Mencari masalah suara dari satu permainan yang direkam: ucapan bisu, terpotong, bertumpuk, atau tenggelam, lalu pecah, letupan, dan sunyi.
    python periksa_suara.py <rekaman.wav> <log dengan LogRdt Verbose> [berapa kejadian]"""
import re, subprocess, sys, zlib
from collections import Counter
import numpy as np

RATE = 16000
top = int(sys.argv[3]) if len(sys.argv) > 3 else 12


def read(path, rate=RATE, channels=1):
    raw = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", path, "-f", "f32le", "-ac", str(channels), "-ar", str(rate), "-"])
    return np.frombuffer(raw, np.float32).reshape(-1, channels).astype(float)


text = open(sys.argv[2], encoding="utf-8", errors="replace").read()
said = [(float(a), b.strip()) for a, b in re.findall(r"RDT_UCAP\|([\d.]+)\|(.*)", text)]
mute = re.findall(r"RDT_BISU\|([\d.]+)\|(.*)", text)
begin = next((a for a, b in said if b == "MULAI"), 0.0)
said = [(a - begin, b) for a, b in said if b != "MULAI"]
print(f"{len(said)} ucapan, {len(set(b for _, b in said))} kalimat berbeda, {len(mute)} tanpa suara")
for a, b in mute[:top]:
    print("   bisu:", a, b.strip()[:90])

mix = read(sys.argv[1])[:, 0]
stereo = read(sys.argv[1], 48000, 2)
length = len(mix) / RATE
print(f"rekaman {length:.0f} detik")

# Pecah dan letupan.
clip = np.where(np.abs(stereo).max(1) > 0.985)[0]
print(f"sampel mentok: {len(clip)}" + (f", pertama detik {clip[0] / 48000:.1f}, menit terbanyak {Counter((clip // (48000 * 60)).tolist()).most_common(3)}" if len(clip) else ""))
hop = RATE // 10
level = 20 * np.log10(np.sqrt(np.add.reduceat(mix ** 2, np.arange(0, len(mix), hop)) / hop) + 1e-7)
print(f"keras rata-rata {np.median(level):.0f} dB, 95% {np.percentile(level, 95):.0f}, 5% {np.percentile(level, 5):.0f}")
quiet, start = level < -58, None
for i, q in enumerate(list(quiet) + [False]):
    if q and start is None:
        start = i
    if not q and start is not None:
        if i - start > 15:
            print(f"   sunyi total {(i - start) / 10:.1f} dtk mulai detik {start / 10:.1f}")
        start = None

def speech(x):
    """Hanya jalur 300 sampai 4000 Hz, tempat kata-kata terdengar jelas. Gemuruh di bawahnya keras di angka, tetapi tidak menutupi ucapan."""
    f = np.fft.rfft(x)
    hz = np.fft.rfftfreq(len(x), 1 / RATE)
    return np.fft.irfft(np.where((hz >= 300) & (hz <= 4000), f, 0), len(x))


# Setiap ucapan dicocokkan dengan berkas suaranya: ada di rekaman, utuh sampai ujung, dan lebih keras dari bunyi lain.
found, last = [], (0.0, 0.0, "")
stack, cut, sunk, gone = [], [], [], []
for index, (at, line) in enumerate(said):
    name = f"suara/S_vo_{zlib.crc32(line.encode('utf-32-le')) & 0xffffffff:08x}.wav"
    try:
        voice = read(name)[:, 0]
    except subprocess.CalledProcessError:
        gone.append((0, f"berkas tidak ada: {line[:70]}"))
        continue
    long = len(voice) / RATE
    if at + long > length:
        continue
    a = max(int((at - 0.15) * RATE), 0)
    piece = mix[a:a + len(voice) + int(0.5 * RATE)]
    size = 1 << int(np.ceil(np.log2(len(piece) + len(voice))))
    corr = np.fft.irfft(np.fft.rfft(piece, size) * np.conj(np.fft.rfft(voice, size)), size)[: max(len(piece) - len(voice), 1)]
    lag = int(np.argmax(np.abs(corr)))
    gain = corr[lag] / (voice ** 2).sum()
    seg = piece[lag:lag + len(voice)]
    rest = seg - gain * voice[: len(seg)]
    loud = np.abs(voice[: len(seg)]) > 0.02
    ratio = 10 * np.log10((speech(gain * voice[: len(seg)])[loud] ** 2).mean() / max((speech(rest)[loud] ** 2).mean(), 1e-12))
    # Sepertiga awal dan akhir dibandingkan: kalau ujungnya hilang, ucapannya dipotong.
    third = len(seg) // 3
    def part(x, y):
        return (x * y).sum() / max((y ** 2).sum(), 1e-9)
    head, tail = part(seg[:third], voice[:third]), part(seg[-third:], voice[: len(seg)][-third:])
    say = f"detik {at:.1f} [{line[:2]}] {line[2:72]}"
    if head > 0.05 and tail < head * 0.35:
        cut.append((head - tail, f"{say} (akhirnya tinggal {tail / head:.0%})"))
    elif ratio < 0:
        sunk.append((-ratio, f"{say} (suara tokoh {ratio:.0f} dB terhadap bunyi lain, penguatan {gain:.2f})"))
    for before, over, other in ([last] if last[2] else []):
        if at < over - 0.15:
            stack.append((over - at, f"{over - at:.1f} dtk: {other[:46]!r} ditimpa {line[:46]!r} di detik {at:.1f}"))
    if at + long > last[1]:
        last = (at, at + long, line)
    found.append(ratio)
for title, rows in (("berkas suara hilang", gone), ("ucapan terpotong", cut), ("ucapan tenggelam", sunk), ("ucapan bertumpuk", stack)):
    print(f"\n== {title}: {len(rows)}")
    for _, row in sorted(rows, key=lambda r: -r[0])[:top]:
        print("  ", row)
if found:
    print(f"\nkejelasan ucapan: median {np.median(found):.0f} dB di atas bunyi lain, 10% terburuk {np.percentile(found, 10):.0f} dB")

same = Counter(b for _, b in said)
print("\nkalimat berulang:", [(b[:50], n) for b, n in same.most_common(8) if n > 1])
played = [(float(a), n, float(v) * float(g)) for a, n, _, v, g, *_ in (r.split("|") for r in re.findall(r"RDT_BUNYI\|(.*)", text)) if float(g) > 0]
print(f"\n{len(played)} bunyi terdengar. Paling sering:", Counter(re.sub(r"\d+$", "", n) for _, n, _ in played).most_common(14))
