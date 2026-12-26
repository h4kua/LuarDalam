"""Menyusun pratinjau tokoh jadi satu lembar: python lihat_tokoh.py <folder tujuan>"""
import sys
from PIL import Image
S = sys.argv[1] + "/"
back = (196, 190, 178, 255)
w = Image.new("RGBA", (2800, 1000), back)
for i, (n, t) in enumerate((n, t) for n in ("damar", "kirana") for t in ("depan", "belakang")):
    w.alpha_composite(Image.open(f"model/pratinjau_{n}_{t}.png").convert("RGBA"), (i * 700, 0))
w.convert("RGB").resize((1960, 700)).save(S + "badan.png")
w = Image.new("RGBA", (384 * 4, 384 * 3), back)
for i, n in enumerate(("damar_01", "damar_03", "damar_05", "damar_07", "kirana_00", "kirana_03", "kirana_05", "kirana_07", "kirana_alat_00", "kirana_alat_03", "kirana_alat_05", "damar_00")):
    w.alpha_composite(Image.open(f"tekstur/mentah/potret_{n}.png").convert("RGBA"), ((i % 4) * 384, (i // 4) * 384))
w.convert("RGB").save(S + "muka.png")
