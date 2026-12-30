# Gendong Rumah: Checklist Uji Versi 0.2.0

Dibuat 25 Desember 2026, diperbarui 26 Desember 2026. Isinya membandingkan game kita dengan *It Takes Two*, lalu memecahnya jadi hal yang bisa dicentang.

Checklist ini mencatat keadaan dan pengujian game versi 0.2.0. Ia bukan peta cerita baru; arah cerita utuh ada di `cerita-lengkap.md` dan `rencana-6-bab.md`.

- `[x]` sudah jadi dan sudah lolos uji otomatis
- `[ ]` belum
- **Kamu** berarti cuma manusia yang bisa menilai: main, dengar, atau memutuskan

## Cara pakai

1. Mulai dari bagian **Giliranmu**. Lima yang pertama paling menentukan.
2. Main berdua, bukan sendirian. Jangan jelaskan apa-apa ke temanmu, cukup catat di mana dia bingung.
3. Catat tiga hal saja: menit ke berapa, sedang ngapain, apa yang bikin bingung atau bosan.

## Gambaran It Takes Two dan posisi kita

| Yang bikin It Takes Two enak | Di game kita | Keadaan |
|---|---|---|
| Wajib berdua, kemampuannya saling melengkapi | Damar di luar menggerakkan rumah, Kirana di dalam menerima akibatnya | Sudah |
| Tiap bab punya mainan baru, cepat berganti sebelum bosan | Bab 1: miring, lempar bareng, kincir, gua dengan rakit, air, layangan, sup, balon, raksasa, bos | Sudah untuk Bab 1 |
| Mekanik menyatu dengan ceritanya | Rumah ikut hati mereka: bertengkar menciut, akur melebar | Sudah |
| Jatuh tidak menyakitkan, cepat balik | Animasi celaka, teman bisa mempercepat pulih | Sudah |
| Kamera enak diputar di mana saja | Kamera tidak pernah keluar dari ruangan, dan tokoh menipis kalau kameranya mepet | Sudah |
| Tombol bisa diatur | Tiap pemain bisa ganti tombolnya sendiri | Sudah |
| Bos di tiap bab | Oyen, tiga babak dengan gerakan tipuan | Sudah |
| Musik menjembatani dua sisi layar, suara tiap sisi dipisah | Musik ikut bagian cerita, suara Damar di kiri dan Kirana di kanan | Sudah, belum didengar telinga manusia |
| Minigame adu iseng yang tidak wajib (ada 25) | Baru photobooth dan mainan kecil | Kurang |
| Satu bab 1,5 sampai 4 jam | Pemain otomatis yang tahu semua jawaban butuh 16 sampai 19 menit | Perlu diukur dengan manusia |

Yang justru dikeluhkan orang dari *It Takes Two*, jadi jangan ditiru:

- Tokohnya terlalu egois di jam-jam awal. Punya kita: mereka saling ejek, tapi dari awal kelihatan masih sayang.
- Tokoh penengahnya cerewet dan mengganggu. Punya kita: Pak Jago cuma nongol saat bicara atau ditanya.
- Teman terus disuruh cepat, jadi tidak sempat lihat-lihat. Punya kita: pengingat baru keluar kalau pemain benar-benar diam.

## Semua permintaanmu, satu per satu

Diperiksa ulang dari pesan pertama. **Jadi** = ada di game dan lolos uji otomatis. **Sebagian** = ada, tapi masih ada yang kurang, dan kurangnya ditulis. **Belum** = belum ada.

### Ide, cerita, dan tujuan

| Yang kamu minta | Keadaan | Di mana lihatnya, atau apa yang kurang |
|---|---|---|
| Mirip *It Takes Two* tapi beda, wajib berdua, tidak pusing | Jadi | Damar menggendong rumah, Kirana di dalamnya |
| Alur cerita tidak maksa dari awal | Jadi, tunggu nilaimu | Ditulis ulang. Kirana pulang sebagai kejutan, Damar menyembunyikan papan DIJUAL, tiap teriakan bikin rumahnya ciut, kuncinya patah, kunci cadangan harus diambil berdua |
| Tiap tantangan punya sebab, tidak tiba-tiba | Jadi, tunggu nilaimu | Tiap bagian lahir dari akibat bagian sebelumnya. Tabel sebabnya di `rancangan-rumah-di-tangan.md` bagian Bab 1. Daftar Nenek berisi empat pesan mengikat semuanya |
| Barang penting harus dicari dulu, jangan langsung ketemu | Jadi, tunggu nilaimu | Ada beberapa tempat yang masuk akal untuk digeledah di tiap pencarian. Panah tidak menunjuk barang yang dicari, kecuali pemain bertanya dua kali |
| Pemain memecahkan teka-teki sendiri, tanpa bocoran | Jadi, tunggu nilaimu | Tulisan tugas cuma menyebut tujuan. Sekitar 60 kalimat yang membocorkan cara diganti jadi pengamatan. Pak Jago diam sampai ditanya |
| Ngobrol sama Pak Jago: siapa dia, kenapa bisa begini | Jadi, tunggu nilaimu | Delapan obrolan di sela permainan, dari Intip sampai Kecil Hati |
| Plot twist di Bab 1 | Jadi, tunggu nilaimu | Empat kejutan, tiap kejutan punya petunjuk sebelumnya. Tabelnya di `rancangan-rumah-di-tangan.md` bagian 3.5 |
| Cahaya di layar Damar tidak aneh | Jadi, tunggu nilaimu | Tiga sebab: lampu loteng melayang di udara sehingga rumputnya menyala, dua lembar air bertumpuk, dan lentera gua terlalu kuat sampai badan Damar kuning rata |
| Pemain tidak dipindah paksa saat tidak terjepit | Jadi | Mendorong satu dinding sambil sedikit goyang dulu terhitung terjepit. Sekarang gerak nyata badannya yang diukur |
| Rencana 6 bab, 30 menit per bab | Jadi | `rencana-6-bab.md`. Enam kata yang hilang, satu tiap bab. Bab 1 kata TOLONG |
| Pindah tempat natural, ada alasannya | Jadi | Tempatnya pernah kelihatan, ada yang kurang, tokohnya yang menyimpulkan, baru berangkat |
| Ada masalah dan tujuan, terasa harus kerja sama | Jadi | Kirana terkurung, kuncinya di pohon baikan, pembelinya datang besok pagi |
| Tujuan akhir game dan tujuan Bab 1 jelas | Jadi | Kartu setelah pembuka, dan selalu ada di menu jeda |
| Alasan rumah mengecil dan Kirana tambah kecil | Jadi | Rumah menciut tiap mereka bertengkar. Kirana mengecil saat dia merasa kecil hati |
| Tiap misi punya alasan, bukan tiba-tiba disuruh | Jadi | Salah satu tokoh punya ide dulu, baru petunjuknya keluar |
| Tiap tokoh punya alur sendiri | Sebagian | Damar, Kirana, Nenek, Pak Jago, dan Oyen punya. Lanjutannya baru ada di bab berikut |
| Karakter penengah yang memberi petunjuk | Jadi | Pak Jago, hanya kalau dipanggil dengan tombol tanya |
| Nama game yang gampang diingat | Jadi | *Gendong Rumah*, dulu *Luar Dalam* |
| Bahasa sehari-hari | Jadi | 842 kalimat diperiksa otomatis |
| Opening, cutscene, dan menu awal | Jadi | Pembuka, adegan di tiap pergantian bagian, menu |
| Banyak bab, tiap bab beda mainan dan suasana | Sebagian | Baru Bab 1. Rencana bab lain ada di dokumen rancangan |

### Tokoh, tempat, dan tampilan

| Yang kamu minta | Keadaan | Di mana lihatnya, atau apa yang kurang |
|---|---|---|
| Tidak kelihatan buatan Blender mentah | Jadi | Tekstur kain, kayu, cat, dan cahaya sore |
| Isi rumah tidak kosong | Jadi | Ruang tamu, dapur, loteng, gudang, ruang raksasa |
| Karakter unik, lucu, gampang diingat | Jadi | Kirana berhelm panci, Damar kempes rambutnya |
| Rambut Damar tidak menembus rumah | Jadi | Rambutnya tertekan rumah, tegak lagi kalau rumahnya ditaruh |
| Kotak dialog dan huruf khas game, tidak kebesaran | Jadi | Kain perca untuk Kirana, batik untuk Damar, hijau untuk Pak Jago |
| Dialog yang sama cukup satu kotak di tengah | Jadi | Satu kotak di tengah bawah untuk semua obrolan |
| Pak Jago enak dilihat dan kelihatan oleh dua pemain | Jadi | Bentuk baru dari kaleng bercat. Muncul di samping Damar dan Kirana sekaligus, dan tidak langsung hilang |
| Muka tokoh ikut perasaannya | Jadi | Senang, kaget, marah, sedih, di dunia dan di kotak dialog |
| Tidak ada badan yang saling menembus | Sebagian | Lengan dijauhkan dari badan, termasuk di menu. Masih ada sentuhan sekejap di bagian Sup dan Kecil Hati, di bawah 1 detik |
| Damar punya tempat jelajah sendiri | Jadi | Lembah, gua mata air, kampung dan sawah, langit, kebun |
| Sekitar rumah Nenek tidak sepi, jelas lokasinya | Jadi | Kampung Lereng Jingga: gapura, pos ronda, warung, belasan rumah, sawah, orang main layangan |
| Area barunya bukan pajangan | Jadi | Bagian Titipan Tetangga dimainkan di sana, dan ceritanya terbuka di sana |
| Ruang Kirana diperluas | Jadi | Ruang tangga, loteng, gudang, dan ruang raksasa saat dia mungil |
| Foto berdua, tidak dipaksakan | Jadi | Mini game: Kirana lompat dari pinggir rumah dan Damar menangkapnya di telapak tangan, lalu empat ronde gaya yang harus kompak. Makin kompak, Kirana makin besar di fotonya |
| Layar tidak terpotong, pas di semua ukuran | Jadi | Jendela menyesuaikan layar. Diuji di beberapa ukuran, belum di laptop lain |
| Tampilan awal tidak keramaian | Jadi | Satu hal tampil dalam satu waktu |
| Bukit pohon oranye tidak sepi dan jelas gunanya | Jadi | Pohon baikan dan jalan berlampion |
| Tempat tidak tiba-tiba muncul atau hilang | Jadi | Pintu dan jalannya sudah kelihatan dari awal, terbukanya diceritakan |
| Rumah dan benda tidak bolong saat kamera diputar | Jadi | Difoto dari 8 arah di 6 titik tiap tempat, termasuk semua pojok |

### Cara main

| Yang kamu minta | Keadaan | Di mana lihatnya, atau apa yang kurang |
|---|---|---|
| Bab 1 minimal 30 menit | Sebagian | Pemain otomatis yang tahu semua jawaban butuh 16 sampai 19 menit. Manusia pasti lebih lama, tapi **belum pernah diukur** |
| Target akhir 1,5 sampai 2 jam per bab | Belum | Perlu isi tambahan setelah hasil main berdua |
| Bos di tiap bab | Jadi | Oyen, tiga babak |
| Oyen mengancam, Damar benar-benar takut | Jadi, tunggu nilaimu | Oyen tumbuh sampai lebih dari tiga kali lipat saat marah dan menciut tiap ditenangkan. Ia berdiri mengguncang rumah di kepala Damar, meraung, dan menerkam. Damar punya muka takut sendiri: mata membelalak, gemetar, jantungnya terdengar |
| Lebih menantang | Jadi | Tali 2 kali, jamur 4 nada, balon tiga babak di atas kampung, bos dengan gerakan tipuan |
| Tidak bisa melompati alur | Jadi | 29 cara menerobos dicoba, 0 lolos |
| Pemain diarahkan, tidak tersesat | Jadi | Panah waktu pindah tempat, teguran Pak Jago, pagar yang masuk akal |
| Stik PS dan Xbox | Sebagian | Jalan di stik tiruan. **Stik sungguhan belum dicoba** |
| Tombol masuk akal, seperti game lain | Jadi | Damar: panah, Enter, P, Shift kanan. Kirana: WASD, Spasi, E, Shift kiri. Stik: A/silang lompat, Y/segitiga pakai |
| Ganti tombol, per pemain | Jadi | Ada di menu awal, menu jeda, dan Pengaturan. Dulu tidak bisa karena game yang terpasang versi lama |
| Pilih siapa pegang apa | Jadi | Kartu "Siapa pegang apa?" sebelum mulai, bisa ditukar |
| Damar dan Kirana sama repotnya | Jadi | Diukur dari tombol yang ditekan. Bos dulu 2,5 banding 1, sekarang 1,3 banding 1. Bagian lain ada yang gantian lebih repot |
| Parkour natural, pakai mekanik | Jadi | Lompat bareng supaya Kirana terlempar, ditarik layangan, rakit yang ikut berat badan. Semua dari barang wajar |
| Tidak nyangkut di luar alur | Jadi | Sela batu di lembah ditutup, pemain yang terjepit dilepas otomatis, dan ada "Aku nyangkut" di menu jeda |
| Ringan dan responsif | Jadi | 69 sampai 79 fps di laptopmu, 1920x1080, saat paling lambat pun masih 62. Belum diukur dengan baterai |

### Animasi, fisika, dan suara

| Yang kamu minta | Keadaan | Di mana lihatnya, atau apa yang kurang |
|---|---|---|
| Animasi mati dan jedanya cukup lama | Jadi | Jatuh, penyok, bintang berputar sekitar 2 detik, baru tirainya menutup |
| Gerak tokoh tidak kaku | Jadi | Langkah, lompat, mendarat, dorong, pegang, duduk, panik, dan gerak iseng saat diam |
| Kaki pas di tanah miring dan tangga | Jadi | Telapak mengikuti tinggi pijakan |
| Fisika dan matematika diperhatikan | Jadi | Rumus pegas yang sama hasilnya di semua fps |
| Efek suara | Jadi | Lebih dari 200 bunyi, dibuat sendiri |
| Suara khas tiap tokoh | Jadi | Tujuh suara berbeda: Damar, Kirana, Pak Jago, Nenek dan Kakek, Bu Minah, Pak Darto, Ucup |
| Voice over | Jadi, perlu didengar | 980 kalimat dibuat ulang dengan VoxCPM2, jauh lebih mirip manusia daripada suara lama. Tetap suara buatan mesin. Katanya diperiksa otomatis, tetapi **enaknya di telinga hanya kamu yang bisa menilai** |
| Suasana hidup | Jadi | Suara tiap tempat, angin, burung, musik per bagian. **Belum didengar telinga manusia** |

### Dari permainanmu, 27 sampai 29 Desember

Belum masuk rilis. Rilis terbaru masih v0.2.1.

| Yang kamu temukan | Keadaan | Yang diubah |
|---|---|---|
| Disuruh memutar sup ke kiri, stiknya malah kebalikan | Jadi, tunggu stikmu | Stiknya langsung menggerakkan sendok. Arah pertama bebas, dan sesudah itu yang diminta selalu kebalikan dari putaranmu sendiri |
| Mekanik Damar di kebun tidak masuk akal | Jadi, tunggu nilaimu | Rumahnya yang duduk di mainan. Damar mendorong ayunan, menggowes sepeda, dan memutar engkol sumur, dan tiap geraknya menggerakkan benda di ruang raksasa |
| Bos cuma menyerang Kirana, Damar diam | Jadi, tunggu nilaimu | Empat babak yang membuat keduanya bekerja bersamaan. Kerepotan Kirana dibanding Damar dulu 1,83, sekarang 0,96 |
| Dikejar kucing terasa seperti jalan santai | Jadi, tunggu nilaimu | Pintu kebunnya digembok. Damar berlari dan menghindari sabetan sementara Kirana mencari kunci dan melempari Oyen dengan panci. Kameranya mundur, dan bekas cakar muncul di layar |
| Air masih ada di tempat Kirana sesudah dituang | Jadi | Airnya surut sampai habis |
| Kasur bisa dipantul terus, dan tidak kelihatan seperti kasur | Jadi | Penyebabnya muka kasurnya terbalik, jadi dari luar tampak seperti kotak kosong. Sekarang kasur lurik berkancing yang tebal di atas dipan. Pantulannya mengecil sendiri kalau tidak ditolak tepat waktu |
| Kotak obrolan kadang terpisah | Jadi | Satu kotak di tengah untuk seluruh jendela |
| Suara dialog kurang terdengar dan tidak rata | Jadi, tunggu telingamu | Semua ucapan disamakan di sekitar -18 dB, dari tengah |
| Alur terasa tiba-tiba, dan dialognya masih ada yang tidak terdengar | Jadi, tunggu telingamu | Celetukan kecil dulu menghapus sisa percakapan di belakangnya, jadi pemain yang cepat tidak pernah mendengar alasannya. Percakapan cerita sekarang disambung lagi sesudah disela, dan dua teriakan tidak saling memotong. Di rekaman kebun, ucapan yang terpotong turun dari 5 menjadi 0 dan yang bertumpuk dari 7 menjadi 0 |
| Kamera Kirana berputar sendiri waktu klik kiri | Jadi | Klik dua kali di menu ganti tombol dulu terekam sebagai tombol baru. Pengaturan yang telanjur salah dibetulkan sendiri |
| Main sembarangan supaya bug-nya ketahuan | Jadi | Pemain otomatis yang berulah (`_iseng`) dijalankan di semua bagian. Yang ketemu dan sudah dibetulkan: tripod Damar menarik Kirana ke mode foto tanpa ditanya, yang jatuh ke lantai gudang harus memutar lewat dapur, dan mobil rel butuh setengah menit untuk kembali kalau Kirana jatuh |
| Bisa pilih bahasa Inggris, suaranya juga | Jadi, tunggu telingamu | Pilihannya di menu judul dan di Pengaturan, bagian Suara. Semua dialog, tugas, tutorial, menu, dan 1.024 suara tokoh berganti. Papan bertulisan di dunia permainan tetap Indonesia |
| (Ketemu waktu uji) Oyen macet di antara bedeng, bosnya tidak bisa selesai | Jadi | Oyen sekarang memutari bedeng. Dari 56.160 posisi yang dicoba, tidak ada yang macet |
| (Ketemu waktu uji) Obrolan soal cangkul Nenek tidak pernah terdengar | Jadi | Itu petunjuk kejutan ceritanya. Sekarang terucap walaupun Damar melompat waktu lewat atau adegannya dilewati |
| (Ketemu waktu uji) Damar bisa melompat keluar kebun di tengah bos, lalu bosnya berhenti | Jadi | Ia memanjat pot di samping pintu yang terkunci. Sekarang tertutup, dan 15 cara keluar dicoba tanpa ada yang lolos |
| (Ketemu waktu uji) Tiang menutupi Damar waktu mengobrol di kampung | Jadi | Gapura, pos ronda, dan tiang listrik jadi tembus pandang kalau menghalangi, dan badan Damar tidak lagi terpotong tepi layar |
| Model 3D masih jelek | Sebagian | Kasur dibuat ulang, dan ayunan, sepeda, serta sumur diperbaiki. Sembilan model yang bolong ditambal, antara lain caping warga dan batang hanyut. Bentuk dan bahan model lainnya belum disentuh |

## Giliranmu

- [ ] **Main Bab 1 sampai tamat berdua.** Catat lama mainnya. Target minimal 30 menit.
- [ ] **Dengarkan suaranya pakai headset.** Musik terlalu keras atau pelan? Burungnya mengganggu? Ada bunyi yang bikin kesal kalau diulang?
- [ ] **Tonton pembukanya.** Setelah selesai, tanya temanmu: "Mereka mau ke mana dan buat apa?" Kalau jawabnya "ke pohon baikan, biar rumahnya tidak dijual", ceritanya sudah jelas.
- [ ] **Coba dengan stik PS atau Xbox sungguhan.** Yang diuji baru stik tiruan.
- [ ] **Putuskan suara tokoh:** cukup dengan suara mesin yang sekarang, rekam sendiri (naskahnya sudah siap di `RumahDiTangan/Tools/rekaman`), atau unduh model suara Indonesia yang lebih alami.
- [ ] Coba saat laptop tidak dicolok listrik, lalu lihat apakah masih lancar.
- [ ] Coba di layar atau laptop lain kalau ada.
- [ ] Tandai teka-teki yang terlalu gampang dan yang bikin frustrasi. Satu angka 1 sampai 5 untuk tiap bagian sudah cukup.

## Suara dan suasana

- [x] Suara latar sendiri untuk tiap tempat: halaman, lembah, sungai, langit, ruangan, loteng, gudang, ruang raksasa
- [x] Bunyi kecil dengan jeda acak: burung, tekukur, kodok, lebah, bambu, tetes air, cicit
- [x] Enam lagu, satu untuk tiap bagian, dan musiknya kadang diam supaya tidak bosan
- [x] Alam diam saat rumah marah dan saat bos
- [x] Angin lewat: terdengar, dan daun, kupu-kupu, serta lampionnya ikut bergerak
- [x] Suara panci mendidih dan balon terbang tidak lagi mati setelah 3 sampai 4 detik
- [x] Suara langkah yang beda untuk tiap lantai: papan, karpet, tanah, rumput, batu, ubin, air
- [x] Gema di loteng dan gudang
- [x] Sentuhan musik yang menandai teka-teki terpecahkan, dengan nada yang cocok dengan lagunya

## Tampilan awal

- [x] Nama tokoh tampil sendirian dulu, sebentar
- [x] Tujuan bab cuma satu kalimat, dan menunggu obrolannya selesai
- [x] Petunjuk, panah, dan pengingat menunggu giliran, tidak keluar bersamaan
- [x] Baris tombol hanya berisi yang berguna sekarang, lalu hilang sendiri dan balik kalau pemain diam lama
- [x] Menu awal: pilihan yang belum bisa dipakai tidak ditampilkan, pita stik hanya muncul kalau ada stik
- [ ] **Kamu:** cek apakah pemain baru masih tahu harus menekan apa tanpa bertanya

## Bukit pohon oranye

- [x] Punya nama dan arti: **pohon baikan**, tempat Kakek dan Nenek menyalakan lampion tiap habis bertengkar
- [x] Tujuannya jelas: di sebelahnya ada tanah untuk rumah Nenek, di sana dia tidak bisa dijual
- [x] Jadi penanda kemajuan: tiap bab menyalakan dua lampion di jalan bukit, dari bawah ke atas
- [x] Tidak sepi lagi: lampion, umbul-umbul, bangku Kakek, pagar, bunga, daun jatuh, burung
- [ ] Saat bab lain jadi, bukitnya bisa didatangi

## Gerak dan fisika

- [x] Rambut, lengan baju, badan membal, lampu gantung, dan penunjuk angin dihitung dengan rumus pegas, hasilnya sama di 10 sampai 240 fps
- [x] Gerakan yang mengejar sesuatu sama cepat di semua fps
- [x] Daun jatuh punya hambatan udara, lampion berayun sesuai panjang talinya
- [x] Kaki menyesuaikan diri di tanah miring dan tangga
- [x] Kirana menunduk di atap loteng yang rendah
- [x] Naik dan turun tangga tidak lagi tersentak
- [x] Celaka punya empat animasi: jatuh ke lubang, hanyut di sungai, gepeng diinjak kucing, dan pusing
- [ ] Ekspresi wajah lebih banyak saat bermain, bukan cuma saat bicara

## Bug

- [x] Tidak bisa lagi melompati lemari atau masuk tempat baru sebelum waktunya
- [x] Bot menekan tombol sembarangan 45 detik, lalu bagiannya tetap bisa diselesaikan
- [x] Bab 1 tamat dari awal sampai akhir oleh pemain otomatis tanpa jatuh
- [x] Dinding, atap, dan gudang tidak bolong dari sudut mana pun
- [x] Celah di antara papan dinding tidak lagi tembus ke langit
- [x] Pohon, semak, dan tanaman gantung menipis kalau menutupi kamera
- [x] Tidak ada tempat yang menjebak: 97 titik rawan di enam bagian dicoba, tidak ada yang menahan pemain
- [x] Lembah: lompatannya tidak lagi buta, tebingnya tidak bolong, dan cahaya guanya tidak lagi berupa kerucut cokelat bertepi tajam
- [x] Gembok loteng tidak lagi tergeletak setinggi 2 meter di halaman
- [x] Damar tidak lagi terlempar jauh saat jatuh di sawah
- [x] Pintu kebun dan papan gapura kampung menipis kalau menutupi kamera
- [x] Pohon tidak lagi gundul sekejap saat permainan dimulai
- [x] Air dari talang tetap kena kincir walau kameranya sedang serong
- [x] Semua tulisan di benda terbaca benar: catatan kunci Nenek, surat Bu Minah, papan jaga, rak titipan, dan kardus pindahan
- [x] Potongan muka lain tidak lagi mengintip di tepi potret tokoh, dan semua nama tombol punya hurufnya
- [x] Cakar Oyen tidak lagi menginjak lubang kosong
- [x] Nama tombol di tulisan tugas bos tidak lagi tampil mentah sebagai "Jalan" berkotak
- [x] Oyen tidak lagi berjalan menembus Damar sesudah menerkam
- [x] Lingkaran bahaya berwarna merah, tidak lagi sama dengan penanda "ke sini" yang kuning
- [x] Damar tidak lagi terlempar ke luar peta sesudah keluar dari sumur. Kalau ada yang tetap lolos ke luar pagar, ia langsung dikembalikan
- [x] Balok di sumur tidak lagi patah sendiri. Diam saja atau bekerja sendirian tidak pernah sampai ke atas
- [x] Baling-baling di pulau tidak bisa lagi diambil Damar tanpa cahaya Kirana
- [x] Tepi 95 model memakai bahan yang salah (tepi kayu ikut bercat putih). Akibatnya garis gerbang melayang di udara saat gerbangnya menipis. Semua tepi sekarang memakai bahan sisi di sebelahnya
- [x] Bunga di pulau tengah kolam kadang tidak mekar walau disinari, jadi bilah ketiga tidak bisa diambil. Cahayanya lewat di atas batu lalu jatuh jauh di belakang. Sekarang cahaya yang mengenai kelopak dihitung mengenai bunganya
- [x] Daun pintu lembah menipis kalau menutupi Damar
- [x] Semak halaman menipis lebih awal, karena kamera Damar bisa masuk ke dalamnya waktu ia berputar
- [x] Pak Jago dan Mbok Jum dikenalkan dengan adegan dan kartu nama sebelum mereka dibutuhkan
- [x] Damar yang jatuh ke sungai tidak lagi kaku di layar Kirana: hanyut terombang-ambing, berenang gaya anjing, lalu dilempar ikan mas raksasa kembali ke darat
- [x] Kepala dan rambut Damar tidak lagi masuk ke rumah yang dibawanya. Dulu sampai 13 cm saat mengintip, dan di layar Kirana itu tampak 20 kali lebih besar. Sekarang rumahnya digeser ke depan muka dulu baru turun, dan kepalanya tegak seperti orang menyunggi bakul
- [x] Suara semua tokoh: huruf e dibaca benar (banget, bareng, lempar), bicaranya tidak terburu-buru, mulutnya bergerak menurut suaranya, dan musiknya mengecil saat ada yang bicara
- [x] Kirana sekarang punya tangan. Dulu lengan sweternya kosong, jadi semua yang ia "pegang" cuma melayang di dekat kain. Lengannya tersingsing sendiri saat memegang sesuatu
- [x] Jari menekuk sampai menyentuh bendanya, telapak menghadap ke benda, dan jempol mengunci. Berlaku untuk semua benda yang dipegang kedua tokoh
- [x] Damar meluncur di tali lembah memakai gagang katrol yang ia ambil dari tiangnya. Dulu tangannya kosong dan tidak sampai ke tali
- [x] Ketapel punya karet yang benar-benar melar mengikuti tangan
- [x] Tetangga heran melihat rumah sekecil itu, mengintip ke jendela, mengobrol dengan Damar dan Kirana, dan punya urusan sendiri
- [x] Jendela di adegan dalam rumah berisi pemandangan luar. Dulu kosong, jadi muka raksasa tetangga tidak pernah kelihatan
- [x] Papan "HARI ..." di dasar sumur dibuang karena tidak ada alasannya di cerita
- [x] Bunyi tidak lagi bertabrakan. Paling banyak 8 bunyi sekaligus (dulu 20), dan semuanya mengecil saat ada yang bicara
- [x] Tutorial menjelaskan sejak awal lewat kartu pendek: apa, kenapa, dan tombolnya. Hilang sendiri begitu dilakukan
- [x] Damar tidak lagi berdiri di atap rumah kecilnya sendiri
- [x] Waktu meluncur di tali, gagangnya ada di atas depan muka Damar. Dulu di belakang kepala, jadi tangannya tampak aneh
- [x] Ketapel ditarik ke pipi, bukan ke depan perut
- [x] Damar duduk di atas sadel dan papan ayunan, kakinya sampai ke pedal, dan sikunya tidak lagi terangkat seperti sayap
- [x] Engkol sumur setinggi dada, tidak lagi berputar di depan muka
- [x] Tiang ayunan tidak lagi menutupi Damar
- [x] Lutut Damar tidak lagi menembus celana saat berjalan
- [x] Bab 2 sampai 6 di album dicap "Bersambung" dan tidak bisa dibuka (sejak 30 Desember albumnya dibuang)
- [ ] **Kamu:** dengarkan suara Damar, Kirana, dan Pak Jago. Kalau tetap terasa sintetis, rekam sendiri (lihat "Merekam suara tokoh" di panduan)
- [ ] **Kamu:** sengaja coba merusak gamenya selama 10 menit, foto layarnya kalau ada yang aneh

Ditemukan dari menonton rekaman seluruh bagian (27 Desember 2026):

- [x] Dialog di pertarungan Oyen tertutup bunyi lain. Musik adegan, detak jantung, langkah Oyen, dan ekor bunyi yang panjang sekarang mundur begitu ada yang bicara. Di bagian bos, ucapan yang kalah keras turun dari dua belas menjadi nol
- [x] Bu Minah tertutup terpal warungnya sendiri waktu diajak ngobrol. Kameranya sekarang memilih sudut yang melihat dahi dan dagunya, lalu menoleh supaya Damar dan lawan bicaranya sama-sama masuk layar
- [x] Waktu ngobrol dengan warga, orangnya sering di luar layar atau tertutup badan Damar. Sekarang pandangan bergeser pelan ke atas bahu selama Damar diam, dan berhenti begitu pemain melihat sendiri
- [x] Pagar, tiang ayunan, dan sumur menutupi Damar saat melawan Oyen. Sekarang menipis kalau tepat di depan kamera
- [x] Waktu pohon jeruk menipis, jeruknya tertinggal melayang. Sekarang ikut menipis
- [x] Daun gugur yang lewat tepat di depan kamera tampak sebesar kepala. Sekarang mengecil sebelum sampai
- [x] Oyen membesar persis di balik punggung Damar, jadi pemain tidak melihatnya
- [x] Suara Kirana kembali ke suara bocilnya yang lama, tetapi kalimat yang katanya tertelan, patah-patah, atau datar direkam ulang dan dipilih yang terbaik. Jeda di tanda baca dan di tengah frasa semua tokoh ikut dirapikan. Diukur komputer, **belum didengar telinga manusia**
- [x] Damar bisa terjebak selamanya di lumpur sawah: kalau nyemplung di bibir pematang sambil menahan maju, tarikan Kirana selalu gagal. Sekarang selalu sampai
- [x] Kamera Damar masuk ke dalam pos ronda dan warung, layarnya tertutup balok
- [x] Hitungan cincin wangi bisa tertulis "12/9"
- [x] Bilah gambang berkedip putih menyilaukan, bahkan sesudah Oyen tidur

## Permintaan 30 Desember 2026, sore

- [x] Tidak ada lagi "Bersambung": album dan daftar bab yang belum jadi dibuang, bagian lama dan baru dijalani sebagai satu cerita
- [x] Waktu dan cuaca berubah pelan dari jam tiga pagi sampai jam delapan, termasuk hujan yang turun lalu reda
- [x] Adegan yang membahayakan: Kirana bisa tenggelam di Tangga Air dan gorong-gorong
- [x] Bangkit 30 detik, dipercepat dengan menekan tombol. Dua-duanya celaka berarti bagian itu diulang dari awal
- [x] Gagal meninggalkan bekas di rumah, badan, dan obrolan
- [x] Pinggir jalan Damar diisi tumbuhan, batu, dan hewan kecil yang bereaksi
- [x] Damar dan Kirana bisa saling menyapa, warga dan hewan di dekatnya ikut menanggapi
- [x] Damar dan Kirana dihaluskan: kain berserat, kulit berpori, rambut per helai, napas, dan tumpuan kaki
- [ ] **Kamu:** apakah 30 detik terasa pas atau terlalu lama kalau main berdua
- [ ] **Kamu:** apakah perubahan langitnya terasa waktu dimainkan dari awal sampai tamat

## Isi yang masih kurang dibanding It Takes Two

- [ ] Dua atau tiga minigame adu iseng di halaman, misalnya suit batu gunting kertas yang kalah gepeng, balap tutup panci, atau adu lempar jeruk
- [x] 16 barang kenangan yang dikomentari kalau didekati, di semua tempat
- [ ] Jalan memutar berisi kejutan untuk pemain yang suka menjelajah
- [ ] Percakapan pendek yang berubah kalau pemain mencoba hal konyol

## Tampilan menu dan tombol

- [x] Ganti tombol untuk Damar atau Kirana, keyboard dan stik terpisah
- [x] Kalau tombolnya bentrok, tombol lamanya bertukar, jadi tidak ada aksi yang kehilangan tombol
- [x] Semua petunjuk di layar ikut berubah sesuai tombol barunya
- [x] Ada tombol kembali ke bawaan
- [x] Layar judul memakai rumahnya sendiri: Kirana di jendela yang terbuka, Damar di halaman, dan keduanya bergantian menengok, ngambek, dan bergaya
- [x] Pengaturan dan Ganti tombol berlatar ruang tamu, ditemani Kirana
- [x] Album memperlihatkan rumah utuh di atas lembarnya, dan cahayanya ikut berganti tiap bab
- [x] Jeda mengaburkan permainan supaya tulisannya terbaca, tetapi Pengaturan dari jeda dibiarkan jernih untuk menilai mutu gambar
- [x] Semua layar menu difoto di 1920x1080 dan 1024x768, tidak ada yang terpotong
- [ ] **Kamu:** coba ganti dua atau tiga tombol, lalu main sebentar

## Sebelum dibagikan ke orang lain

- [x] README, CLAUDE.md, `.gitignore`, dan `siapkan.ps1` untuk GitHub
- [x] Cara main jarak jauh (`docs/main-online.md`)
- [x] **Lisensi:** hak cipta dilindungi atas nama h4kua sejak 26 Desember 2026. Sebelumnya Unlicense, jadi salinan yang diambil sebelum itu tetap bebas dipakai
- [ ] **Kamu:** coba main lewat Parsec dengan satu teman, dan catat apakah jeda tombolnya mengganggu di bagian lempar dan bos

## Boleh lanjut ke Bab 2 kalau

- [ ] Dua orang yang belum pernah lihat gamenya bisa tamat tanpa dibantu
- [ ] Lamanya minimal 30 menit
- [ ] Tidak ada yang berhenti karena macet atau bug
- [ ] Mereka bisa menceritakan ulang tujuannya dengan kata-kata sendiri

## Permintaan 30 Desember 2026, malam

- [x] Pilihan selain Parsec, biaya Steam, dan cara uji coba (`main-online.md`, `panduan-beta.md`)
- [x] Dua-duanya bisa celaka dan mengulang berdua di gorong-gorong, balai, angkot, dan balon
- [x] Tulisan di layar dikurangi
- [x] Rancangan tiga jam (`rancangan-tiga-jam.md`)
- [ ] Sembilan tambahannya dibuat di game. Dua sudah: lereng longsor dan banjir susulan gorong-gorong
- [x] Nama baru: Gendong Rumah
- [x] Menu awal, warga, bus, dan pose tangan Damar dibuat ulang. Pak Darto tidak lagi berdiri di atap
- [x] Rakit di sumur lebih panjang, dan dua-duanya bisa celaka
- [x] Keyboard teman di Parsec dipisah, supaya dua-duanya memakai WASD
- [ ] **Kamu:** coba keyboard teman itu lewat Parsec sungguhan
- [ ] **Kamu:** main dengan satu teman, lalu kirim `bagian.csv` supaya lamanya terukur
- [x] Lemari jembatan diperpanjang: lantai atas yang lapuk dengan empat perabot berbeda
- [x] Gorong-gorong dikejar air: Damar lari, Kirana mengatur berat rumah
- [x] Panci Nenek ada gunanya
- [x] Damar dan Kirana yang sudah berhadapan langsung bertemu, adegannya tidak menunggu tugas lain
- [x] Naik tangga dan masuk pintu dengan berjalan, tanpa tombol, untuk Damar dan Kirana
- [x] Isi ruangan sebelah kelihatan dari ambang pintunya
- [x] Menu tombol ditata ulang: panah kiri kanan memilih pemain, tombol yang ditunggu ditulis besar di tengah
- [x] Dasar lembah di bawah jembatan gantung berisi sungai, kampung, dan hutan
- [x] Jari Damar tidak masuk ke lantai atas, dan Damar tidak menembus gerbang samping
- [ ] **Kamu:** coba lagi pertemuan di halaman, tangga ke loteng, dan menu tombol dengan tangan sendiri
