# Tahap 0: Uji Miring - Rencana Kerja

Dokumen ini adalah rencana prototipe historis dari 24 Desember 2026. Ia menjelaskan sistem miring yang sudah menjadi fondasi build; bukan peta dunia atau cerita penuh yang sekarang dirancang.

> **Untuk pelaksana:** kerjakan tugas berurutan di satu sesi (mode "native", superpowers:executing-plans). Tandai langkah dengan kotak centang.

**Tujuan:** satu ruangan polos yang bisa dimiringkan oleh Damar (luar) dan dilewati oleh Kirana (dalam), di satu PC dengan layar terbagi dua.

**Arsitektur:** ruangan Dalam diam di tempat, 500 meter dari area Luar. Damar mengubah satu nilai miring di `UHouseStateSubsystem`, dan semua yang ada di Dalam membaca nilai itu. Lemari digerakkan oleh simulasi satu sumbu yang bisa diuji tanpa engine fisika. Hiasan memakai fisika Chaos dengan gaya gravitasi buatan.

**Alat:** Unreal Engine 5.9 (C++ dan Python editor), Blender 5.3.1 (Python), MSVC 14.44.

**Rancangan acuan:** `docs/rancangan-rumah-di-tangan.md`, bagian 4.3, 6 (T1), 7, 10, 11, 12, dan 13.

## Batasan umum

- Miring maksimum 35 derajat ke segala arah.
- Gesekan: ringan 0,14 (8 derajat), sedang 0,32 (18 derajat), berat 0,53 (28 derajat).
- Kamera Dalam ikut miring 30 persen, dengan pilihan 0 persen. Kamera Luar tidak pernah ikut miring.
- Layar dibagi kiri (Luar, Damar) dan kanan (Dalam, Kirana).
- Skala rumah 1:20. Ruangan 12 x 5 x 3,2 meter menjadi 60 x 25 x 16 sentimeter.
- Lubang selebar 3 meter. Kirana hanya bisa melompat sekitar 2 meter.
- Gagal lalu main lagi dalam dua detik.
- 60 fps di 1080p layar terbagi. Lumen mati.
- Tidak termasuk Tahap 0: guling 90 derajat, air, panas, oper barang, suara, getaran, dan main online.

## Keputusan tambahan untuk Tahap 0

- **Sumbu:** kanan Damar = +X ruangan. Kamera awal Kirana menghadap -Y, sehingga "kanan" sama di kedua layar.
- **Lemari:** bufet 2,9 x 1,2 x 0,9 meter di atas dua balok sisa lantai. Kalau pusatnya berada di dalam 15 cm dari tengah lubang dengan kecepatan maksimum 240 cm/detik, balok patah dan bufet jatuh sampai atasnya rata dengan lantai. Kalau terlalu cepat, ia lewat dan menabrak dinding.
- **Setelah menabrak:** bufet tidak kembali sendiri. Damar memiringkan ke arah sebaliknya. Ini berbeda dari rancangan (kembali otomatis) karena lebih analog dan tidak pernah macet.
- **Dorongan Kirana:** mulai 8 derajat dan mencapai 300 cm/detik pada 35 derajat. Berpegangan membuatnya nol. Tidak ada dorongan di udara, sehingga lubang tidak bisa dilompati dengan bantuan miring.
- **Tamat:** Kirana menekan saklar di ujung ruangan, lalu jendela rumah kecil di tangan Damar menyala.
- **Rumah kecil** menampilkan bufet mini dan Kirana mini yang meniru gerak aslinya. Atapnya hilang saat Damar memiringkan.
- **Satu papan ketik cukup untuk dua orang**, supaya bisa diuji tanpa stik.

## Yang perlu diwaspadai

1. Miring ditahan penuh terus-menerus: bufet menabrak dinding, bukan menembusnya.
2. Kirana berdiri di jalur bufet: ia terdorong, tidak terjepit selamanya.
3. Kirana jatuh saat bufet belum terpasang: ia muncul lagi dan teka-teki tetap bisa diselesaikan.
4. Tombol dilepas saat rumah miring: rumah kembali tegak dengan mulus.
5. Frame rate rendah: hasil simulasi bufet tetap sama karena memakai langkah waktu tetap.

## Susunan berkas (`RumahDiTangan/`)

| Berkas | Tugas |
|---|---|
| `Source/RumahDiTangan/RdtTilt.*` | Hitungan miring, gravitasi, dorongan, dan kamera (fungsi murni) |
| `Source/RumahDiTangan/RdtSlide.*` | Simulasi bufet satu sumbu (struct murni) |
| `Source/RumahDiTangan/HouseStateSubsystem.*` | Keadaan rumah bersama |
| `Source/RumahDiTangan/HouseGravityComponent.*` | Gravitasi untuk hiasan |
| `Source/RumahDiTangan/SlidingCabinet.*`, `HangingLamp.*`, `HouseCarried.*` | Benda di level |
| `Source/RumahDiTangan/RdtCharacters.*` | Damar dan Kirana |
| `Source/RumahDiTangan/RdtPlayerController.*` | Membaca papan ketik dan stik |
| `Source/RumahDiTangan/RdtGameMode.*`, `RdtHUD.*` | Aturan main, teks, dan catatan uji |
| `Source/RumahDiTangan/RdtAutopilot.*` | Pemain otomatis untuk uji dari awal sampai akhir |
| `Source/RumahDiTangan/Tests/RdtTests.cpp` | Uji otomatis |
| `Tools/buat_model.py` | Membuat model di Blender |
| `Tools/unreal/*.py` | Mengimpor model dan menyusun level di Unreal (menggantikan `susun_level.py`, lihat `docs/cara-bangun-dan-uji.md`) |

---

### Tugas 1: Kerangka proyek
**Menghasilkan:** modul `RumahDiTangan` dan target `RumahDiTanganEditor`.
- [x] Buat `.uproject`, target, modul, dan salin karakter Mannequin dari templat Unreal.
- [x] Kompilasi. Lulus: `Result: Succeeded`.

### Tugas 2: Hitungan miring dan bufet
**Menghasilkan:**
- `RdtTilt::ClampTilt(FVector2D Deg) -> FVector2D`
- `RdtTilt::HouseRotation(FVector2D Deg) -> FQuat`
- `RdtTilt::LocalDown(FVector2D Deg) -> FVector`
- `RdtTilt::StepTilt(FVector2D Current, FVector2D Target, float Dt) -> FVector2D`
- `RdtTilt::DriftVelocity(FVector2D Deg) -> FVector2D`
- `RdtTilt::CameraRotation(FRotator Base, FVector2D Deg, float Follow) -> FRotator`
- `FSlideSim { X, V, Phase, Drop, CrashCount; void Advance(FVector2D TiltDeg, float Dt); }`

Uji `Rdt.Tilt.*` dan `Rdt.Slide.*`:
- [x] Miring (60, 0) dibatasi jadi (35, 0), dan (35, 35) dibatasi jadi panjang 35.
- [x] Miring kanan 30 derajat: `LocalDown.X = 0,5`, `Z = -0,866`, dan sama dengan `HouseRotation.UnrotateVector(Down)`.
- [x] Dorongan nol di bawah 8 derajat, 300 di 35 derajat, dan lebih kecil dari kecepatan jalan 350.
- [x] Kamera dengan ikut 0 persen sama persis dengan kamera dasar. Dengan 30 persen pada miring 30 derajat, gulungnya 9 derajat.
- [x] Bufet diam pada 27 derajat dan bergerak pada 29 derajat.
- [x] Miring penuh terus: bufet lewat, `CrashCount = 1`, dan X tidak melebihi 455.
- [x] Miring penuh lalu ditegakkan: ada pemain wajar yang bisa berhenti di tengah lubang (`Phase = Bridged`).
- [x] Hasil pada 30 fps dan 144 fps sama.
- [x] Setelah menabrak, miring ke kiri membawanya kembali.

### Tugas 3: Model Blender
**Menghasilkan** FBX di `Tools/model/`: `SM_Ruang`, `SM_Balok`, `SM_Rumah_Luar`, `SM_Rumah_Atap`, `SM_Rumah_Jendela`, `SM_Bufet`, `SM_Lampu`, `SM_Saklar`, `SM_Toples`, `SM_Sendok`, `SM_Apel`, `SM_Kursi`.
- [x] Dinding ruangan satu sisi, sehingga kamera di luar ruangan tetap bisa melihat ke dalam.
- [x] Render satu gambar pratinjau dan periksa.

### Tugas 4: Aktor permainan
**Memakai** Tugas 2. **Menghasilkan** kelas C++ yang ditempatkan oleh `susun_level.py`.
- [x] Subsystem, gravitasi, bufet, lampu, rumah yang dibawa, dua karakter, pengendali, mode permainan, dan HUD.
- [x] Catatan uji ditulis ke `Saved/UjiMiring/catatan.csv`: waktu selesai, jumlah jatuh, jumlah tabrakan, dan fps.

### Tugas 5: Level
- [x] `susun_level.py` mengimpor FBX, membuat material, dan menyimpan `/Game/Maps/UjiMiring`.
- [x] Skrip aman dijalankan ulang.

### Tugas 6: Uji dari awal sampai akhir
Pemain otomatis `-RdtAuto=<skenario>` memakai jalur masukan yang sama dengan pemain asli.
- [x] `selesai`: bufet terpasang, Kirana menyeberang, saklar ditekan.
- [x] `tabrak`: miring penuh, bufet menabrak, lalu tetap bisa diselesaikan.
- [x] `jatuh`: Kirana tidak berpegangan, jatuh, dan muncul lagi dalam dua detik.
- [x] `lompat`: Kirana melompat ke lubang tanpa jembatan dan tidak sampai.
- [x] Tangkapan layar diperiksa: kiri Luar, kanan Dalam, dan kejadiannya terbaca.
- [x] Ukur fps pada 1920 x 1080.

### Setelah itu (hanya bisa dilakukan manusia)
Tiga pasangan penguji memainkan T1. Lulus kalau minimal dua pasangan selesai tanpa diberi tahu caranya, dan tidak ada yang pusing setelah 10 menit.

## Hasil, 24 Desember 2026

Semua langkah di atas selesai. Uji unit 9 dari 9 lulus dan 9 skenario otomatis lulus: `selesai`, `tabrak`, `jatuh`, `lompat`, `jepit`, `hiasan`, `ulang`, `tombol`, `stik`. Pada 1920 x 1080 rata-ratanya sekitar 200 fps dan 1 persen terendahnya 128 fps.

Yang ditemukan dan diperbaiki saat uji:

- Benda yang berguling ke bawah kaki Kirana ikut memutar kameranya, sampai 36 derajat. Sekarang semua skenario gagal kalau kamera berputar tanpa disuruh.
- Lubang tidak punya dasar, sehingga benda kecil jatuh terus tanpa henti.
- Rumah mini tertutup badan Damar saat dibawa berjalan. Sekarang dijunjung di atas kepala, lalu turun ke depan dada saat dimiringkan.

Belum diuji: stik sungguhan, dan pemain manusia. Tahap 0 baru lulus setelah minimal 2 dari 3 pasangan menyelesaikan T1 tanpa diberi tahu, dan tidak ada yang pusing setelah 10 menit.
