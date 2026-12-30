# Rancangan lereng longsor

Bagian baru di antara angkot dan jalan setapak ke rumah. Nomor 8 di `rancangan-tiga-jam.md`. Disetujui pemilik 30 Desember 2026, dan sudah dibuat. Pemain otomatis menyeberang tanpa jatuh dalam 56 detik, jadi untuk orang kira-kira 5 sampai 8 menit dengan jatuh dan mengulang, bukan 12 menit seperti sasarannya. Belum dimainkan orang.

## Sebab dan akibat

> Mereka turun dari angkot karena **jalannya tertutup longsor**. Jalan setapak pulang kelihatan **di seberang longsoran**, tetapi tanahnya masih bergerak. Damar **melompat dari bongkah ke bongkah sambil menggendong rumahnya**, sementara Kirana **duduk di bubungan, melempar kait payung, dan menahan talinya**. Sesudah sampai, **sisa lerengnya turun dan menutup jalan pulang ke angkot**, jadi satu-satunya arah tinggal rumah.

Kaitnya gagang payung Kakek. Talinya dililit di cerobong, jadi yang menahan berat Damar rumahnya, bukan tangan Kirana.

## Kerja masing-masing

| | Damar | Kirana |
|---|---|---|
| Melihat | Bongkah di depannya dan yang mulai turun | Lereng dari atap, di dunia yang sungguhan: akar kiri dan kanan untuk kait, batu yang menggelinding |
| Berbuat | Jalan dan lompat. Bongkah yang diinjak merosot, jadi tidak bisa berdiam | Melempar kait waktu ayunannya mengarah ke akar, lalu menahan talinya |
| Dipakai pasangannya | Lompatannya menentukan kapan talinya harus kencang | Celah lebar cuma sampai kalau kaitnya menancap |

Satu ukuran saja per orang: Damar mengatur **kapan melompat**, Kirana mengatur **kapan melepas kait** lalu **menahan**. Tidak ada membidik posisi dan arah sekaligus.

## Aturan (`RdtLerengRules.h`)

- X melintang di longsoran, 0 sampai 13.050 cm (130 meter), 32 bongkah. Damar bergerak sungguhan: laju 330 cm per detik. Lompatan biasa paling jauh 290 kalau kedua bibir kakinya ikut dihitung, dengan tali kencang 440.
- Celah biasa 150 sampai 170. Tujuh celah lebar, 330 sampai 345 (75 sampai 78 persen dari jangkauan bertali). Celah lebar tidak boleh di bawah 320: pada 290 Damar pernah bisa menyeberang sendirian.
- Bongkah: `Firm` (diam, titik ulang), `Slides` (turun selama diinjak, naik pelan kalau ditinggal), `Crumbles` (retak 1,1 detik lalu lepas), `Rolls` (batang pohon yang berputar, menyeret ke bawah).
- Kait mengayun seperti bandul 1,6 detik sekali. Dilepas dalam jendela 0,45 detik di puncaknya: menancap di akar terdekat di depan, jangkauan 900. Sesudah celah lebar pertama selalu ada dua akar, kiri dan kanan, dan salah satunya kering lalu patah. Meleset: digulung lagi 1,1 detik.
- Tali yang menancap harus ditahan (tombol aksi ditahan). Tenaga Kirana habis dalam 5 detik dan pulih dalam 2,5 detik. Kalau bongkah di bawah Damar lepas selagi tali ditahan, Damar bergantung dan bisa memanjat balik dengan lompat. Kalau tidak, ia terseret.
- Batu menggelinding dari atas mulai tahap ketiga. Kirana melihatnya 1,8 detik lebih dulu. Damar berhenti atau maju; yang kena batu jatuh.

## Empat tahap

1. **Belajar (0 sampai 1.965).** Tiga bongkah yang merosot pelan, lalu satu celah lebar dengan akar besar. Tidak ada yang mendesak.
2. **Berkembang (sampai 5.520).** Bongkah retak, dua celah lebar, akar kering yang patah.
3. **Kejutan (sampai 10.100).** Batu dari atas dan batang yang berputar. Kirana melihat batunya lebih dulu dari atap.
4. **Penutup (sampai 13.050).** Seluruh lerengnya turun di belakang mereka. Tujuh bongkah beruntun tanpa tempat diam, dengan dua celah lebar, dan yang terakhir langsung ke jalan seberang.

Titik ulangnya delapan bongkah diam: 3, 4, 8, 11, 13, 17, 21, dan 24. Bongkah diam yang ditempati selalu utuh lagi waktu dipakai mengulang.

## Celaka

- **Kalau tersangkut tali:** jatuh selagi talinya ditahan membuat Damar bergantung, lalu naik ke bongkah terdekat dengan menekan lompat empat kali.
- **Damar:** terseret tanah ke bawah (`EOut::Pit`, dilempar balik ke bongkah diam terakhir), atau kena batu (`Faint`, `Blow`).
- **Kirana:** tali yang belum menancap tersentak waktu Damar jatuh, dan ia terbanting di atap (`Faint`, `Thrown`).
- **Berdua:** tahapnya diulang dari awal bagian, seperti bagian lain. Diulang berarti kait lebih lama di puncak dan bongkah lebih pelan turun (`bEasy`).

## Yang membuatnya hidup

Pak Jago berputar di bubungan di samping Kirana. Tiang listrik miring, pohon tumbang, sepeda, dan pagar yang ikut terbawa. Angkot Bang Togar ditinggal di belakang, dan gapura jalan setapak terlihat di ujung sejak awal. Lembah, sawah, dan pohon baikan kelihatan di bawah. Belum dibuat: kambing yang menyeberang lebih dulu.

## Berkas dan titik sambung

| Berkas baru | Isi |
|---|---|
| `RdtLerengRules.h/.cpp`, `Tests/RdtLerengTests.cpp` | Aturan murni dan ujinya |
| `RdtLereng.h/.cpp` | Tempatnya: bongkah, kait, batu, debu |
| `RdtSeberang.cpp` | Gerak, pose, dan kamera Damar serta Kirana |
| `RdtStoryLereng.cpp`, `RdtAutopilotLereng.cpp` | Cerita dan pemain otomatis |
| `Tools/buat_lereng.py` | Modelnya |

Uji: `lereng`, `lereng_iseng`, `lereng_sendiri` (tidak boleh lulus), `lereng_pingsan`, dan `utuh`.
