"""Menyusun RdtJalur.inl: jalan yang benar-benar dilewati Damar, dan Kirana selagi di luar rumah, dari catatan pemain otomatis. Dipakai RdtRamai.cpp supaya semak dan pohonnya di tepi jalan, bukan di tengahnya.

    LAIN='-LogCmds="LogRdt Verbose"' bash uji.sh malam talang tempuran bak balai titipan
    python buat_jalur.py
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
LOG = os.path.join(HERE, "..", "Saved", "Logs", "Uji_%s.log")
# Nama uji, titik nol tempatnya, dan tanah terendah yang masih kering (cm, terhadap titik nol).
JALAN = (("malam", (0, 0), -70), ("talang", (0, -400000), -9000), ("tempuran", (0, 400000), -38), ("bak", (400000, 400000), -60), ("balai", (-400000, 0), -400), ("titipan", (0, 0), -320))
# Panggung adegan (x, y, jari-jari): di sini cuma rumput dan bunga, supaya tokohnya tidak tertutup semak.
PANGGUNG = {"malam": ((-150, -230, 620), (300, -330, 420), (-650, 0, 420), (-1060, 0, 330),
    # Kebun sudah punya tanamannya sendiri. Pohon tambahan di sini pernah menghalangi Damar menggiring ayam.
    *((x, y, 660) for x in (550, 1355, 2160) for y in (1200, 2120)))}
RAPAT, PALING_BANYAK = 130, 190
# Sesudah kampung Damar masih lewat lembah, kebun, dan udara di atasnya. Jejaknya dari uji utuh cuma dibebaskan, tidak ditanami.
LANJUT, JARAK, LEBAR = "utuh", 330, 420


def lanjutan():
    titik = []
    for a, b, c in re.findall(r"RDT_JALUR\|(-?\d+)\|(-?\d+)\|(-?\d+)", open(LOG % LANJUT, encoding="utf-8", errors="ignore").read()):
        x, y = int(a), int(b)
        if max(abs(x), abs(y)) < 30000 and int(c) > -7000 and all((x - p) ** 2 + (y - q) ** 2 > JARAK ** 2 for p, q, _ in titik):
            titik.append((x, y, LEBAR))
    return titik


def main():
    panggung = {**PANGGUNG, "titipan": tuple(lanjutan())}
    print("dibebaskan", len(panggung["titipan"]))
    out = ["// Dibuat Tools/buat_jalur.py dari catatan pemain otomatis. Jangan diubah tangan.\n"]
    for nama, (x0, y0), rendah in JALAN:
        teks = open(LOG % nama, encoding="utf-8", errors="ignore").read()
        titik = []
        for a, b, c in re.findall(r"RDT_JALUR\|(-?\d+)\|(-?\d+)\|(-?\d+)", teks):
            x, y, z = int(a) - x0, int(b) - y0, int(c)
            if max(abs(x), abs(y)) < 60000 and z > -9000 and all((x - p) ** 2 + (y - q) ** 2 > RAPAT ** 2 for p, q, _ in titik):
                titik.append((x, y, z))
        lompat = max(1, -(-len(titik) // PALING_BANYAK))
        titik = titik[::lompat]
        out.append("{TEXT(\"%s\"), FVector(%d.0, %d.0, 0.0), %d.0, {%s}, {%s}},\n" % (nama, x0, y0, rendah, *(", ".join("FVector(%d.0, %d.0, %d.0)" % p for p in kumpulan) for kumpulan in (titik, panggung.get(nama, ())))))
        print(nama, len(titik))
    open(os.path.join(HERE, "..", "Source", "RumahDiTangan", "RdtJalur.inl"), "w", encoding="utf-8", newline="\n").writelines(out)


if __name__ == "__main__":
    main()
