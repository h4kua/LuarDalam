# Status proyek

Terakhir diperbarui 31 Desember 2026. Rilis terakhir v0.3.0, berisi cerita utuh. Judul bagian di bawah yang bertulisan "belum dirilis" ditulis sebelum rilis itu.

## Yang sudah jadi

| Hal | Keadaan |
|---|---|
| Pembuka dan Bab 1 | Bisa ditamatkan. Sebelas titik simpan |
| Perjalanan malam, cerita baru | Bisa ditamatkan dari "Main Baru". Baru dimainkan pemain otomatis |
| Bagian yang belum dibuat | Lihat "Yang tetap belum dibuat" di `rancangan-balai-angkot.md`. Di game tidak ada lagi tulisan "Bersambung" |
| Suara tokoh | Sekitar 1.860 kalimat per bahasa, dibuat VoxCPM2 di komputer sendiri |
| Bahasa Inggris, tulisan dan suara tokoh | Jadi, dirilis di v0.3.0. Diganti dari menu judul atau Pengaturan |
| Menu, ganti tombol, stik, foto berdua, satu cerita tanpa album bab | Jadi |
| Main jarak jauh | Lewat Parsec, keyboard dua orang dipisah sendiri. Tidak ada kode jaringan. Belum terbukti dengan dua orang. Lihat `main-online.md`. Panduan untuk penguji: `panduan-beta.md` |
| GitHub | https://github.com/h4kua/LuarDalam, sedang privat (dicek 31 Desember), hak cipta dilindungi |
| Rilis | v0.3.0 (terbaru) dengan `GendongRumah-Windows.zip`. v0.2.1, v0.2.0, dan v0.1.0 dengan `LuarDalam-Windows.zip` |
| Prototipe ukuran dunia malam | Jadi, `Tools/prototipe.sh`. Baru dijalani pemain otomatis |
| Video promosi | `Promosi/luar-dalam-tegak.mp4` (9:16) dan `luar-dalam-lebar.mp4` (16:9), 30 detik. Tidak ikut di repo |

## Riwayat

| Tanggal | Yang terjadi |
|---|---|
| 24 Des 2026 | Konsep dipilih. Pembuka dan Bab 1 versi pertama tamat dalam 82 detik oleh pemain otomatis, dan dinilai terlalu cepat. Diperluas: lembah, loteng, gudang, balon |
| 25 Des 2026 | Berganti nama dari "Rumah di Tangan" menjadi "Luar Dalam". Pak Jago, kampung, gua, tangga, rencana enam bab, tombol bisa diganti |
| 26 Des 2026 | Cerita ditulis ulang dari awal. Kejutan, obrolan Pak Jago, warga yang menanggapi, pegangan tangan, pencampur suara, tutorial. Diunggah ke GitHub, v0.1.0 |
| 27 Des 2026 | Semua suara dibuat ulang, latar menu baru, kamera obrolan, v0.2.0, video promosi dua bentuk |
| 28 Des 2026 | v0.2.1: percobaan memperbaiki GPU yang macet. Komputer pemilik belum membuktikannya |
| 28 dan 29 Des 2026 | Belum dirilis. Mainan Damar di kebun dan pertarungan Oyen dirancang ulang, arah aduk sup di stik dibetulkan, pemain otomatis yang berulah dijalankan di semua bagian, model yang bolong ditambal, prototipe ukuran dunia |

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

Dua yang tebal di luar batas: di `air` Kirana kurang kerjaan, di `bos` Damar kurang kerjaan.

Sesudah v0.2.1, `bos` menjadi 0,96 dan `kecil` 1,11. `air` belum diperbaiki. Dari catatan main pemilik sendiri tanggal 27, perbandingannya lebih timpang daripada pemain otomatis: titipan 0,42 dan sup 0,29.

## Hasil uji 29 Desember (belum dirilis)

- 64 uji hitungan lulus. Tiap bagian lulus sendiri-sendiri, begitu juga skenario stik, tombol, titik rawan, dan pemain yang berulah (`_iseng`).
- 29 cara melompati alur dicoba lagi, 0 berhasil.
- Main penuh sekali jalan lulus dengan tiga cara (pemain otomatis biasa, stik tiruan, tombol), 0 jatuh. Yang memutar semua dialog selesai dalam 1.781 detik.
- Uji penuh pertama macet di tangga: Damar jatuh ke belakang papan, dan pemain otomatisnya memaksa lewat celah yang lebih sempit dari badannya. Pemain manusia tinggal memutari meja. Kasusnya sekarang punya uji sendiri, `tangga_belakang`.
- Sebab alur terasa tiba-tiba: celetukan kecil menghapus sisa percakapan di belakangnya. Pemain yang cepat kehilangan sekitar 140 kalimat dalam satu bab, termasuk alasan masuk gua, alasan mencari gagang keran, kancing hati, dan surat Nenek. Percakapan cerita sekarang disambung lagi (`SayKeep`, `InterruptKeep`).
- Satu bab penuh berbahasa Inggris lulus, 0 kalimat tanpa suara. Sembilan bagian dimainkan dengan gambar, dan tidak ada tulisan yang belum diterjemahkan. Pembuka dan jembatan belum difoto dalam bahasa Inggris.
- Main sembarangan (`_iseng`) dengan benih baru lulus di enam bagian: tangga, kincir, air, titipan, kecil, dan bos. Damar pernah bisa keluar kebun dari pot di samping pintunya; sekarang diuji `bos_pagar`.
- Bos bisa macet selamanya kalau Oyen terjepit di antara bedeng (13 % posisi). Sudah dibetulkan dan punya uji sendiri.
- Rekaman suara kebun, 45 detik pertama: ucapan terpotong 0, bertumpuk 0, tenggelam 0. Sebelumnya 5, 7, dan 3 dalam 400 detik, hampir semuanya di 45 detik itu.

## Cerita malam sampai tamat (30 Desember, belum dirilis)

Sesudah Tempuran, ceritanya berlanjut ke kampung pukul setengah lima pagi, banjir, saluran di bawah kampung, matahari terbit di halaman sendiri, terbang, kebun dan kuitansi, Oyen, keranjang Kakek, lampion kaleng, lalu pulang dan "Tamat". Isinya di `RdtStoryTamat.cpp`. Bagian mainnya memakai bagian lama dengan kalimat yang diganti lewat daftar `Tonight()`.

Pemain otomatis: `tamat` (dari kampung) lulus dalam 681 detik tanpa jatuh, `bos` dan `balon` dengan `LAIN="-RdtMalam"` lulus. `utuh` (dari menit pertama sampai tamat) lulus dalam 1.092 detik tanpa jatuh. Uji ini menemukan bug yang tidak terlihat di uji per bagian: sesudah talang, kaki Damar tetap mati di awal Tempuran. Sudah dibetulkan di `PrepareConfluence`. Sudah terpasang di proyek asli dengan suara Indonesia dan Inggris; cerita lama (`selesai`) tetap lulus. Belum dimainkan orang.

## Lereng longsor, nama baru, dan Parsec (31 Desember, belum dirilis)

Lereng longsor ada di antara angkot dan jalan pulang: 130 meter, 32 bongkah, tujuh celah yang cuma bisa dilewati berdua. Uji: `lereng` lulus 56 detik, `lereng_pingsan` lulus, `lereng_sendiri` berhenti di celah pertama sesudah 13 kali jatuh. Kesulitannya baru dihitung dan dijalani pemain otomatis.

Diukur sendirian dengan gambar: 66 fps, 1 persen paling lambat 53. Uji hitungan: 87 lulus. `ganti`, `kincir_tombol`, `kincir_stik`, `angkot`, `titipan`, `balai`, `lereng_iseng`, dan `menu` lulus sesudah cara membaca keyboardnya diubah. `Paket/GendongRumah-Windows.zip` (746 MB) dicoba dari folder kosong: bagian lereng sampai selesai.

`utuh` lulus dalam 1.782 detik tanpa jatuh, dari menit pertama sampai tamat. Percobaan pertamanya gagal: sesudah lereng Kirana terkunci di atap. Sudah dibetulkan, dan sambungannya diuji `tamat_lereng`.

Belum terbukti: dua keyboard lewat Parsec sungguhan. Yang sudah diperiksa cuma bahwa tombol buatan program datang tanpa nama alat, dan itu tanda yang dipakai gamenya.

Yang masih terlihat: tangan Damar menembus tiang di balai (sampai 17 cm, sekejap), dan tangan Kirana menembus badannya waktu mengikat barang di titipan (12 cm).

Yang dulu pendek sudah ditambah: lemari jembatan dilanjutkan lantai atas yang lapuk, dan gorong-gorong punya kejar-kejaran air. Lihat bagian di bawah. Balon (111 detik) belum ditambah. Keran air cuma ada di Bab 1 lama. Titipan dan sup sengaja tenang.

## Sesudah v0.3.0 (31 Desember, belum dirilis)

Semua hasil di bawah dari pemain otomatis. Belum dimainkan manusia.

- **Lantai atas** (`tangga_lantai`): lulus, 33 detik, tanpa jatuh. Tiga jalur, empat perabot, Damar memiringkan, Kirana menyeberang. Panci Nenek menahan genteng yang rontok.
- **Kejar-kejaran air** (`gorong`): lulus, 235 detik untuk seluruh gorong-gorong, tidak tersusul, fps 71.
- **Pertemuan di halaman** mulai begitu Damar dan Kirana berdekatan, di mana pun. Sebelumnya menunggu Kirana lewat gerbang dan satu genteng ditambal, jadi pemain bisa berdiri berhadapan tanpa ada yang terjadi.
- **Pindah ruangan tanpa tombol**: Kirana memegang tangga tali begitu ia berjalan ke situ, lalu dipanjat dengan arah jalan. Pintu dimasuki dengan berjalan. Kodenya `RdtTangga.cpp`. Damar masuk talang dan gua dengan berjalan ke mulutnya.
- **Pintu yang kelihatan isinya**: pintu lantai atas ke ruang tangga, pintu loteng, lubang dapur ke atas, lubang loteng ke dapur, lubang dapur ke gudang, dan pintu tanah ke gua (`RdtCelah.*`). Yang belum: arah pulangnya, yaitu dari gudang ke dapur, dari ruang tangga ke dapur, dan dari gua ke halaman. Di lubang yang dipanjat dan di pintu tanah, layarnya masih meredup sebentar waktu pindah. Kirana baru bisa turun ke gudang sesudah tutupnya terbuka penuh. Fotonya: `sup_ambang` dan `sumber_ambang`. Dasar gudang yang dalam masih gelap, dinding batunya kelihatan.
- **Main asal sesudah perubahan ini**: `bak_iseng`, `lereng_iseng`, `gorong_iseng`, dan `tempuran_iseng` lulus. Pemain otomatisnya sekarang berhenti berulah sesudah tiga kali mulai atau lima menit, lalu bagiannya harus tetap bisa ditamatkan.
- **Cerita utuh** (`utuh`): lulus sampai tamat dalam 1.851 detik, tanpa tertarik balik dan tanpa aset yang hilang. Dijalankan tanpa gambar.
- Lulus juga: `talang`, `sumber`, `kincir`, `sup`, `tangga`, `malam`, `tangga_lantai_sendiri`, `tangga_lantai_pingsan`, dan semua uji hitungan. Lantai atas dijalankan sendirian: 80 fps, 1 persen terendah 66.
- **Jembatan gantung**: dasar lembahnya sekarang ada, dengan sungai, kampung, hutan, dan tiang batu. Rumput dan pohon yang melayang di langit sudah hilang.
- **Menu tombol** (`ganti`): lulus. Kolom pemain dipindah dengan panah kiri dan kanan, dan tombol yang ditunggu ditulis besar di tengah.
- **Pengaman keluar peta** tidak lagi menarik Kirana di tengah lompatan di lantai atas, dan Damar tidak bisa lagi menembus gerbang samping halaman.

## Gorong-gorong, balai, angkot, dan jalan setapak (30 Desember, belum dirilis)

- **Bagian baru:** gorong-gorong (rumah digulingkan, Kirana memindahkan palang jendela), balai (Kirana jadi raksasa di layar tancap, Damar mengangkat tiang tratag), dan angkot (bertukar tempat: Damar di dalam, Kirana memikul di atap). Rancangannya di `rancangan-balai-angkot.md`.
- **Bagian yang dirombak:** sarang kelelawar tidak bisa lagi ditembus Damar sendirian, dan Sup Wangi sekarang bersebab: jalan putus dan longsor, jadi rumahnya diterbangkan dengan panas sup.
- **Jalan setapak** menyambung talang ke Tempuran, Tempuran ke kampung, dan longsoran ke halaman rumah. Pemain berjalan sendiri, sekitar sepuluh detik kalau lari terus.
- **Mengantar barang tetangga** tidak lagi menuntut Damar membidik. Rumahnya disandarkan di depan bangku, kemiringannya bertahan waktu dilepas, dan pemiliknya menunjuk tempatnya. Penyebab susahnya dulu: posisi, arah, dan miring harus pas bersamaan, dan miringnya balik rata begitu tombolnya dilepas.
- **Tiang tratag bisa oleng.** Damar dulu cuma menekan sekali lalu diam (sibuk 20 persen, menganggur sampai 11 detik). Sekarang ia menjaga tiangnya tegak; menganggur paling lama 2 detik.
- **Hasil uji 30 Desember siang:** `utuh` lulus 1.479 detik tanpa jatuh di proyek asli, `selesai` lulus, 80 uji hitungan lulus. fps sendirian: titipan 74, talang 74, angkot 69, gorong-gorong 89; 1 persen paling lambat 63 ke atas. Terpasang di proyek asli dengan suara dua bahasa. Belum dimainkan orang.
- **Petunjuk mekanik cuma di awal.** Tiap baris cara main tampil paling lama sembilan detik, lalu tidak muncul lagi kecuali pemain bertanya ke Pak Jago (H).
- Versi panjang rangkaian 7 dan 8 di `rencana-6-bab.md` masih rancangan.

## Celaka, keseimbangan, dan layar yang lebih sepi (30 Desember malam, belum dirilis)

- **Pingsan di tempat** di gorong-gorong, balai, angkot, dan balon, untuk Damar maupun Kirana. Celaka berdua mengulang bagiannya. Tabel siapa bisa celaka di mana ada di `cara-main.md`.
- **Kerja baru** supaya dua-duanya sibuk. Angkanya kerepotan Kirana dibanding Damar menurut pemain otomatis:

| Bagian | Yang ditambah | Sebelum | Sesudah |
|---|---|---|---|
| Gorong-gorong | Enam kubangan lumpur | 0,45 | 0,57 |
| Balai | Angin lebih kencang | 2,39 | 1,79 |
| Angkot | Tali kendor delapan kali, tujuh lagi di kabut | 0,54 | 0,77 |
| Balon | Empat pasang tali layangan, angin samping | di luar batas | 0,62 |

  Yang dicari 0,6 sampai 1,6. Balai dan gorong-gorong masih sedikit di luar batas.
- **Tulisan di layar dikurangi.** Tugas tampil 8 detik lalu hilang, dan muncul lagi tiap 45 detik atau kalau bertanya ke Pak Jago. Tombol yang sudah sembilan detik terlihat tinggal ikonnya. Selama ada yang celaka, tugas dan petunjuk hilang; yang tampak hati dan tombolnya.
- **Rombongan pertama di balai untuk belajar,** tidak bisa membuat pingsan. Sesudah celaka berdua, angin dan lampunya juga lebih ringan. Sebelumnya pemain yang berulah mengulang balai 35 kali dalam 560 detik tanpa selesai; sekarang tamat dalam 205 detik dengan satu kali ulang.
- **Lama cerita:** perkiraan 2 jam untuk orang. Rancangan supaya 3 jam ada di `rancangan-tiga-jam.md`, belum dibuat.
- **Hasil uji:** 84 uji hitungan lulus. Gorong-gorong, balai, angkot, dan balon lulus, begitu juga keempat uji pingsannya. fps angkot sendirian 66, 1 persen paling lambat 61. Cerita utuh lulus dalam 1.685 detik tanpa jatuh; sesudahnya cuma balai dan kamera Tempuran yang diubah, dan keduanya diuji lagi. Balon sendirian 67 fps, 1 persen paling lambat 54. Gorong-gorong dan balai belum diukur ulang sendirian sesudah perubahan ini.

## Yang belum terbukti

- **Belum ada catatan Bab 1 versi 0.2.0 ditamatkan manusia.** Target lama 30 menit untuk main cepat dan 1,5 sampai 2 jam untuk main santai belum pernah diukur; target baru cerita utuh tercatat di bawah.
- Suara bahasa Inggris juga baru diperiksa mesin, dan belum didengar penutur aslinya.
- Suara dan musiknya hanya diperiksa mesin (kata, nada, tabrakan bunyi). Enaknya di telinga harus dinilai manusia. Komentar terakhir pemilik game: semuanya terdengar, tetapi jeda antar kata dan nadanya masih kurang.
- Stik Xbox atau PlayStation sungguhan belum dicoba. Yang diuji stik tiruan.
- Belum dicoba di komputer lain, dan belum dengan baterai.

## Perjalanan malam (29 Desember, belum dirilis)

Rangkaian 1 dan 2 dari cerita baru bisa dimainkan tersambung dari "Main Baru", mulai menambal genteng sampai menyeberangi jembatan timbang. Sesudahnya ceritanya berlanjut ke kampung.

- Genteng bocor sampai tangga ambruk: Damar menambal, Kirana turun dari bus dan menyeberangi jembatan gantung, mereka ribut, rumahnya mengecil.
- Loteng, jari di jendela, dan talang: turun ke lembah dengan memiringkan rumah berdua. Kalau Kirana tidak membantu, rumahnya tidak pernah lepas dari dudukan pertama.
- Tempuran, tujuh tahap: akar beringin, mercusuar, batang hanyut, sarang gagak, teratai, roda kincir, jembatan timbang. Kirana memegang lampu dan keran, tapi tangannya cuma cukup untuk satu.
- Pemain otomatis menamatkan Tempuran dalam 177 detik dengan adegannya dilewati, 82 fps di RTX 4060 Laptop, 1 persen paling lambat 57 fps. Yang berulah selesai dalam 529 detik dengan 11 kali jatuh dan 13 kali tercebur. Lama bagi manusia belum diketahui.
- Bug lama yang ikut ketahuan, juga ada di v0.2.1: kartu tutorial sesudah bagian Jembatan tidak pernah muncul. Sudah dibetulkan.

## Arah cerita baru (sebagian besar belum dibuat di game)

- Cerita diarahkan menjadi satu perjalanan tanpa bab yang terlihat pemain. `cerita-lengkap.md` ditulis ulang 29 Desember: lubang waktunya ditutup, ada pertengkaran kedua, dan tiap rahasia punya petunjuk di jalur wajib. Isinya alur penuh, contoh dialog, latar sebelum malam itu, dan jawaban untuk pertanyaan yang pasti muncul. Sepuluh tambahannya sudah disetujui pemilik dan dicatat di `keputusan.md`; `rencana-6-bab.md` memuat geografi, traversal, logika puzzle, pemulihan kegagalan, dan waktu rancangan—bukan daftar bab untuk pemain.
- Damar akan menjelajahi lembah, kampung, gua dan selokan, pasar pesta, terminal, serta lereng. Setiap lokasi punya masalah yang menghalangi perjalanan dan rangkaian tantangan kooperatif yang bertahap serta berbeda.
- Perjalanan perlu terasa natural dan lively: tujuan terlihat lebih awal, perpindahan disebabkan hambatan sebelumnya, dan warga punya kegiatan serta reaksi sendiri.
- Audit alur terakhir menghapus beberapa gerbang yang terasa seperti daftar tugas: rumah tidak lagi menolak bergerak karena barang titipan, air membawa mereka maju ke bawah kampung, dan perjalanan pulang punya alasan serta payoff.
- Draf cerita sekarang memiliki urutan adegan dan contoh dialog kunci, kontrak puzzle (petunjuk, aksi pasangan, gagal, pulih), serta kronologi rancangan 03.15–08.00. Detail ini masih rancangan tertulis, belum hasil prototipe atau uji manusia.
- Audit terakhir mencocokkan `.md` aktif dengan draf tersebut. README, panduan main, checklist, naskah Bab 1, dan arsip tetap menjelaskan build lama; penanda konteksnya dipertahankan agar data lama tidak dibaca sebagai canon cerita baru.
- Kunci patah karena gembok berkarat; rahasia Pak Jago adalah ia merupakan suara rumah dan ikut diam soal amplop Kirana, bukan bahwa ia menyembunyikan kunci. Album menjadi benda keluarga, bukan daftar collectible.
- Sasaran alur utama 3½–4 jam; batas desain lima jam. Ini belum diuji manusia.
- Rilis v0.2.1 berisi Bab 1 lama. Rangkaian 3 sampai 6 ada versi mainnya sejak v0.3.0.

## Berikutnya

1. Dua orang memainkan Bab 1 yang sekarang sampai tamat, terutama kebun dan Oyen yang baru dirancang ulang. Catat durasi, tempat macet, dan bagian yang terasa datar; hasil ini jadi pembanding untuk rancangan baru.
2. Dua orang memainkan Perjalanan malam dari menu judul: apakah miring berdua terasa seru, dan apakah tugasnya terbaca tanpa dijelaskan.
3. Dua orang menjalani `prototipe.sh`: apakah lembah malamnya terasa luas, dan apakah tujuannya terbaca tanpa petunjuk.
4. Selaraskan naskah, alur, dan implementasi dengan `cerita-lengkap.md`, lalu ukur waktu dan keseimbangan dengan pasangan manusia.

Daftar uji versi yang ada masih ada di `checklist-perbaikan.md`.

## Memanjat yang tampak melayang (31 Desember, belum dirilis)

Tangga tali dapur hilang di cerita malam; sekarang tampil. Talinya ditebalkan. Kaki dan tangan Kirana berpegangan di anak tangga yang sebenarnya, di dapur, gudang bawah, dan ruang tangga. Kaki Damar menginjak batu di tebing sarang gagak, menjepit batang di akar beringin, dan menginjak anak tangga kincir malam. Sulur lembah memakai cara yang sama, tetapi belum difoto. `tangga`, `tangga_lantai`, `malam`, `sup`, `kincir`, dan `tempuran` lulus, uji hitungan juga. `tangga` sendirian 69 fps, terendah 58.

Tokoh juga tidak lagi berdiri di luar tepi pijakannya: `KeepFooting` di `RdtCharacters.cpp` menggeser kakinya kembali ke atas benda, kecuali pemain memang berjalan keluar. Di keranjang jemuran ia merosot sampai ke dalam.

`utuh` lulus dua kali: 1.963,7 detik dengan gambar (rata-rata 73 fps, 1 persen paling lambat 51) sebelum `KeepFooting`, dan 1.844,5 detik tanpa gambar sesudahnya. Tidak ada yang jatuh keluar peta. Penarik keranjang dibuat sesudah keduanya dan diuji lewat `tangga` dan `malam`.
