"""Menggambar tulisan papan warung dan gapura kampung ke Tools/tekstur/T_Papan_Kampung_D.png. Jalankan: python Tools/buat_papan.py"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 1024, 512


def huruf(size):
    return ImageFont.truetype(os.environ.get("UE", "E:/UE_5.9") + "/Engine/Content/Slate/Fonts/Roboto-Black.ttf", size)


art = Image.new("RGB", (W, H), (0, 0, 0))
draw = ImageDraw.Draw(art)
for top, ground, ink, edge, big, small in ((0, (150, 46, 34), (250, 232, 190), (244, 190, 74), "WARUNG BU MINAH", "kopi - pisang goreng - obrolan"),
                                           (256, (34, 92, 74), (250, 236, 200), (244, 190, 74), "KAMPUNG LERENG JINGGA", "masuk pelan-pelan, ayamnya suka nyebrang")):
    draw.rectangle((0, top, W, top + 256), fill=ground)
    draw.rectangle((14, top + 14, W - 15, top + 241), outline=edge, width=8)
    for x in (52, W - 52):
        for y in (top + 52, top + 204):
            draw.polygon([(x, y - 16), (x + 16, y), (x, y + 16), (x - 16, y)], fill=edge)
    size = 100
    while draw.textlength(big, huruf(size)) > W - 170:
        size -= 2
    draw.text((W / 2, top + 108), big, ink, huruf(size), anchor="mm")
    draw.text((W / 2, top + 190), small, edge, huruf(38), anchor="mm")
pixels = np.asarray(art).astype(float) * (1 + 0.05 * np.random.default_rng(3).standard_normal((H, W, 1)))
Image.fromarray(np.clip(pixels, 0, 255).astype(np.uint8)).save(os.path.join(HERE, "tekstur", "T_Papan_Kampung_D.png"))
print("PAPAN jadi")
