# Cara main

Dicocokkan dengan kode versi 0.2.0. Rancangan awal di `rancangan-rumah-di-tangan.md` memuat beberapa hal yang tidak jadi dibuat, misalnya mengetuk rumah tiga kali untuk minta petunjuk dan mengguling rumah 90 derajat. Kalau berbeda, berkas ini yang berlaku.

## Inti

Layar belah. Kiri Damar di dunia luar, kanan Kirana di dalam rumah yang digendong Damar. Yang dilakukan satu orang langsung terasa di layar yang lain.

| Damar | Akibatnya bagi Kirana |
|---|---|
| Memiringkan rumah | Perabot dan Kirana merosot |
| Melompat | Seisi rumah terlempar ke atas |
| Memutar badan | Cahaya jendela berpindah di gudang |
| Berayun, berlari, jatuh | Rumahnya bergoyang |

| Kirana | Akibatnya bagi Damar |
|---|---|
| Melompat | Tangan Damar merasakannya |
| Mengalirkan air | Air mengucur dari rumah ke kincir |
| Mengarahkan kaca pembesar | Bunga mekar, gagak pergi, di lembah |
| Bergeser di rumah yang menggantung | Lorinya berjalan |
| Mengipasi api | Rumahnya terbang lebih tinggi |

## Sebelas bagian

Kunci di kolom pertama dipakai untuk uji otomatis: `bash uji.sh <kunci>`.

| Kunci | Bagian | Damar | Kirana | Kenapa harus berdua |
|---|---|---|---|---|
| `awal` | Rumah yang Ngambek | Mengangkat rumah, mengangkat pot satu per satu | Belajar pegangan, mencari catatan Nenek | Tempat belajar aturan dasarnya |
| `jembatan` | Lemari Jembatan | Memiringkan rumah sampai lemari menutup lubang | Berpegangan, lalu menyeberang | Lubangnya terlalu lebar untuk dilompati |
| `tangga` | Tangga Ambruk | Melompat, memantul di kasur, mengantar jagung | Melompat bersamaan supaya terlempar, mendorong jagung lewat pintu kucing | Pijakan atasnya hanya sampai kalau lompatannya bareng |
| `kincir` | Kincir Ompong | Menaruh rumah. Memanjat, meluncur, menumpang kayu hanyut, menembak ketapel, mencari 3 baling-baling | Di loteng: memasang kaca pembesar, mengarahkan cahaya, mencari 3 paku kayu | Tidak ada baling-baling yang bisa diambil Damar sendirian |
| `sumber` | Mata Air Kakek | Menyusuri gua, mengunci rem, memutus akar, memutar pintu air | Menjalankan lori dengan berat badannya, menyentak lampu | Rakit di sumur baru bergeser kalau keduanya berat ke sisi yang sama |
| `air` | Keran dan Kincir | Menuang air dapur ke kincir | Mencari gagang keran, membuka keran, naik supaya tidak hanyut | Airnya di dalam, kincirnya di luar |
| `titipan` | Titipan Tetangga | Berjalan ke tiga rumah, memiringkan rumah pas di atas tempatnya, menyeberangi sawah | Mengeluarkan barang lewat papan jemuran, menerbangkan layangan | Barangnya hanya Kirana yang bisa keluarkan, tempatnya hanya Damar yang bisa datangi |
| `sup` | Sup Wangi | Memutar badan untuk memindahkan cahaya, memukul kentongan sesuai lagu, menangkap daun dengan cerobong, mengaduk | Melayang dengan payung, menyebutkan warna lagu jamur, menangkap daun, mengipasi api | Lagunya hanya terdengar dan terlihat oleh Kirana, kentongannya hanya ada di tempat Damar |
| `balon` | Balon Kompor | Berayun lewat 18 cincin, melempar jeruk ke 6 gagak | Mengipasi api, menutup jendela | Tinggi dari api, arah dari ayunan |
| `kecil` | Kecil Hati | Ayunan, sumur, sepeda, menuntun ayam | Empat kancing di ruang raksasa | Tiap mainan di kebun menggerakkan benda di ruang raksasa |
| `bos` | Raja Kardus | Bertahan, mengelus, menghindar, memiringkan bola benang, menuntun Oyen | Menghindari cakar, mengelitik, menendang bola benang, memainkan lagu | Satu orang membuka jalan, yang lain bertindak |

Bos punya tiga babak: cakar, terkam, lalu pulang mengikuti lagu. Babak satu dan dua masing-masing butuh empat kali berhasil. Oyen paling besar 3,4 kali ukuran biasanya. Ia memancing dulu sebelum benar-benar lengah.

## Petunjuk dan pengarah

- Tulisan tugas menyebut tujuan, bukan caranya.
- Tokohnya berkomentar tentang yang terlihat ("Kok nggak muter?"), bukan menyuruh.
- Barang penting punya beberapa tempat yang masuk akal untuk digeledah. Tempat yang salah berisi lelucon atau kenangan. Datanya di `RdtStorySearch.cpp`.
- `H` memanggil Pak Jago. Tanya pertama memberi arah, tanya kedua memberi cara dan panah.
- Panah tanpa diminta hanya muncul untuk pindah ke tempat baru.
- Pemain yang menyimpang ditegur Pak Jago, dan batas dunianya selalu benda: pagar, sungai, semak.
- Kartu tutorial menerangkan gunanya tombol waktu pertama kali dibutuhkan. Isinya di `RdtLessons.cpp`.

## Gagal

Gagal tidak pernah mengulang lebih dari beberapa detik. Tokohnya jatuh atau penyok sekitar dua detik dengan bintang berputar, lalu kembali ke pijakan terakhir. Damar yang jatuh ke sungai hanyut, berenang gaya anjing, dan dilempar ikan mas raksasa ke darat.

## Foto berdua

`F` membuka foto kalau suasananya tenang. Kirana melompat dari pinggir rumah dan Damar harus menangkapnya di telapak tangan. Sesudah itu ada empat ronde: gaya sama, gaya berbeda, tukar gaya, dan lompat bareng. Makin kompak, makin besar Kirana di fotonya. Hasilnya di `Saved/Foto`.

## Tombol

Tabelnya ada di `README.md`, dan sumbernya `RdtBind.cpp`. Semua tombol bisa diganti per pemain. Bisa satu papan ketik berdua, dua stik, atau campuran.

## Aturan merancang tantangan baru

1. **Dua kunci.** Tidak bisa selesai oleh satu orang. Buat uji "satu pemain saja" yang harus gagal.
2. **Tidak bisa ditunggu.** Buat uji "diam saja" yang harus gagal. Rakit di sumur dulu naik sendiri, dan itu dianggap celah.
3. **Satu detik.** Akibatnya terlihat di layar pasangan dalam satu detik.
4. **Bersebab.** Tantangannya lahir dari akibat kejadian sebelumnya.
5. **Barang wajar.** Pijakan adalah barang yang memang ada di situ. Kalau ada yang bergerak, penyebabnya ulah pasangan.
6. **Jaraknya jelas.** Lompatan nyaman sekitar 60 sampai 80 persen jangkauan. Tidak boleh ada jarak yang meragukan.
7. **Porsi sama.** Kerepotan kedua pemain antara 0,6 dan 1,6. Diukur di baris `RDT_SIBUK` pada log uji.
8. **Keduanya punya tempat.** "Kalau aku memegang tokoh ini, apa yang bisa kujelajahi sekarang?"
