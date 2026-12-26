"""Menggambar tulisan bagian Titipan Tetangga ke Tools/tekstur/T_Titip_D.png: rak titipan, daftar jaga, dan dua surat. Jalankan: python Tools/buat_papan_titip.py

Petak (kiri, atas, lebar, tinggi) dari 2048 x 1024, letaknya di denah.TITIP_TULISAN, dipakai juga oleh buat_titip.py.
"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

import denah

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 2048, 1024
PETAK = denah.TITIP_TULISAN
rng = np.random.default_rng(17)
CHALK, INK, RED = (240, 232, 212), (62, 40, 34), (196, 62, 40)


def huruf(size, tebal=True):
    return ImageFont.truetype(os.path.join(HERE, "huruf", "F_PercaTebal.ttf" if tebal else "F_Perca.ttf"), size)


def kayu(w, h, color, planks):
    rows = rng.standard_normal((h, 1)) * 5 + rng.standard_normal((h, w // 8 + 1)).repeat(8, axis=1)[:, :w] * 2.4
    wood = np.array(color)[None, None] + rows[..., None]
    for k in range(1, planks):
        wood[k * h // planks - 3:k * h // planks + 2] *= 0.5
    return Image.fromarray(np.clip(wood, 0, 255).astype(np.uint8))


def kertas(w, h, color, lines=0):
    base = np.array(color)[None, None] + rng.standard_normal((h, w, 1)) * 4 + np.kron(rng.standard_normal((h // 32 + 1, w // 32 + 1)), np.ones((32, 32)))[:h, :w, None] * 2.5
    page = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8))
    draw = ImageDraw.Draw(page)
    for k in range(lines):
        y = 128 + k * 72
        draw.line((34, y, w - 34, y), fill=(176, 190, 206), width=3)
    return page


def tulis(draw, x, y, text, color, size, wide, tebal=True, anchor="mm"):
    while draw.textlength(text, huruf(size, tebal)) > wide:
        size -= 2
    draw.text((x, y), text, color, huruf(size, tebal), anchor=anchor)


def tulisan_kardus():
    """Tulisan spidol di kardus pindahan. Bidangnya 3 : 1, padahal petaknya 2 : 1, jadi hurufnya dilukis lebih lebar lalu dimampatkan."""
    art = Image.new("RGB", (1024, 1024), (196, 150, 98))
    for row, text in enumerate(("KENANGAN", "DAPUR")):
        face = ImageFont.truetype(os.path.join(HERE, "huruf", "F_PercaTebal.ttf"), 330)
        while face.getlength(text) > 1536 * 0.88:
            face = ImageFont.truetype(face.path, face.size - 6)
        strip = Image.new("RGB", (1536, 512), (196, 150, 98))
        d = ImageDraw.Draw(strip)
        d.text((768, 250), text, font=face, fill=(52, 36, 32), anchor="mm")
        half = face.getlength(text) / 2
        d.line((768 - half, 430, 768 + half * 0.9, 418), fill=(52, 36, 32), width=13)
        art.paste(strip.resize((1024, 512), Image.LANCZOS), (0, row * 512))
    art.save(os.path.join(HERE, "tekstur", "T_Tulisan_D.png"))
    print("KARDUS jadi")


if __name__ == "__main__":
    art = Image.new("RGB", (W, H), (120, 90, 60))
    rak = kayu(1200, 440, (150, 96, 52), 3)
    d = ImageDraw.Draw(rak)
    tulis(d, 600, 158, "TITIPAN", (250, 236, 200), 230, 1080)
    tulis(d, 600, 338, "jangan lupa dibalikin, ya!", (250, 214, 130), 104, 1080, False)
    art.paste(rak, PETAK["rak"][:2])
    for name, text in (("minah", "Bu Minah"), ("ronda", "Pos Ronda"), ("ucup", "Ucup")):
        x, y, w, h = PETAK[name]
        tag = kertas(w, h, (238, 222, 180))
        d = ImageDraw.Draw(tag)
        d.ellipse((12, h // 2 - 10, 32, h // 2 + 10), fill=(96, 66, 44))
        tulis(d, w // 2 + 14, h // 2, text, INK, 76, w - 66)
        art.paste(tag, (x, y))
    # Daftar jaga: tiap malam ada yang duduk di depan rumah Nenek.
    x, y, w, h = PETAK["jaga"]
    board = Image.fromarray(np.clip(np.array((46, 62, 54))[None, None] + rng.standard_normal((h, w, 1)) * 4 + np.kron(rng.standard_normal((h // 64 + 1, w // 64 + 1)), np.ones((64, 64)))[:h, :w, None] * 4, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(board)
    tulis(d, w // 2, 54, "JAGA RUMAH NENEK", (250, 214, 130), 78, w - 80)
    for k, (day, who) in enumerate((("Senin", "Pak Darto"), ("Selasa", "Kang Ujang"), ("Rabu", "Pak RT"), ("Kamis", "Kang Ujang"), ("Jumat", "Pak Haji"), ("Sabtu", "Bapaknya Ucup"), ("Minggu", "semua. bawa gorengan"))):
        row = 126 + k * 62
        tulis(d, 44, row, day, CHALK, 52, 230, False, "lm")
        tulis(d, 300, row, who, CHALK, 44 if k == 1 else 52, 400, True, "lm")
        if k == 1:
            # Tukaran jadwal, dicoret seadanya.
            d.line((290, row + 6, 300 + d.textlength(who, huruf(44)), row - 4), fill=(226, 118, 84), width=8)
            tulis(d, 316 + d.textlength(who, huruf(44)), row, "tukar Kamis", (240, 150, 110), 40, 118, False, "lm")
        # Tanda hadir, tidak pernah bolong.
        for j in range(3):
            cx = 730 + j * 48
            d.line((cx - 13, row + 1, cx - 3, row + 13, cx + 16, row - 15), fill=(168, 220, 150), width=7, joint="curve")
    tulis(d, w // 2, h - 22, "sampai Kirana pulang", CHALK, 40, w - 80, False)
    art.paste(board, (x, y))
    # Surat Bu Minah di dalam tutup rantang.
    x, y, w, h = PETAK["surat"]
    note = kertas(w, h, (246, 236, 206), 6)
    d = ImageDraw.Draw(note)
    for k, line in enumerate(("Dam,", "rantangnya nanti aja,", "besok kuisi lagi. Lodehnya", "jangan didiemin, basi!")):
        tulis(d, 40, 100 + k * 72, line, INK if k else RED, 58 if k else 66, w - 80, k == 0, "lm")
    tulis(d, w - 40, h - 60, "Bu Minah", RED, 60, 300, True, "rm")
    art.paste(note, (x, y))
    # Janji Kirana tiga tahun lalu, di punggung layangannya.
    x, y, w, h = PETAK["janji"]
    note = kertas(w, h, (252, 226, 158))
    d = ImageDraw.Draw(note)
    for k, line in enumerate(("CUP!", "Besok jam 4", "di sawah ya.", "JANJI!")):
        tulis(d, w // 2, 92 + k * 112, line, (36, 74, 124) if k < 3 else RED, 92 if k in (0, 3) else 74, w - 70, k in (0, 3))
    tulis(d, w - 44, h - 48, "Kirana", (36, 74, 124), 62, 260, False, "rm")
    for a in range(5):
        # Matahari tersenyum di pojok.
        d.line((62, 62, 62 + 44 * np.cos(a * 1.2566), 62 + 44 * np.sin(a * 1.2566)), fill=RED, width=6)
    d.ellipse((40, 40, 84, 84), fill=(250, 178, 60), outline=RED, width=4)
    art.paste(note, (x, y))
    # Catatan Nenek di bawah pot, tempat kunci cadangan biasanya disimpan.
    x, y, w, h = PETAK["kunci"]
    note = kertas(w, h, (248, 238, 210))
    d = ImageDraw.Draw(note)
    d.ellipse((34, 34, 92, 92), outline=RED, width=13)
    d.line((90, 63, 176, 63), fill=RED, width=13)
    for tooth in (142, 168):
        d.line((tooth, 63, tooth, 88), fill=RED, width=12)
    tulis(d, 204, 60, "DI POHON BAIKAN", INK, 50, w - 236, True, "lm")
    tulis(d, 34, 132, "Sebelum naik, urus dulu ini:", RED, 44, w - 60, True, "lm")
    for k, line in enumerate(("1. Betulkan yang rusak", "2. Balikin yang dipinjam", "3. Makan dulu", "4. Jangan ada yang ditinggal")):
        tulis(d, 48, 190 + k * 50, line, INK, 42, w - 76, False, "lm")
    tulis(d, w - 30, h - 34, "Naiknya berdua, ya. Nenek", (36, 74, 124), 46, 420, True, "rm")
    art.paste(note, (x, y))
    art.save(os.path.join(HERE, "tekstur", "T_Titip_D.png"))
    print("TITIP jadi")
    tulisan_kardus()
