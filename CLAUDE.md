# Gendong Rumah

Game co-op dua pemain, layar belah, Unreal Engine 5.9 dan C++. Damar (kiri, pemain 0) menggendong rumah. Kirana (kanan, pemain 1) ada di dalamnya. Yang terjadi di luar terasa di dalam, dan sebaliknya. Rilis v0.3.0 memuat cerita utuhnya: satu perjalanan utuh dari jam tiga pagi sampai jam delapan, tanpa bab dan tanpa "Bersambung"; paruh keduanya memakai bagian Bab 1 lama. Tidak ada kode jaringan.

Balas pengguna dalam bahasa Indonesia sehari-hari, singkat. Nama aset, komentar, dan dokumen juga berbahasa Indonesia.

## Hemat konteks

- Jangan baca utuh: `RdtLips*.inl`, `RdtEnglish.inl`, `Tools/inggris/*.txt`, `RdtHUD.cpp`, `RdtCharacters.cpp`, `RdtAutopilot.cpp`, `RdtStory.cpp`, `docs/rancangan-rumah-di-tangan.md`, `docs/naskah-bab-1.md`. Cari dengan `grep -n`, lalu baca potongannya.
- Tiap berkas `.h` dibuka satu kalimat yang menerangkan isinya. Baca itu dulu.
- Sebelum mengubah sebuah sistem, cari namanya di bagian "Jebakan" pada `docs/cara-bangun-dan-uji.md`.

## Peta

Semua di `RumahDiTangan/`. Kode di `Source/RumahDiTangan/`.

| Mau mengubah | Buka |
|---|---|
| Alur cerita dan dialog | `RdtStory*.cpp`, satu berkas per bagian. Baris dialog: `TEXT("K?...")`, huruf 1 pembicara, huruf 2 suasana |
| Adegan dan kameranya | `RdtScene.*`, `RdtStoryScenes.cpp` |
| Gerak, kamera, dan tangan tokoh | `RdtCharacters.*`, `RdtBody.*` (`Grab`, `Press`), `RdtDamarFree.cpp`, `RdtDamarCave.cpp` |
| Rumah dan kemiringannya | `HouseCarried.*`, `HouseStateSubsystem.*`, `RdtTilt.*` |
| Dunia luar dilihat dari jendela | `OutsideView.*` |
| Bagian permainan | Tangga `RdtStairs*`, Kincir `RdtValley*` `RdtMend*`, Gua `RdtSpring*`, Titipan `RdtTitip*` `RdtDamarTitip.cpp`, Sup `RdtCellar*` `RdtSoup*`, Balon `RdtBalloon.cpp` (aturan) `RdtSky.*` (yang terlihat di udara), Kebun dan bos `RdtPlaces*` `RdtMemories*` |
| Tugas di layar dan baris tombolnya | `RdtStoryTugas.cpp`, `GetObjective` di tiap `RdtStory*.cpp` |
| Perjalanan malam, cerita baru | Pembuka `RdtNight.*`, `RdtStoryMalam.cpp`; Tempuran `RdtConfluence*`, `Rdt*Tempuran.cpp`, `Tools/buat_tempuran.py`; lantai atas yang lapuk `RdtLantai*`, panjat tangga `RdtTangga.cpp`, pintu yang isinya kelihatan `RdtCelah.*`, `RdtStoryLantai.cpp`, `Tools/buat_lantai.py`; loteng `RdtLampRules.h`; talang `RdtGutter*`, `RdtDamarTalang.cpp`, `RdtStoryTalang.cpp`, `Tools/buat_talang.py`; gorong-gorong `RdtPipe*`, `RdtGuling.cpp`, `RdtStoryGorong.cpp`, `Tools/buat_gorong.py`; balai dan angkot `RdtBalai*`, `RdtAngkot*`, `RdtTukar.cpp`, `RdtHands.h`, `RdtStoryBalai.cpp`, `RdtStoryAngkot.cpp`, `Tools/buat_balai.py`; lereng longsor `RdtLereng*`, `RdtSeberang.cpp`, `RdtStoryLereng.cpp`, `Tools/buat_lereng.py`; jalan setapak antar tempat `RdtTrail*`, `RdtStorySetapak.cpp`; Tangga Air `RdtBak*`, `RdtHaul.cpp`, `RdtStoryBak.cpp`, `Tools/buat_bak.py`; kampung sampai tamat `RdtStoryTamat.cpp` |
| Jam, langit, dan hujan cerita malam | `RdtStoryLangit.cpp`, `RdtRamai.*` |
| Tumbuhan tepi jalan, hewan kecil, akibat celaka | `RdtRamai.*`, `RdtJalur.inl` (`Tools/buat_jalur.py`), `Tools/buat_ramai.py`; celaka `RdtOut.cpp`, bekasnya `ShowScars` |
| Aturan murni yang bisa diuji sendiri | `*Rules.h`, `Tests/` |
| Daftar bab dan titik simpan | `RdtChapters.*`. Pemain hanya melihat satu cerita; bab lama cuma untuk uji |
| Menu dan tampilan layar | `RdtMenu.*` (isi), `RdtHUDMenu.cpp` (gambar), `RdtGameModeMenu.cpp` (panggung di belakangnya), `RdtHUD.*` |
| Tombol dan stik | `RdtBind.*`, `RdtPad.*`, `RdtPlayerController.*`; keyboard teman lewat Parsec `RdtTeman.*` |
| Kartu tutorial | `RdtLessons.*` |
| Bahasa Inggris | `Tools/inggris/dialog.txt` dan `layar.txt` (terjemahan), `buat_inggris.py`, `RdtWords.*` |
| Suara dan pencampurnya | `RdtSound.*`, `RdtMixer.*`, `RdtAmbience.*` |
| Pemain otomatis untuk uji | `RdtAutopilot*.cpp` |
| Prototipe ukuran dunia malam, terpisah dari permainannya | `RdtProto.*`, `Tools/prototipe.sh` |
| Model, tekstur, suara, level | `Tools/buat_*.py` (Blender atau Python), lalu `Tools/unreal/*.py` (`poles.py` menghaluskan bahannya). Letak benda: `Tools/denah.py` |

## Perintah

Dari `RumahDiTangan/Tools`, Git Bash. Editor dan game harus tertutup saat kompilasi.

```bash
powershell -File kompilasi.ps1            # kompilasi
bash uji.sh unit                          # uji hitungan
bash uji.sh kincir sup                    # mainkan bagian itu otomatis, tanpa gambar
GAMBAR=1 bash uji.sh kincir               # sama, dengan foto di Saved/UjiMiring dan fps
python periksa_dialog.py                  # kalimat muat di kotaknya
bash rekam.sh bos 60                      # rekam gameplay ke Saved/Film; disusun video_promosi.py dari video_promosi.json, tegak atau BENTUK=lebar
```

Bagian: `tangga kincir sumber air titipan sup balon kecil bos`, dan `malam`, `talang`, `tempuran`, `bak`, `gorong`, `balai`, `angkot`, `lereng`, `tamat`, `utuh` (`BATAS=2900`) untuk cerita baru. Seluruh bab: `BATAS=1900 bash uji.sh selesai`. Lulus kalau tercetak `RDT_HASIL|...|LULUS`.

## Aturan yang mahal kalau dilanggar

1. Aset dibuat skrip. Jangan diubah tangan di editor, karena `level.py` menyusun ulang levelnya.
2. Mengubah satu kalimat dialog berarti membuat ulang suaranya: `buat_bicara.py`, `buat_bibir.py`, kompilasi, `unreal/_1.py`. Tanpa itu tokohnya bergumam. Terjemahannya di `Tools/inggris` dan suara Inggrisnya ikut dibuat ulang; tulisan layar yang baru juga perlu terjemahan.
3. Aset dimuat lewat nama. Folder aset baru harus ditambahkan ke `DirectoriesToAlwaysCook` di `Config/DefaultGame.ini`.
4. `Content/Characters` milik Epic dan tidak ikut di repo. `siapkan.ps1` menyalinnya.
5. Uji gambar paling banyak dua sekaligus, dan jangan mengompilasi saat uji berjalan.
6. Uji otomatis tidak bisa menilai rupa. Buka fotonya sebelum bilang selesai.

## Selera pemilik game

Terinspirasi ritme variasi dan co-op dari *It Takes Two*, dengan mekanik dan identitas sendiri. Tidak pusing. Tiap tantangan punya sebab dalam cerita. Teka-teki tanpa bocoran. Porsi Damar dan Kirana sama. Damar harus menempuh dunia luar, tidak terkurung di sekitar halaman. Ruang terasa luas lewat jarak, elevasi, landmark, dan traversal bermakna, bukan jalan kosong. Parkour panjang, bertahap, sulit tapi adil, dan mekaniknya berbeda menurut tempat. Dunia terasa dihuni. Dialog seperti orang sungguhan. Tidak boleh ada celah untuk melompati bagian. Tidak ada tempat yang cuma pajangan.

## Dokumen, dibuka kalau perlu

| Mau tahu | Buka |
|---|---|
| Sudah sampai mana, apa yang belum terbukti, apa berikutnya | `docs/status.md` |
| Yang sudah ditolak atau ditetapkan pemilik. Baca sebelum mengusulkan hal baru | `docs/keputusan.md` |
| Cerita dari awal sampai akhir, kejutan, dan yang masih dirahasiakan | `docs/cerita-lengkap.md` |
| Siapa tokohnya, cara bicaranya, suaranya, dan letak tempatnya | `docs/tokoh-dan-dunia.md` |
| Isi sebelas bagian Bab 1 dan aturan merancang tantangan | `docs/cara-main.md` |
| Kalimat persis di Bab 1 (31 KB, dibuat `buat_naskah.py`) | `docs/naskah-bab-1.md` |
| Peta produksi cerita utuh | `docs/rencana-6-bab.md` |
| Tambahan supaya ceritanya tiga jam, urutan membuatnya | `docs/rancangan-tiga-jam.md` |
| Prompt riset dan rancangan world building/traversal untuk Claude | `docs/prompt-claude-worldbuilding.md` |
| Langkah lengkap, semua skenario uji, dan jebakan | `docs/cara-bangun-dan-uji.md` |
| Tiap permintaan pemilik satu per satu, dan yang menunggu manusia | `docs/checklist-perbaikan.md` |
| Main jarak jauh, mencari penguji | `docs/main-online.md`, `docs/panduan-beta.md` |
| Riset dan rancangan awal (60 KB, sebagian sudah berubah) | `docs/rancangan-rumah-di-tangan.md` |

Kalau rancangan awal berbeda dengan dokumen lain, dokumen lain yang benar. Sesudah mengubah cerita, bagian, atau keputusan, perbarui dokumennya di pekerjaan yang sama.

Untuk cerita dan world building, urutan acuan sekarang: `cerita-lengkap.md`, `rencana-6-bab.md`, `tokoh-dan-dunia.md`, lalu `keputusan.md`. `naskah-bab-1.md`, `cara-main.md`, dan panduan uji masih mencatat build v0.2.0; jangan anggap isinya sudah cocok dengan rancangan cerita baru.
