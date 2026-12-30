"""Pengisi suara: daftar kalimat untuk direkam, dan memasukkan rekamannya ke game.

    python buat_suara_tokoh.py            -> menulis Tools/rekaman/naskah.csv dan satu naskah untuk tiap tokoh
    python buat_suara_tokoh.py masukkan   -> semua Tools/rekaman/<id>.(wav|mp3|m4a|ogg) dirapikan jadi Tools/suara/S_vo_<id>.wav

Sesudah "masukkan", jalankan unreal/_1.py di editor supaya suaranya diimpor. Game memakai rekaman kalau ada.
Kalimat yang belum direkam tetap memakai gumaman, jadi boleh dicicil. Id berubah kalau kalimatnya diubah.
"""
import csv
import glob
import os
import re
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
CODE = os.path.join(HERE, "..", "Source", "RumahDiTangan")
HOME = os.path.join(HERE, "rekaman")
WHO = {"D": "Damar", "K": "Kirana", "J": "Pak Jago", "N": "Nenek", "C": "Nenek", "H": "Kakek", "M": "Bu Minah", "U": "Ucup", "R": "Pak Darto"}
MOOD = {" ": "biasa", "!": "marah", "?": "kaget", "+": "senang", "~": "sedih"}
SPOKEN = {"{P}": "tombol pakai", "{E}": "tombol pakai", "{H}": "tombol tanya", "{IJKL}": "tombol bidik", "{Tembak}": "tombol tembak", "{Kamera}": "tombol kamera", "{Lewati}": "tombol lewati", "{Spasi}": "tombol lompat", "{Shift}": "tombol pegangan",
          "{Enter}": "tombol lompat", "{Panah}": "tombol arah", "{Atas}": "tombol atas", "{AtasBawah}": "tombol atas bawah"}

SPOKEN_EN = {"{P}": "the use button", "{E}": "the use button", "{H}": "the ask button", "{IJKL}": "the aim button", "{Tembak}": "the shoot button", "{Kamera}": "the camera", "{Lewati}": "the skip button", "{Spasi}": "the jump button",
             "{Shift}": "the grip button", "{Enter}": "the jump button", "{Panah}": "the arrows", "{Atas}": "up", "{AtasBawah}": "up and down"}
# Potongan kalimat yang cuma dipakai kode untuk mencocokkan, tidak pernah diucapkan.
PIECES = ("K?Bu, jangan", "R Nah", "J+KUKU")


def key(line):
    """Sama dengan FCrc::StrCrc32 di Unreal."""
    return f"{zlib.crc32(line.encode('utf-32-le')):08x}"


def raw_lines():
    """Tiap kalimat persis seperti di kode, dengan huruf pembicara dan suasananya, beserta berkasnya."""
    rows = {}
    for path in sorted(glob.glob(os.path.join(CODE, "RdtStory*.cpp"))):
        for line in re.findall(r'TEXT\("([DKJNCHMUR][ !?+~](?:[^"\\]|\\.){2,})"\)', open(path, encoding="utf-8").read()):
            rows.setdefault(line.replace('\\"', '"'), os.path.basename(path))
    return {line: name for line, name in rows.items() if line not in PIECES}


def script(english=False):
    """Yang diucapkan. Dalam bahasa Inggris kuncinya tetap dari kalimat Indonesianya, karena itu yang dipegang permainan."""
    rows, talk, spoken = {}, {}, SPOKEN
    if english:
        from buat_inggris import dialog
        talk, spoken = dialog(), SPOKEN_EN
    for line, path in raw_lines().items():
        said = talk.get(line) if english else line[2:]
        if not said:
            continue
        for mark, name in spoken.items():
            said = said.replace(mark, name)
        rows.setdefault(key(line), (WHO[line[0]], MOOD[line[1]], said, path))
    return rows


def write():
    os.makedirs(HOME, exist_ok=True)
    rows = script()
    with open(os.path.join(HOME, "naskah.csv"), "w", newline="", encoding="utf-8-sig") as file:
        out = csv.writer(file)
        out.writerow(("id", "tokoh", "suasana", "kalimat", "berkas"))
        out.writerows((name, *row) for name, row in rows.items())
    for who in dict.fromkeys(WHO.values()):
        with open(os.path.join(HOME, f"naskah_{who.replace(' ', '_')}.txt"), "w", encoding="utf-8") as file:
            file.writelines(f"{name}  ({mood}) {said}\n" for name, (person, mood, said, _) in rows.items() if person == who)
        print(who, sum(row[0] == who for row in rows.values()), "kalimat")


def bring():
    known, done = script(), 0
    for path in glob.glob(os.path.join(HOME, "*.*")):
        name, kind = os.path.splitext(os.path.basename(path))
        if kind.lower() not in (".wav", ".mp3", ".m4a", ".ogg"):
            continue
        if name not in known:
            print("tidak ada di naskah:", os.path.basename(path))
            continue
        # Diam di awal dan akhir dibuang, kerasnya disamakan.
        clean = "silenceremove=start_periods=1:start_threshold=-45dB,areverse,silenceremove=start_periods=1:start_threshold=-45dB,areverse,highpass=f=70,loudnorm=I=-18:TP=-2"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", path, "-af", clean, "-ac", "1", "-ar", "44100", os.path.join(HERE, "suara", f"S_vo_{name}.wav")], check=True)
        done += 1
    print(done, "rekaman dimasukkan dari", len(known), "kalimat")


if __name__ == "__main__":
    bring() if "masukkan" in sys.argv else write()
