"""Denah halaman dan kebun Nenek, dipakai bersama oleh buat_halaman.py (Blender) dan unreal/level.py. Hanya angka dalam cm."""
import math

# Pagar samping kebun menggantikan satu potong pagar halaman di sini.
KEBUN_X = 1355.0
KEBUN = (155.0, 2555.0, 760.0, 2560.0)  # x0, x1, y0, y1
# Lereng di luar gerbang yang dilihat dari dekat pada adegan penutup: x0, x1, y0, y1.
BUKIT = (2400.0, 5400.0, -1500.0, 1500.0)
# Pohon oranye Kakek di puncak bukit, dan tanah berpagar di sebelahnya yang disiapkan untuk rumah Nenek.
PUNCAK = (8400.0, 0.0)
PETAK = (7930.0, 8950.0, -1130.0, -470.0)  # x0, x1, y0, y1
# Tanah datar sampai sejauh ini di sisi kebun, baru kemudian menjadi bukit.
DATAR_Y = 2760.0
SUMUR = (770.0, 1690.0)
KANDANG = (1960.0, 1900.0)
BEDENG = ((560.0, 1080.0), (900.0, 1080.0), (560.0, 1290.0), (900.0, 1290.0))
# Cabang jalan setapak: dari jalan utama ke gerbang kebun, lalu ke sumur dan kandang.
CABANG = (((1355.0, 30.0), (1355.0, 1500.0)), ((1355.0, 1500.0), (870.0, 1650.0)), ((1355.0, 1500.0), (1870.0, 1700.0)))


def ke_cabang(x, y):
    """Jarak titik ke cabang jalan setapak yang terdekat."""
    best = 1e9
    for (ax, ay), (bx, by) in CABANG:
        dx, dy = bx - ax, by - ay
        t = min(max(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0), 1.0)
        best = min(best, math.hypot(x - ax - dx * t, y - ay - dy * t))
    return best


def di_kebun(x, y, tepi=0.0):
    x0, x1, y0, y1 = KEBUN
    return x0 - tepi < x < x1 + tepi and y0 - tepi < y < y1 + tepi


def di_bedeng(x, y):
    return any(abs(x - a) < 165 and abs(y - b) < 62 for a, b in BEDENG)


# ---- Bab 1 bagian 3 dan 4: ruang raksasa. Satuannya cm rumah, sama dengan ruangan biasa; di level semuanya 10 kali lebih besar.
# Angka yang sama ada di Source/RumahDiTangan/RdtMemories.h.
BESAR = 10.0
RUANG_RAKSASA = (50000.0, 60000.0, -10000.0)
MENARA_A = (-186.0, -150.0, -195.0, -155.0, 52.0)  # x0, x1, y0, y1, tinggi. Bertangga ke Y+.
MENARA_B = (-435.0, -399.0, -195.0, -155.0, 52.0)
PIRING_Y, PIRING_TALI = -175.0, 282.0
BENDUNGAN = (236.0, 248.0, -198.0, 250.0, 72.0)
STASIUN = (-204.0, -160.0, 42.0, 68.0, 8.0)
REL = ((-180.0, 30.0, 0.0), (-520.0, 30.0, 155.0), (-560.0, -10.0, 155.0), (-560.0, -140.0, 155.0))
RAK = (-598.0, -518.0, -215.0, -156.0, 158.0)
GAMBANG = (-381.0, 17.0, 147.0, 183.0, 6.0)  # x kiri, lebar bilah, y0, y1, tinggi
CELENGAN = (-235.0, 172.0)
KOTAK_FOTO = (-128.0, 214.0)
BANTAL = (-470.0, -112.0, 24.0, 9.0)

# Balok tabrakan yang tak terlihat untuk perabot yang gambarnya memakai SM_Isi dan SM_Dapur: x0, y0, z0, x1, y1, z1.
# Kolong mesin jahit dan kolong meja sengaja terbuka, supaya bisa dijelajahi.
PADAT = (
    (-599, -250, 0, -521, -214, 216), (-478, -248, 55, -382, -204, 72), (-470, -245, 0, -458, -209, 55), (-402, -245, 0, -390, -209, 55),
    (-338, -250, 0, -242, -206, 53), (-322, -249, 53, -258, -213, 95), (-200, -250, 0, -116, -207, 43), (-186, -243, 43, -132, -215, 61),
    (216, -250, 0, 306, -198, 76), (395, -250, 0, 523, -206, 82), (540, -70, 0, 600, 70, 86),
    (400, 140, 64, 530, 240, 80), (402, 142, 0, 412, 152, 64), (518, 142, 0, 528, 152, 64), (402, 228, 0, 412, 238, 64), (518, 228, 0, 528, 238, 64),
    (320, 150, 0, 398, 235, 40), (340, -249, 250, 570, -205, 255),
    (-597, -136, 0, -594, -84, 38), (-549, -136, 0, -546, -84, 30), (-597, -136, 0, -546, -133, 38), (-597, -87, 0, -546, -84, 38), (-597, -136, 0, -546, -84, 22),
)

# ---- Mainan di kebun, dalam cm dunia Luar. Angka yang sama ada di Source/RumahDiTangan/RdtMemories.h.
AYUNAN = (1355.0, 2230.0)   # kerangkanya memanjang sumbu X, Damar duduk menghadap Y-
SEPEDA = (2250.0, 1330.0)   # menghadap X-
ORANGAN = (730.0, 1185.0)
KARDUS = (1650.0, 1080.0)   # tempat tidur baru Oyen
KAMERA = (1120.0, 1440.0)
BENANG = (-450.0, 60.0)     # bola benang raksasa, cm rumah

# ---- Bab 1 bagian Kincir: lembah di selatan halaman untuk Damar, dalam cm dunia Luar.
# Angka yang sama ada di Source/RumahDiTangan/RdtMend.h.
DASAR = -260.0               # dasar lembah
MUKA_AIR = -285.0
LEMBAH = (60.0, 2800.0, -3240.0, -830.0)  # x0, x1, y0, y1
JALAN_LEMBAH = 1340.0        # jalan landai dari halaman ke dasar lembah
CABANG_LEMBAH = (((1340.0, 30.0), (1340.0, -1580.0)), ((1340.0, -1580.0), (1890.0, -1720.0)), ((1340.0, -1580.0), (1130.0, -1640.0)), ((1890.0, -2290.0), (1700.0, -2620.0)))
SUNGAI_Y, SUNGAI_LEBAR = -2000.0, 250.0   # setengah lebar
KOLAM = (720.0, -2000.0, 470.0)
TUNGGUL = (1060.0, -690.0)
POHON_GAGAK = (2150.0, -1470.0)
TERATAI = ((1870.0, -1868.0), (1915.0, -2002.0), (1870.0, -2136.0))
TEBING = (1000.0, 2050.0, -2800.0, 420.0)  # x0, x1, muka tebing, tinggi dari dasar
SULUR_X = 1700.0
JAMUR = (1700.0, -2690.0)
PULAU = (720.0, -2000.0, 190.0)            # tinggi dari dasar
BATANG = (1560.0, 905.0)                   # batang kayu hanyut: dari x sampai x


# ---- Kampung Lereng Jingga: pemandangan di luar pagar, dalam cm dunia Luar. Rumah Nenek paling ujung, di kaki bukit pohon oranye.
# Barat = jalan kampung yang menanjak sampai balai. Utara dan selatan = sawah bertingkat. Timur = bukit, sengaja dibiarkan terbuka.
JALAN_KAMPUNG = ((-640.0, 0.0), (-1300.0, 10.0), (-2000.0, 200.0), (-2800.0, 60.0), (-3600.0, -360.0), (-4400.0, -140.0), (-5000.0, 150.0))
BALAI = (-5450.0, 330.0)
GAPURA = (-1190.0, 8.0)
# jenis, x, y, arah hadap (0 = menghadap X+), ukuran
RUMAH_WARGA = (("A", -1950.0, -420.0, 82.0, 1.0), ("C", -2050.0, 860.0, -78.0, 1.0), ("B", -2780.0, -640.0, 70.0, 1.0), ("A", -2900.0, 760.0, -100.0, 0.95), ("C", -3560.0, 330.0, -112.0, 0.92),
               ("B", -3700.0, -1060.0, 78.0, 1.0), ("A", -4420.0, 600.0, -96.0, 1.0), ("C", -4560.0, -860.0, 84.0, 1.0), ("B", -1900.0, 1750.0, -52.0, 0.95), ("A", -3150.0, 1650.0, -60.0, 1.0),
               ("B", 250.0, 5150.0, -86.0, 1.0), ("A", 1750.0, 5650.0, -94.0, 1.0), ("C", 3300.0, 4700.0, -110.0, 1.0), ("A", 500.0, -5700.0, 92.0, 1.0), ("B", 2100.0, -5350.0, 86.0, 1.0))
# Rumah Bu Minah, tetangga sebelah yang juga membuka warung: tepat di balik pagar utara.
BU_MINAH = (-420.0, 1560.0, -58.0)
# Sawah bertingkat: x awal, x akhir, y teras terbawah, arah naik (1 = ke Y+), banyaknya teras, lebar satu teras
SAWAH = ((-650.0, 3100.0, 3050.0, 1, 7, 270.0), (-2900.0, -250.0, -1250.0, -1, 9, 260.0), (300.0, 2900.0, -3750.0, -1, 5, 280.0))


# Bagian Titipan Tetangga: jalan yang boleh dilewati di luar pagar, sebagai kapsul (x0, y0, x1, y1, jari-jari). Samakan dengan Lanes di RdtTitipRules.h.
TITIP_JALUR = ((-860.0, 0.0, -1110.0, 5.0, 60.0), (-1110.0, 5.0, -1270.0, 15.0, 75.0), (-1270.0, 15.0, -1700.0, 112.0, 115.0),
               (-1060.0, 10.0, -1060.0, 690.0, 85.0), (-1060.0, 690.0, -925.0, 825.0, 75.0), (-925.0, 825.0, -655.0, 880.0, 52.0),
               (-1310.0, 20.0, -1310.0, -720.0, 85.0), (-1310.0, -720.0, -1890.0, -800.0, 70.0), (-1890.0, -800.0, -1920.0, -985.0, 70.0), (-1470.0, 50.0, -1475.0, -50.0, 70.0),
               (-1920.0, -1010.0, -1740.0, -1010.0, 50.0), (-1680.0, -1010.0, -330.0, -1010.0, 130.0), (-400.0, -1010.0, -40.0, -1010.0, 50.0))
# Pematang (x0, x1, puncak) dan petak lumpur di antaranya. Samakan dengan BankSpots dan Mud.
TITIP_Y, TITIP_LEBAR = -1010.0, 55.0
TITIP_PEMATANG = ((-2000.0, -1800.0, 165.0), (-1620.0, -1450.0, 150.0), (-1270.0, -1100.0, 125.0), (-760.0, -540.0, 100.0), (-200.0, 20.0, 90.0))
TITIP_LUMPUR = ((-1800.0, -1535.0, 100.0), (-1535.0, -1185.0, 70.0), (-1185.0, -650.0, 45.0), (-650.0, -100.0, 35.0))
TITIP_PETAK = (-1190.0, -830.0)
# Petak tulisan di T_Titip_D.png (kiri, atas, lebar, tinggi) dari 2048 x 1024.
TITIP_TULISAN = {"rak": (0, 0, 1200, 440), "minah": (1200, 0, 280, 146), "ronda": (1200, 146, 280, 146), "ucup": (1200, 292, 280, 148), "jaga": (0, 440, 900, 584), "surat": (900, 440, 560, 584), "janji": (1460, 440, 588, 584), "kunci": (1480, 0, 568, 440)}
TITIP_BANGKU, TITIP_TIKAR = (-744.0, 960.0), (-1556.0, -210.0)
TITIP_WARUNG = (-803.0, 1141.6, -72.0)


def ke_jalur_titip(x, y, dari=0):
    """Jarak titik ke tepi jalan yang boleh dilewati. Kurang dari nol berarti di dalamnya."""
    best = 1e9
    for ax, ay, bx, by, r in TITIP_JALUR[dari:]:
        dx, dy = bx - ax, by - ay
        t = min(max(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0), 1.0)
        best = min(best, math.hypot(x - ax - dx * t, y - ay - dy * t) - r)
    return best


def di_titip(x, y, tepi=0.0):
    """Jalan, sawah, dan tempat singgah bagian Titipan Tetangga."""
    return ke_jalur_titip(x, y) < tepi or (-2060 - tepi < x < 60 + tepi and TITIP_PETAK[0] - 30 - tepi < y < TITIP_PETAK[1] + 30 + tepi)


def ke_jalan_kampung(x, y):
    """Jarak titik ke jalan kampung."""
    best = 1e9
    for (ax, ay), (bx, by) in zip(JALAN_KAMPUNG, JALAN_KAMPUNG[1:]):
        dx, dy = bx - ax, by - ay
        t = min(max(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0), 1.0)
        best = min(best, math.hypot(x - ax - dx * t, y - ay - dy * t))
    return best


def di_kampung(x, y, tepi=0.0):
    """Titik yang sudah dipakai jalan, rumah, balai, atau sawah kampung."""
    if ke_jalan_kampung(x, y) < 150 + tepi or math.hypot(x - BALAI[0], y - BALAI[1]) < 620 + tepi or math.hypot(x - BU_MINAH[0], y - BU_MINAH[1]) < 520 + tepi:
        return True
    if any(math.hypot(x - a, y - b) < 430 + tepi for _, a, b, _, _ in RUMAH_WARGA):
        return True
    return any(x0 - tepi < x < x1 + tepi and -60 - tepi < (y - y0) * up < n * w + 160 + tepi for x0, x1, y0, up, n, w in SAWAH)


def halus(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3 - 2 * t)


def di_lembah(x, y, tepi=0.0):
    x0, x1, y0, y1 = LEMBAH
    return x0 - tepi < x < x1 + tepi and y0 - tepi < y < y1 + tepi


def sungai(x, y):
    """0 di darat, 1 di dasar sungai atau kolam."""
    lane = halus(SUNGAI_LEBAR + 12, SUNGAI_LEBAR - 45, abs(y - SUNGAI_Y)) if x > KOLAM[0] else 0.0
    return max(lane, halus(KOLAM[2] + 12, KOLAM[2] - 45, math.hypot(x - KOLAM[0], y - KOLAM[1])))


def lembah(x, y):
    """Tinggi tanah di lembah. 0 di luar lembah."""
    if not di_lembah(x, y):
        return 0.0
    ramp = halus(260, 170, abs(x - JALAN_LEMBAH))
    north = (1 - ramp) * halus(-830, -1190, y) + ramp * halus(-830, -1560, y)
    deep = halus(60, 420, x) * halus(2800, 2440, x) * halus(-3240, -2990, y) * north
    return DASAR * deep - 85.0 * sungai(x, y) * halus(0.9, 1.0, deep)


def gundukan(x, y):
    """Tanah berumput di belakang tebing, setinggi bibirnya. Tanpa ini tebingnya hanya dinding batu yang berdiri sendiri dan tembus pandang."""
    x0, x1, face, high = TEBING
    side = halus(x0 - 420, x0 + 30, x) * halus(x1 + 420, x1 - 30, x)
    # Di dalam badan tebing tanahnya naik curam, jadi celah di antara batunya beralas tanah dan yang jatuh merosot ke depan.
    return side * halus(face - 150, face - 246, y) * halus(-4300, -3300, y)


def tinggi_lembah(x, y):
    """Tinggi tanah di lembah dan di gundukan belakang tebing."""
    k, z = gundukan(x, y), lembah(x, y)
    return z + (DASAR + TEBING[3] - 3 - z) * k


def ke_jalan_lembah(x, y):
    best = 1e9
    for (ax, ay), (bx, by) in CABANG_LEMBAH:
        dx, dy = bx - ax, by - ay
        t = min(max(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0), 1.0)
        best = min(best, math.hypot(x - ax - dx * t, y - ay - dy * t))
    return best

# ---- Bab 1 bagian Sup dan Balon. Angka yang sama ada di Source/RumahDiTangan/RdtSoup.h.
RUANG_GUDANG = (50000.0, 90000.0, -10000.0)
GUDANG = (1200.0, 520.0, 620.0)          # setengah panjang, setengah lebar, tinggi
GUDANG_AMBANG = (-1200.0, -900.0, -260.0, 230.0, 300.0)  # lantai atas tempat Kirana masuk: x0, x1, y0, y1, tinggi
GUDANG_JAMUR = ((-515.0, -40.0, 285.0), (-55.0, 60.0, 285.0), (405.0, -40.0, 285.0))  # atas topinya
GUDANG_RAK = (790.0, 1200.0, -520.0, 230.0, 270.0)       # lantai batu tempat garam
GUDANG_TANGGA = ((1080.0, -420.0, 318.0), (950.0, -420.0, 366.0), (820.0, -420.0, 414.0))
GUDANG_SEREH = (520.0, 720.0, -520.0, -340.0, 458.0)     # rak gantung tempat sereh
GUDANG_NADA = ((860.0, -512.0, 545.0), (985.0, -512.0, 545.0), (1110.0, -512.0, 545.0))
GUDANG_JENDELA = (0.0, -520.0, 480.0)
LUBANG_GUDANG = (470.0, -110.0)          # di lantai dapur
TUNGKU = (350.0, -205.0)                 # tungku tanah liat dan panci sup
KENTONGAN = ((1610.0, -622.0), (1750.0, -622.0), (1880.0, -622.0))
POHON_JERUK = (1990.0, 400.0)

# ---- Bab 1 bagian Tangga Ambruk. Angka yang sama ada di Source/RumahDiTangan/RdtStairsRules.h.
# Semua pijakannya barang yang memang wajar ada di situ. Tidak ada papan melayang atau alat yang berputar sendiri.
RUANG_TANGGA = (50000.0, 120000.0, -10000.0)
TANGGA = (620.0, 380.0, 1080.0)          # setengah panjang, setengah lebar, tinggi
TANGGA_TEPI = -50.0                      # tepi depan anak tangga dan bordes. Belakangnya dinding
TANGGA_SISA = ((-600.0, -520.0, 30.0), (-520.0, -440.0, 60.0), (-440.0, -360.0, 90.0))  # anak tangga bawah yang masih utuh: x0, x1, tinggi
TANGGA_POTONG = ((-275.0, 102.0), (-45.0, 146.0), (195.0, 184.0), (-125.0, 690.0), (105.0, 730.0))  # potongan dua anak tangga yang masih menempel di dinding: x0, tinggi anak tangga pertama
TANGGA_ANAK = (55.0, 17.0)               # lebar satu anak tangga, dan beda tingginya
TANGGA_BORDES = ((420.0, 620.0, 290.0), (-620.0, -505.0, 540.0), (335.0, 620.0, 820.0))  # x0, x1, tinggi
TANGGA_RAK = (-385.0, -275.0, -260.0, 430.0)  # rak koper di dinding belakang: x0, x1, tepi depan, tinggi
TANGGA_LAMPU = (-330.0, -135.0, 700.0, 60.0)  # lampu roda pedati: x, y, tinggi, jari-jari
TANGGA_KATROL = (470.0, -110.0, 320.0, -300.0)  # keranjang cucian: x mulai (di atas bordes pertama), x akhir, tinggi alas, y
TANGGA_JENDELA = (-60.0, -380.0, 548.0)
TANGGA_KUCING = (455.0, 820.0, 40.0, 78.0)  # pintu kucing Oyen di dinding belakang bordes atas: x, tinggi ambang, setengah lebar, tinggi lubangnya
TANGGA_MASUK = (-390.0, 190.0)           # tutup lubang di lantai, tempat Kirana muncul dari dapur

# Barang Nenek yang sudah dikemas: tertinggal di bekas rumah, semuanya di selatan jalan. x0, x1, y0, y1, tinggi.
BARANG_PETI = (660.0, 740.0, -200.0, -120.0, 42.0)
BARANG_MEJA = (655.0, 755.0, -400.0, -290.0, 84.0)
BARANG_LACI = (975.0, 1075.0, -400.0, -290.0, 84.0)
BARANG_KASUR = (950.0, 1120.0, -190.0, -110.0, 105.0)
BARANG_BIBIR = (950.0, 1120.0, -110.0, -72.0, 70.0)
BARANG_LEMARI = (830.0, 930.0, -200.0, -110.0, 215.0)
PAPAN_SETRIKA = (865.0, -345.0, 92.0, 122.0, 28.0)      # tergeletak dari meja ke laci: tengah x, y, tinggi permukaan, setengah panjang, setengah lebar

# ---- Bab 1 bagian Mata Air Kakek: gua di bawah halaman untuk Damar. Angka yang sama ada di Source/RumahDiTangan/RdtSpringRules.h.
# Airnya di nol, jalannya ke arah X positif. X gua dikurangi 620 kira-kira sama dengan X halaman di atasnya.
RUANG_SUMBER = (50000.0, 150000.0, -10000.0)
SUMBER = (-330.0, 3090.0, -300.0, 620.0, 620.0)  # x0, x1, y0, y1, langit-langit
SUMBER_SUMUR = (2458.0, 3042.0, 1500.0)          # x0, x1, dan tinggi air saat rakitnya sampai di mulut sumur
SUMBER_PINTU = (-620.0, -330.0)                  # pintu tanah di halaman
SUMBER_KELUAR = (2130.0, -330.0)                 # sumur tua di sebelah kincir
# Pijakan: tengah x, tengah y, setengah panjang, setengah lebar, tinggi.
SUMBER_PIJAKAN = ((-60, 70, 200, 170, 60), (350, 60, 62, 66, 66), (632, 150, 60, 62, 60), (925, 55, 64, 64, 70), (1290, 80, 140, 160, 60),
                  (1800, 85, 228, 165, 230), (2080, 95, 52, 130, 160), (2175, 90, 50, 130, 105), (2385, 85, 165, 165, 60), (2925, 80, 125, 160, 60))
SUMBER_REL = (-135.0, 335.0)                     # y dan tinggi rel kerekan
SUMBER_GALIAN = ((92.0, -62.0, 60.0), (1962.0, -44.0, 230.0), (2492.0, -46.0, 60.0))  # tempat Kakek menaruh alat dan cangkirnya: x, y, z


def di_sumur(x, y, tepi=0.0):
    """Pintu tanah dan sumur tua di halaman, supaya tidak ditumbuhi rumput atau tertimpa pohon."""
    return any(math.hypot(x - a, y - b) < 135 + tepi for a, b in (SUMBER_PINTU, SUMBER_KELUAR))
# Garis pandang ke catatan Nenek di bawah pot, dari kameranya sampai potnya. Tidak ditumbuhi rumput.
CATATAN = ((1762.0, 155.0), (1864.0, 258.0))
