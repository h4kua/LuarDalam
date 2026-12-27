# Luar Dalam

Game co-op dua pemain, layar belah, Unreal Engine 5.9 dan C++. Damar (kiri, pemain 0) menggendong rumah. Kirana (kanan, pemain 1) ada di dalamnya. Yang terjadi di luar terasa di dalam, dan sebaliknya. Baru Bab 1 yang bisa dimainkan. Tidak ada kode jaringan.

Balas pengguna dalam bahasa Indonesia sehari-hari, singkat. Nama aset, komentar, dan dokumen juga berbahasa Indonesia.

## Hemat konteks

- Jangan baca utuh: `RdtLips.inl`, `RdtHUD.cpp`, `RdtCharacters.cpp`, `RdtAutopilot.cpp`, `RdtStory.cpp`, `docs/rancangan-rumah-di-tangan.md`, `docs/naskah-bab-1.md`. Cari dengan `grep -n`, lalu baca potongannya.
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
| Bagian permainan | Tangga `RdtStairs*`, Kincir `RdtValley*` `RdtMend*`, Gua `RdtSpring*`, Titipan `RdtTitip*`, Sup dan Balon `RdtCellar*` `RdtSoup*`, Kebun dan bos `RdtPlaces*` `RdtMemories*` |
| Aturan murni yang bisa diuji sendiri | `*Rules.h`, `Tests/` |
| Daftar bab dan titik simpan | `RdtChapters.*`. Bab dengan `bBuilt = false` tampil "Bersambung" |
| Menu dan tampilan layar | `RdtMenu.*` (isi), `RdtHUDMenu.cpp` (gambar), `RdtGameModeMenu.cpp` (panggung di belakangnya), `RdtHUD.*` |
| Tombol dan stik | `RdtBind.*`, `RdtPad.*`, `RdtPlayerController.*` |
| Kartu tutorial | `RdtLessons.*` |
| Suara dan pencampurnya | `RdtSound.*`, `RdtMixer.*`, `RdtAmbience.*` |
| Pemain otomatis untuk uji | `RdtAutopilot*.cpp` |
| Model, tekstur, suara, level | `Tools/buat_*.py` (Blender atau Python), lalu `Tools/unreal/*.py`. Letak benda: `Tools/denah.py` |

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

Bagian: `tangga kincir sumber air titipan sup balon kecil bos`. Seluruh bab: `BATAS=1900 bash uji.sh selesai`. Lulus kalau tercetak `RDT_HASIL|...|LULUS`.

## Aturan yang mahal kalau dilanggar

1. Aset dibuat skrip. Jangan diubah tangan di editor, karena `level.py` menyusun ulang levelnya.
2. Mengubah satu kalimat dialog berarti membuat ulang suaranya: `buat_bicara.py`, `buat_bibir.py`, kompilasi, `unreal/_1.py`. Tanpa itu tokohnya bergumam.
3. Aset dimuat lewat nama. Folder aset baru harus ditambahkan ke `DirectoriesToAlwaysCook` di `Config/DefaultGame.ini`.
4. `Content/Characters` milik Epic dan tidak ikut di repo. `siapkan.ps1` menyalinnya.
5. Uji gambar paling banyak dua sekaligus, dan jangan mengompilasi saat uji berjalan.
6. Uji otomatis tidak bisa menilai rupa. Buka fotonya sebelum bilang selesai.

## Selera pemilik game

Seperti *It Takes Two*, tidak pusing. Tiap tantangan punya sebab dalam cerita. Teka-teki tanpa bocoran. Porsi Damar dan Kirana sama. Dialog seperti orang sungguhan. Tidak boleh ada celah untuk melompati bagian. Tidak ada tempat yang cuma pajangan.

## Dokumen, dibuka kalau perlu

| Mau tahu | Buka |
|---|---|
| Sudah sampai mana, apa yang belum terbukti, apa berikutnya | `docs/status.md` |
| Yang sudah ditolak atau ditetapkan pemilik. Baca sebelum mengusulkan hal baru | `docs/keputusan.md` |
| Cerita dari awal sampai akhir, kejutan, dan yang masih dirahasiakan | `docs/cerita-lengkap.md` |
| Siapa tokohnya, cara bicaranya, suaranya, dan letak tempatnya | `docs/tokoh-dan-dunia.md` |
| Isi sebelas bagian Bab 1 dan aturan merancang tantangan | `docs/cara-main.md` |
| Kalimat persis di Bab 1 (31 KB, dibuat `buat_naskah.py`) | `docs/naskah-bab-1.md` |
| Isi Bab 2 sampai 6 | `docs/rencana-6-bab.md` |
| Langkah lengkap, semua skenario uji, dan jebakan | `docs/cara-bangun-dan-uji.md` |
| Tiap permintaan pemilik satu per satu, dan yang menunggu manusia | `docs/checklist-perbaikan.md` |
| Main jarak jauh | `docs/main-online.md` |
| Riset dan rancangan awal (60 KB, sebagian sudah berubah) | `docs/rancangan-rumah-di-tangan.md` |

Kalau rancangan awal berbeda dengan dokumen lain, dokumen lain yang benar. Sesudah mengubah cerita, bagian, atau keputusan, perbarui dokumennya di pekerjaan yang sama.
