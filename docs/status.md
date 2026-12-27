# Status proyek

Terakhir diperbarui 27 Desember 2026, sesudah rilis v0.2.0. Perbarui berkas ini tiap ada rilis.

## Yang sudah jadi

| Hal | Keadaan |
|---|---|
| Pembuka dan Bab 1 | Bisa ditamatkan. Sebelas titik simpan |
| Bab 2 sampai 6 | Baru rancangan. Di menu tampil "Bersambung" dan tidak bisa dibuka |
| Suara tokoh | Sekitar 980 kalimat, dibuat VoxCPM2 di komputer sendiri |
| Menu, ganti tombol, stik, foto berdua, album bab | Jadi |
| Main jarak jauh | Lewat Parsec. Tidak ada kode jaringan. Lihat `main-online.md` |
| GitHub | https://github.com/h4kua/LuarDalam, publik, hak cipta dilindungi |
| Rilis | v0.2.0 (terbaru) dan v0.1.0, masing-masing dengan `LuarDalam-Windows.zip` |
| Video promosi | `Promosi/luar-dalam-tegak.mp4` (9:16) dan `luar-dalam-lebar.mp4` (16:9), 30 detik. Tidak ikut di repo |

## Riwayat

| Tanggal | Yang terjadi |
|---|---|
| 24 Des 2026 | Konsep dipilih. Pembuka dan Bab 1 versi pertama tamat dalam 82 detik oleh pemain otomatis, dan dinilai terlalu cepat. Diperluas: lembah, loteng, gudang, balon |
| 25 Des 2026 | Berganti nama dari "Rumah di Tangan" menjadi "Luar Dalam". Pak Jago, kampung, gua, tangga, rencana enam bab, tombol bisa diganti |
| 26 Des 2026 | Cerita ditulis ulang dari awal. Kejutan, obrolan Pak Jago, warga yang menanggapi, pegangan tangan, pencampur suara, tutorial. Diunggah ke GitHub, v0.1.0 |
| 27 Des 2026 | Semua suara dibuat ulang, latar menu baru, kamera obrolan, v0.2.0, video promosi dua bentuk |

Nama folder dan modul kodenya tetap `RumahDiTangan`.

## Hasil uji versi 0.2.0

- Main penuh otomatis lulus tanpa jatuh dari dunia, 1.629 detik termasuk semua dialog.
- 60 uji hitungan lulus. Skenario tombol, stik, tekan acak, dan titik rawan lulus.
- 29 cara melompati alur dicoba, 0 berhasil.
- Rata-rata 81 fps di RTX 4060 Laptop, dan 1 persen paling lambat 58 fps.
- Zip rilis dicoba dari folder kosong: menu dan bagian kampung. Bukan seluruh bab.

Kerepotan Kirana dibanding Damar menurut pemain otomatis. Yang dicari 0,6 sampai 1,6.

| tangga | kincir | sumber | air | titipan | sup | balon | kecil | bos |
|---|---|---|---|---|---|---|---|---|
| 1,01 | 0,90 | 1,13 | **0,54** | 0,62 | 0,66 | 1,18 | 1,23 | **1,83** |

Dua yang tebal di luar batas: di `air` Kirana kurang kerjaan, di `bos` Damar kurang kerjaan. Belum diperbaiki.

## Yang belum terbukti

- **Belum ada catatan Bab 1 ditamatkan manusia.** Target 30 menit untuk main cepat dan 1,5 sampai 2 jam untuk main santai belum pernah diukur.
- Suara dan musiknya hanya diperiksa mesin (kata, nada, tabrakan bunyi). Enaknya di telinga harus dinilai manusia. Komentar terakhir pemilik game: semuanya terdengar, tetapi jeda antar kata dan nadanya masih kurang.
- Stik Xbox atau PlayStation sungguhan belum dicoba. Yang diuji stik tiruan.
- Belum dicoba di komputer lain, dan belum dengan baterai.

## Berikutnya

1. Dua orang memainkan Bab 1 sampai tamat. Catat lamanya dan tempat mereka macet.
2. Perbaiki yang ditemukan, termasuk keseimbangan `air` dan `bos`.
3. Bab 2, "Kapal Selam Selokan". Tempatnya memakai lagi kampung, lembah, gudang, dan gua.

Bab 2 jangan dimulai sebelum nomor 1. Daftar rinci ada di `checklist-perbaikan.md`.
