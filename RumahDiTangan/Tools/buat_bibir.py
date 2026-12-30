"""Mengukur kapan mulut terbuka di tiap kalimat, dari berkas suaranya sendiri.

    python buat_bibir.py            -> menulis Source/RumahDiTangan/RdtLips.inl
    python buat_bibir.py inggris    -> menulis Source/RumahDiTangan/RdtLipsEn.inl

Jalankan sesudah buat_bicara.py atau sesudah rekaman orang dimasukkan, lalu bangun ulang kodenya.
"""
import os
import sys
import wave

import numpy as np

from buat_suara_tokoh import CODE, HERE, script

STEP = 0.04  # sama dengan RdtLips::Step


def mouth(path):
    with wave.open(path, "rb") as file:
        rate = file.getframerate()
        raw = np.frombuffer(file.readframes(file.getnframes()), "<i2").astype(float).reshape(-1, file.getnchannels()).mean(1)
    # Desis S dan T terdengar keras, tetapi mulutnya nyaris tertutup. Yang dihitung hanya nada di bawah 3 kHz.
    size = 1 << int(np.ceil(np.log2(len(raw))))
    freq = np.fft.rfftfreq(size, 1 / rate)
    voiced = np.fft.irfft(np.fft.rfft(raw, size) * ((freq > 250) & (freq < 3000)), size)[:len(raw)]
    long = int(STEP * rate)
    count = int(np.ceil(len(raw) / long))
    loud = np.array([np.sqrt(np.mean(voiced[i * long:(i + 1) * long] ** 2)) for i in range(count)])
    # Dibanding puncak di sekitarnya, supaya kata yang pelan pun menggerakkan mulut.
    near = np.array([loud[max(0, i - 6):i + 7].max() for i in range(count)])
    floor = 0.06 * loud.max()
    open_, out = False, ""
    for value, top in zip(loud, near):
        open_ = value > floor and value > top * (0.42 if open_ else 0.58)
        out += "1" if open_ else "0"
    return out.rstrip("0")


def main(english):
    rows, shares = [], []
    for name in sorted(script(english)):
        path = os.path.join(HERE, "suara", f"{'S_en' if english else 'S_vo'}_{name}.wav")
        if os.path.exists(path):
            line = mouth(path)
            rows.append(f'\t{{0x{name}u, "{line}"}},\n')
            shares.append((line.count("1") / max(1, len(line)), line.count("01") / max(0.1, len(line) * STEP)))
    # Baris kosong di depan: daftar tanpa isi tidak bisa dikompilasi.
    with open(os.path.join(CODE, "RdtLipsEn.inl" if english else "RdtLips.inl"), "w", encoding="utf-8", newline="") as file:
        file.writelines(["// Dibuat oleh Tools/buat_bibir.py. Jangan diubah dengan tangan.\n"] + (["\t{0u, \"\"},\n"] if english else []) + rows)
    if not shares:
        print("belum ada suaranya")
        return
    share, beats = np.array(shares).T
    print(f"{len(rows)} kalimat, terbuka {share.mean():.0%} ({share.min():.0%} sampai {share.max():.0%}), {beats.mean():.1f} bukaan tiap detik ({beats.min():.1f} sampai {beats.max():.1f})")


if __name__ == "__main__":
    main("inggris" in sys.argv)
