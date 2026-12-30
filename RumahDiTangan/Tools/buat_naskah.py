"""Menyusun docs/naskah-bab-1.md: naskah Bab 1 dengan urutan yang benar-benar terdengar di game.

Urutannya diambil dari log satu kali main penuh, karena kalimat di kode tersebar menurut sistemnya, bukan menurut waktunya.
Obrolan dengan Pak Jago dan komentar benda tidak selalu terdengar, jadi diambil dari kodenya.

Jalankan:
    LAIN='-LogCmds="LogRdt Verbose"' BATAS=1900 bash uji.sh selesai
    python buat_naskah.py ../Saved/Logs/Uji_selesai.log
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CODE = os.path.join(HERE, "..", "Source", "RumahDiTangan")
WHO = {"D": "Damar", "K": "Kirana", "J": "Pak Jago", "N": "Nenek", "C": "Catatan Nenek", "H": "Tulisan Kakek", "M": "Bu Minah", "U": "Ucup", "R": "Pak Darto"}
MOOD = {" ": "", "+": " (senang)", "?": " (kaget)", "!": " (marah)", "~": " (sedih)"}
LINE = r"[DKJNCHMUR][ +?!~][^\"|\r\n]+"


def read(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


def show(raw):
    return f"**{WHO[raw[0]]}**{MOOD[raw[1]]}: {raw[2:].strip()}  "


def groups(name, pattern):
    """Kelompok kalimat di satu berkas kode, urut seperti di kodenya."""
    for block in re.findall(pattern, read(os.path.join(CODE, name)), re.S):
        lines = re.findall(rf'TEXT\("({LINE})"\)', block)
        if lines:
            yield lines


def main(log):
    names = dict(re.findall(r'\{EStoryBeat::\w+, TEXT\("(\w+)"\), TEXT\("([^"]+)"\)', read(os.path.join(CODE, "RdtChapters.cpp"))))
    out = ["# Naskah Bab 1", "",
           "Dibuat `Tools/buat_naskah.py` dari satu kali main penuh. Jangan diubah tangan: ubah kalimatnya di `RdtStory*.cpp`, lalu buat ulang.", "",
           "Isinya Bab 1 yang sudah ada di game. Naskah ini belum mengikuti rancangan cerita utuh yang baru di `cerita-lengkap.md` dan `rencana-6-bab.md`.", "",
           "Kalimat yang bergantung pada ulah pemain (jatuh, salah tempat, bertanya ke Pak Jago) tidak semuanya ada di sini. Carinya di `RdtStory*.cpp`.", "",
           "Berkas ini membocorkan semua kejutan Bab 1.", ""]
    said = 0
    for kind, rest in re.findall(r"RDT_(UCAP|BAGIAN)\|([^\r\n]*)", read(log)):
        part = rest.split("|")
        if kind == "BAGIAN":
            if part[0] in names:
                out += ["", f"## {names[part[0]]}", ""]
        elif re.fullmatch(LINE, part[1]):
            out.append(show(part[1]))
            said += 1
    if said < 300:
        sys.exit(f"Cuma {said} kalimat di log itu. Pakai log main penuh dengan LogRdt Verbose, contohnya di awal berkas ini.")
    for title, name, pattern in (("Obrolan dengan Pak Jago", "RdtStoryTalk.cpp", r"\{EStoryBeat::\w+, EStoryBeat::\w+, \{.*?\}\}"),
                                 ("Komentar benda, kalau pemain berhenti di dekatnya", "RdtStoryLook.cpp", r"\{(?:TEXT\(\"[DKJ][^\n]*?\"\)(?:,\s*)?)+\}")):
        out += ["", f"## {title}", ""]
        for lines in groups(name, pattern):
            out += [show(raw) for raw in lines] + [""]
    path = os.path.join(HERE, "..", "..", "docs", "naskah-bab-1.md")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(re.sub(r"\n{3,}", "\n\n", "\n".join(out)).strip() + "\n")
    print(f"{said} kalimat, {os.path.getsize(path) // 1024} KB")


if __name__ == "__main__":
    main(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
