"""Memeriksa semua kalimat di RdtStory.cpp: muat di kotak dialog (paling banyak 3 baris) dan semua hurufnya ada di font Perca.

Jalankan: python Tools/periksa_dialog.py, atau dengan kata inggris di belakangnya untuk terjemahannya
"""
import os
import re
import sys

from PIL import ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from buat_huruf import G

CODE = os.path.join(HERE, "..", "Source", "RumahDiTangan")
story = "".join(open(os.path.join(CODE, name), encoding="utf-8").read() for name in sorted(n for n in os.listdir(CODE) if n.startswith("RdtStory") and n.endswith(".cpp")))
hud = open(os.path.join(CODE, "RdtHUD.cpp"), encoding="utf-8").read()
number = lambda name: float(re.search(name + r" = ([\d.]+)f", hud).group(1))
SIZE, WIDE = number("DialogSize"), number("DialogWide") - number("PortraitRoom") - number("QuiltSide")
fonts = {bold: ImageFont.truetype(os.path.join(HERE, "huruf", name + ".ttf"), int(SIZE)) for bold, name in ((False, "F_Perca"), (True, "F_PercaTebal"))}


def rows(text):
    x, count, longest = 0.0, 1, 0.0
    for word in text.split(" "):
        loud = sum(c.isupper() for c in word) >= 2 and not any(c.islower() for c in word)
        width = fonts[loud].getlength(word)
        if x > 0 and x + width > WIDE:
            x, count = 0.0, count + 1
        x += width
        longest = max(longest, x)
        x += fonts[False].getlength(" ")
    return count, longest


# Nama tombol yang paling panjang, supaya kalimatnya tetap muat saat pemain memakai stik.
KEYS = {"{P}": "segitiga", "{E}": "segitiga", "{Tembak}": "segitiga", "{Enter}": "silang", "{IJKL}": "L2 + stik kanan", "{Shift}": "Shift", "{Atas}": "stik kiri ke atas", "{AtasBawah}": "panah atas bawah", "{Lewati}": "Backspace", "{Kamera}": "stik kanan", "{Spasi}": "silang", "{Panah}": "panah kiri kanan", "{Jalan}": "panah"}
MARKS = set(re.findall(r"\{[A-Z][A-Za-z]*\}", story))
for mark, name in KEYS.items():
    story = story.replace(mark, name)
    hud = hud.replace(mark, name)

# Tanda yang lupa didaftarkan di RdtKeys::Fill tampil mentah di layar.
fill = open(os.path.join(HERE, "..", "Source", "RumahDiTangan", "RdtPad.cpp"), encoding="utf-8").read().split("FString RdtKeys::Fill")[1].split("FString RdtKeys::Say")[0]
unknown = {m for m in MARKS if m not in fill}

lines = re.findall(r'TEXT\("([DKJNCHMUR][ !?+~])([^"]+)"\)', story)
if "inggris" in sys.argv:
    from buat_inggris import dialog
    # Nama tombol Inggris yang paling panjang.
    keys = {"{P}": "Triangle", "{E}": "Triangle", "{Tembak}": "Triangle", "{Enter}": "Cross", "{IJKL}": "Right Shift + the arrow keys", "{Shift}": "Shift", "{Atas}": "left stick up", "{Lewati}": "Backspace", "{Kamera}": "Comma and Period", "{Spasi}": "Cross", "{Panah}": "the left and right arrows"}
    lines = [(line[:2], re.sub(r"\{\w+\}", lambda m: keys[m.group()], said)) for line, said in dialog().items()]
bad = 0
for who, text in lines:
    count, longest = rows(text)
    missing = {c for c in text if c != " " and c not in G}
    if count > 3 or longest > WIDE or missing:
        bad += 1
        print("GAGAL", count, round(longest), missing, text)
others = "".join(re.findall(r'TEXT\("([^"]*)"\)', story.split("FString FRdtStory::GetTinyObjective")[-1] + hud))
others = re.sub(r"\{[A-Za-z]*\}|[{}~]", "", others)  # Tanda tombol diganti nama tombolnya saat bermain.
missing = {c for c in others if c not in G and c not in " _\\%|"}
print(f"{len(lines)} kalimat, {sum(rows(t)[0] == 3 for _, t in lines)} tiga baris, {bad} gagal, huruf hilang {missing or 'tidak ada'}, tanda tombol tak dikenal {unknown or 'tidak ada'}")
objectives = re.findall(r'TEXT\("([^"]{12,})"\)', story.split("FString FRdtStory::GetTinyObjective")[-1])
small = ImageFont.truetype(os.path.join(HERE, "huruf", "F_Perca.ttf"), 19)
print("petunjuk terpanjang", max((round(small.getlength(o)) + 75, o) for o in objectives))
sys.exit(1 if bad or missing or unknown else 0)
