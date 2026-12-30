"""Menyamakan keras semua ucapan di jalur tempat kata-kata terdengar jelas (300 sampai 4000 Hz).

    python ratakan_ucapan.py          -> menulis ulang suara/S_vo_*.wav yang belum rata
    python ratakan_ucapan.py ukur     -> hanya mengukur

Suara rendah seperti Damar bisa tampak keras di angka biasa, padahal katanya tenggelam. Karena itu yang diukur hanya jalur ucapan.
Jalankan sesudah rapikan_jeda.py dan sebelum buat_bibir.py. Aman dijalankan berulang.
"""
import glob
import os
import sys
from multiprocessing import Pool

import numpy as np

from buat_bicara import load, save

GOAL = -18.0     # dB, rata-rata bagian yang bersuara
CLOSE = 0.6      # selisih yang dibiarkan
CEILING = 10 ** (-2.8 / 20)  # permainan membunyikannya 1,35 kali, jadi puncaknya masih di bawah batas


def loudness(sound, rate):
    size = 1 << int(np.ceil(np.log2(len(sound))))
    freq = np.fft.rfftfreq(size, 1 / rate)
    band = np.fft.irfft(np.fft.rfft(sound, size) * ((freq > 300) & (freq < 4000)), size)[:len(sound)]
    long = rate // 20
    count = max(1, len(band) // long)
    power = (np.resize(band, count * long).reshape(count, long) ** 2).mean(1) + 1e-10
    return 10 * np.log10(power[power > power.max() * 10 ** -2.5].mean())


def limit(sound, rate):
    """Puncak yang lewat batas diturunkan halus, bukan dipotong."""
    half = int(0.004 * rate)
    peak = np.abs(np.pad(sound, half))
    top = np.lib.stride_tricks.sliding_window_view(peak, half * 2 + 1).max(1)
    need = np.minimum(1.0, CEILING / (top + 1e-9))
    window = np.hanning(half * 2 + 1)
    return sound * np.convolve(np.pad(need, half, mode="edge"), window / window.sum(), "valid")


def one(path):
    sound, rate = load(path)
    before = loudness(sound, rate)
    if len(sys.argv) > 1 or (abs(before - GOAL) <= CLOSE and np.abs(sound).max() <= CEILING * 1.02):
        return before, before
    gain, out = 0.0, sound
    for _ in range(8):
        now = loudness(out, rate)
        if abs(now - GOAL) < 0.15:
            break
        gain = min(12.0, gain + GOAL - now)
        out = limit(sound * 10 ** (gain / 20), rate)
    save(path, limit(out, rate), rate)
    return before, loudness(out, rate)


if __name__ == "__main__":
    files = sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), "suara", "S_??_*.wav")))
    with Pool(6) as pool:
        found = np.array(pool.map(one, files, 16))
    for name, column in zip(("sebelum", "sesudah"), found.T):
        print(f"{name}: tengah {np.median(column):.1f} dB, terpelan {column.min():.1f}, terkeras {column.max():.1f}")
    print(f"{int((found[:, 0] != found[:, 1]).sum())} dari {len(files)} berkas diubah")
