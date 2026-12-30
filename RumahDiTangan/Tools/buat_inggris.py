"""Menyusun tabel bahasa Inggris dari dua berkas teks, lalu memeriksanya.

    python buat_inggris.py      -> menulis Source/RumahDiTangan/RdtEnglish.inl
    python buat_inggris.py kurang  -> menulis kalimat dialog yang belum diterjemahkan ke inggris/dialog.txt, siap diisi

Sumbernya bahasa Indonesia, langsung di dalam kode. Terjemahannya:
    inggris/dialog.txt   baris "K?Kalimat aslinya", lalu di bawahnya "= The English line"
    inggris/layar.txt    "tulisan layar = on-screen text", %s dan %d boleh dipakai
Mengubah satu kalimat Indonesia berarti terjemahannya ikut hilang. Skrip ini gagal selama masih ada yang kurang.
"""
import os
import re
import sys

from buat_suara_tokoh import CODE, HERE, key, raw_lines

HOME = os.path.join(HERE, "inggris")
MARK = re.compile(r"\{[A-Za-z]+\}")
SLOT = re.compile(r"%(?:\.0f|[sd])")


def dialog():
    found, last = {}, None
    for line in open(os.path.join(HOME, "dialog.txt"), encoding="utf-8").read().split("\n"):
        if line.startswith("= "):
            found[last] = line[2:].strip()
        elif line and not line.startswith("#"):
            last = line
    return found


def screen():
    found = {}
    for line in open(os.path.join(HOME, "layar.txt"), encoding="utf-8").read().split("\n"):
        if line and not line.startswith("# "):
            left, right = line.split(" = ")
            found[left] = right
    return found


def main():
    wrong, talk, words, raws = [], dialog(), screen(), raw_lines()
    if "kurang" in sys.argv:
        with open(os.path.join(HOME, "dialog.txt"), "a", encoding="utf-8", newline="\n") as file:
            file.writelines(f"{line}\n= \n" for line in raws if not talk.get(line))
        return 0
    for line in raws:
        if not talk.get(line):
            wrong.append("belum diterjemahkan: " + line)
    spare = [line for line in talk if line not in raws]
    for left, right in [*talk.items(), *words.items()]:
        if sorted(MARK.findall(left)) != sorted(MARK.findall(right)):
            wrong.append(f"tanda tombol berbeda: {left} | {right}")
        if SLOT.findall(left) != SLOT.findall(right):
            wrong.append(f"isian berbeda: {left} | {right}")
    # Hasil terjemahan bisa lewat penerjemah dua kali, jadi tidak boleh sama dengan tulisan Indonesia yang artinya lain.
    for left, right in words.items():
        if words.get(right, right) != right:
            wrong.append(f"diterjemahkan dua kali: {left} | {right} | {words[right]}")
    keys = {}
    for text in [*(line for line in raws), *words]:
        if keys.setdefault(key(text), text) != text:
            wrong.append(f"kunci kembar: {text} | {keys[key(text)]}")
    text = lambda one: one.replace("\\", "\\\\").replace('"', '\\"')
    with open(os.path.join(CODE, "RdtEnglish.inl"), "w", encoding="utf-8", newline="") as file:
        file.write("// Dibuat oleh Tools/buat_inggris.py. Jangan diubah dengan tangan.\n")
        for left, right in [*((line, talk[line]) for line in raws if talk.get(line)), *words.items()]:
            file.write(f'\t{{TEXT("{text(left)}"), TEXT("{text(right)}")}},\n')
    print(f"{len(raws)} kalimat, {len(words)} tulisan layar, {len(spare)} terjemahan yang kalimatnya sudah tidak ada, {len(wrong)} salah")
    print("\n".join(wrong[:40]))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
