# Keputusan dan alasannya

Yang sudah diputuskan pemilik game, supaya tidak diusulkan ulang. Tambahkan baris baru tiap ada keputusan. Keputusan awal dibuat 24–27 Desember 2026; arah cerita utuh ditambahkan setelahnya.

## Yang ditolak

| Yang ditolak | Alasannya | Gantinya |
|---|---|---|
| Konsep seperti *Split Fiction* | Terlalu pusing | Seperti *It Takes Two*: seru, ringan, ada teka-teki |
| Konsep "SAKSI", dua ingatan yang bertentangan | Berat dan membingungkan | Rumah di tangan |
| Tema orang tua dan anak, atau bertukar umur | Terlalu dekat dengan game lain yang sudah diumumkan | Dua saudara |
| Judul "Rumah di Tangan" | Kurang gampang diingat | "Luar Dalam" |
| Judul "Luar Dalam" | Masih kurang gampang diingat | "Gendong Rumah", Inggrisnya "Carry Home" (dipilih pemilik 30 Des 2026) |
| Cerita versi pertama | Maksa, semuanya dijelaskan lewat obrolan | Tiap kejadian menyebabkan kejadian berikutnya |
| Tantangan yang tiba-tiba muncul | Tidak masuk akal | Lahir dari akibat kejadian sebelumnya |
| Jalan atau tempat yang tiba-tiba muncul | Tidak ada alasannya | Sudah terlihat dari awal, terbukanya diceritakan |
| Petunjuk yang memberi jawaban | Pemain ingin memecahkan sendiri | Pak Jago diam sampai ditanya |
| Barang penting yang langsung ketemu | Tidak ada kesempatan menjelajah | Beberapa tempat untuk digeledah |
| Tokoh yang muncul tanpa dikenalkan (Mbok Jum) | "Kita nggak kenal siapa dia" | Adegan pendek dan kartu nama dulu |
| Warga yang tidak heran melihat rumah sekecil itu | Terlalu seperti NPC | Mereka kaget, mengintip, punya urusan sendiri |
| Papan "HARI 1 / 700 / 1000" di dasar sumur | Tidak ada alasan papan itu ada di sana | Dibuang |
| Bahasa puitis dan kalimat yang terlalu rapi | Kaku seperti tulisan AI | Bahasa sehari-hari |
| Kotak dialog besar, dan satu kotak di tiap layar | Memakan tempat, isinya sama | Satu kotak kecil di tengah bawah |
| Rambut Damar yang runcing ke atas | Pasti menusuk rumah yang dijunjungnya | Rambut jamur yang kempes tertindih |
| Tampilan "masih kelihatan buatan Blender" dan ruangan kosong | Warna polos, tepi tajam | Bertekstur, hangat, penuh barang kenangan |
| Menu yang ramai dan berantakan | Tidak ada kesannya | Satu gagasan, satu penanda pilihan: jarum yang menjahit garis |
| Oyen yang tidak menakutkan | Damar tidak kelihatan takut | Oyen membesar 3,4 kali, Damar gemetar |
| Bos yang hanya menyerang Kirana sementara Damar berdiri, dan pengejaran yang terasa seperti jalan santai | "Damar kayak diam aja", "padahal nyawanya terancam" | Bos Oyen wajib membuat keduanya sibuk di setiap saat. Babak kejar, sabetan yang harus dihindari, dan gembok yang dibuka sambil dikejar |
| Parkour ala lintasan rintangan | Terlalu "obby" | Parkour natural dari barang rumah |
| Foto berdua yang dipaksakan dari pihak Kirana | Terasa maksa | Permainan kecil yang mempertemukan keduanya |
| Suara gumaman, lalu suara sintetis pertama | Tidak natural | VoxCPM2 |
| Suara Kirana yang lebih dewasa (202 Hz) | Yang lama lebih lucu, kesannya bocil | Tetap suara lama (sekitar 314 Hz) |
| Terlalu banyak efek suara | Saling bertabrakan (kata saudara pemilik) | Pencampur `RdtMixer`, paling banyak lima sekaligus |
| Main Damar di kebun: naik ayunan, sepeda, dan sumur sambil menjunjung rumah | "Nggak make sense", tidak ada hubungannya dengan Kirana | Rumahnya yang duduk di ayunan, dibonceng sepeda, atau ditaruh di bangku bawah talang sumur. Damar yang mendorong, menggowes, dan menimba |
| Kasur yang memantul terus dan tidak kelihatan seperti kasur | Damar bisa melompat tanpa henti | Kasur lurik di atas dipan. Pantulannya mengecil sendiri kecuali ditolak tepat waktu |
| Kotak dialog yang muncul dua kali waktu adegan layarnya terbelah, dan suara tokoh yang kerasnya beda-beda | "Kepisah", kurang konsisten | Satu kotak untuk seluruh jendela. Semua ucapan dari tengah dan sama keras (`ratakan_ucapan.py`) |
| Lisensi terbuka | Pilihan pemilik | Hak cipta dilindungi, boleh main gratis dan membuat video |

## Yang sudah tetap

- Tepat dua pemain, satu layar terbelah. Perjalanan berkelanjutan dari sekitar pukul 03.15 sampai sebelum janji pukul 08.00, tanpa bab yang terlihat pemain; peran bertukar di tengah perjalanan.
- Bahasa Indonesia, dengan pilihan bahasa Inggris untuk tulisan dan suara tokoh (diminta pemilik 29 Desember 2026). Papan bertulisan di dunia permainan tetap Indonesia. Unreal Engine 5.9, C++, semua aset dari skrip.
- Satu cerita utuh dalam satu rentang subuh hingga pagi. Album Nenek menyimpan foto dan tulisan pribadi; tidak ada enam kata koleksi atau daftar misi yang mengunci progres.
- Alur utama ditargetkan 3½–4 jam, dengan batas rancangan 5 jam. Durasi harus diuji dengan pasangan manusia.
- Pukul 08.00 adalah janji temu Pak Surya, bukan timer yang menghukum pemain. Rangkaian utama diperkirakan 237 menit; beri ruang penyangga dan jangan memaksa pemain berlari.
- Tiap rangkaian perjalanan punya hambatan panjang, bertahap, sulit tapi adil, serta mekanik yang berbeda dan beralasan.
- Terinspirasi oleh ritme petualangan kooperatif yang berganti kemampuan dan suasana; adegan, tantangan, tokoh, dialog, dan identitas tetap khas Gendong Rumah.
- Tidak ada lokasi atau rintangan yang muncul hanya untuk membuka level. Perpindahan lokasi punya sebab fisik dan petunjuk yang sudah terlihat pemain.
- Aturan parkour dan sebab-akibat di `docs/` berlaku untuk semua parkour dan teka-teki, lama maupun baru (ditegaskan 30 Desember 2026). Tiap satu harus bisa mengisi kalimat sebab-akibat di `rencana-6-bab.md`, dan tidak bisa dilewati sendirian sejago apa pun pemainnya. Dulu Damar bisa melompati kelelawar tanpa bantuan Kirana; sekarang tidak.
- Sup Wangi tidak dibuang. Bagian jamur dan bahan yang melayang dirombak dan diberi sebab di cerita malam (30 Desember 2026).
- Barang pinjaman, NPC, dan benda cerita tidak menjadi daftar tugas wajib kecuali sebab utama cerita memang membutuhkannya.
- Dunia terasa hidup lewat warga dan aktivitas yang bereaksi, bukan pajangan atau obrolan wajib.
- Kunci pintu patah karena gembok tua. Pak Jago tidak menyembunyikan lokasi kunci; di akhir ia mengaku suaranya adalah suara rumah dan bahwa ia takut rumah dijual.
- Kirana mengeluarkan serpihan kunci lama sebelum mencari kunci cadangan, agar kunci cadangan masuk akal bisa dipakai di akhir.
- Papan DIJUAL ditulis Nenek saat biaya perawatan mulai berat. Damar menyimpannya, lalu memasangnya kembali karena utang dan biaya merawat rumah.
- Damar dan Kirana tidak memutuskan jual/batal dalam beberapa menit di depan Pak Surya; mereka sepakat membicarakannya lagi setelah memeriksa biaya bersama.
- Bos ditenangkan, bukan dikalahkan.
- Damar dan Kirana sama repotnya, dan sama-sama punya tempat untuk dijelajahi.
- Tiap tokoh punya alur sendiri.
- Tidak ada tempat yang cuma pajangan.
- Tidak boleh berat. Lancar lebih penting daripada gambar yang lebih bagus.
- Animasi, fisika, dan detail kecil diperiksa di setiap hal baru tanpa perlu diminta.
- Main daring: Parsec sekarang, Steam Remote Play nanti, jaringan sungguhan paling akhir.
- Rancangan cerita utuh belum dianggap terbukti sampai dimainkan pasangan manusia; versi yang dirilis masih Bab 1 lama.

### Dunia dan perjalanan, disetujui 29 Desember 2026

1. Jembatan gantung yang putus adalah satu-satunya jalan keluar dari tanjung. Pohon baikan 240 meter di seberang jurang, dan jalannya memutar sekitar 2,8 kilometer.
2. Damar dan Kirana bertukar tempat lewat jendela dengan aturan satu masuk, satu keluar. Terjadi dua kali: di balai dan di gubuk.
3. Damar yang menemukan uang Kirana di dasar kaleng biskuit.
4. Pulang lewat keranjang gantung, bukan mengulang jalan.
5. Pintu dicoba di bawah pohon, tapi rumahnya membengkak dan bangku Kakek retak, jadi baru dibuka di tanahnya sendiri.
6. Pesta memakai layar tancap. Kirana yang sebesar jari menjadi raksasa di layar.

Alasannya ada di `rancangan-dunia-dan-traversal.md`.

### Tambahan cerita, disetujui 29 Desember 2026

Pemilik meminta ceritanya dirapikan dan diperkuat, lalu menyetujui semuanya. Enam keputusan di atas tidak berubah. Rinciannya di bagian terakhir `cerita-lengkap.md`.

1. Mereka bertengkar lagi di warung tanjakan dan rumah menciut sebesar kotak sepatu. Baru pulih di gubuk.
2. Lagu Nenek untuk dua suara. Oyen baru tenang kalau Damar ikut menyanyi.
3. Oyen menggondol rumahnya ke dahan di atas jurang.
4. Kamar Nenek dikunci Damar, dan dibuka karena Kirana butuh lampu.
5. Kirana punya tiket pulang untuk sore itu juga.
6. Pak Jago tahu soal amplop di kaleng biskuit dan ikut diam.
7. Kirana mengirim uang sampai Nenek meninggal, bukan sampai sekarang. Ia terlambat sehari dari pemakaman.
8. Warga menambal jembatan gantung, dan Pak Surya datang lewat situ.
9. Ibu Pak Surya bernama Bu Ratmi.
10. Papan DIJUAL menjadi BELUM DIJUAL, dan gambar terakhirnya menambal genteng berdua.

### Dari orang yang mencoba gamenya, 29 Desember 2026

- Menu cuma menawarkan satu cerita. "Perjalanan malam" tidak lagi berdiri di samping "Main Baru".
- Cerita lama dan cerita malam harus nyambung. Tabelnya di `cerita-lengkap.md`, bagian "Cerita lama di dalam cerita malam".
- Pemain baru bingung "ini harus ngapain" walaupun sudah membaca tugasnya. Tiap tugas sekarang punya baris kedua berisi tombol dan cara memulainya, dan Kirana juga mendapat panah penunjuk. Barisnya menyebut cara memakai, bukan jawaban teka-tekinya.
- Jalan yang dilewati Damar dan Kirana tidak boleh kosong. Tiap ruas punya sesuatu yang dilihat, dan yang dekat jalan bisa dikomentari.

### Menamatkan ceritanya, 30 Desember 2026

Pemilik minta ceritanya langsung diselesaikan, sebatas limit mingguan. Yang dikerjakan: cerita malam disambung sampai tamat dengan memakai bagian lama yang sudah bisa dimainkan, menurut tabel di `cerita-lengkap.md`. Urutannya Tempuran, kampung (Titipan), bawah tanah (Mata Air), balai (Kirana raksasa), lereng (Balon), pohon dan Oyen (Raja Kardus), pulang.

| Urutan main | Bagian yang dipakai | Kenapa mereka ke situ, dan isinya |
|---|---|---|
| Kampung, 04.30 | Titipan | Dari Tempuran naik ke kampung. Warga belum tidur karena besok pesta. Barang pinjaman dibalikin sambil tanya jalan. Rantang Bu Minah, buku ronda "Sampai Kirana pulang" |
| Banjir | Adegan | Kincir yang mereka betulkan menaikkan air, dan paritnya meluap karena salurannya mampet. Jadi mereka turun |
| Bawah tanah, sebelum subuh | Sumber | Pintunya di dekat gerbang kampung. Cangkul Kakek dan Nenek, coretan "Kopi: Ratmi" |
| Matahari terbit | Adegan | Airnya melempar mereka keluar dari sumur di halaman sendiri. Jembatan tetap putus, di timur jurangnya tertutup kabut. Tinggal lewat udara |
| Menyeberang | Balon | Selimut Nenek dan kompor. Oyen ketinggalan, jadi mereka berbelok menjemputnya |
| Kebun | Kecil Hati | Tas Damar terbuka, kuitansi rumah sakit terbaca, mereka bertengkar, Kirana mengecil. Celengannya berisi dua puluh empat amplop kiriman Kirana yang tidak pernah diceritakan Nenek |
| Oyen | Bos | Ia mencari Nenek, dan takut ditinggal lagi |
| Pohon dan pulang | Adegan penutup | Keranjang gantung baru mau naik karena Oyen ikut jadi beban. Kunci di lampion kaleng, pengakuan Pak Jago, pintu dibuka di tanahnya, Pak Surya dan Bu Ratmi, papan BELUM DIJUAL, sarapan, menambal genteng berdua |

Sesudah gua, urutannya sekarang gorong-gorong, balai, angkot, sup, lalu balon (ditambah 30 Desember sore). Kalimat lama yang bertentangan diganti waktu diucapkan, lewat daftar di `RdtStoryTamat.cpp`. Yang masih benar dibiarkan. Tidak ada suara arwah Nenek di cerita malam.

Tangga Air disisipkan di antara Tempuran dan kampung sejak 30 Desember malam.

- **World building ikut catatan.** Tanjung cuma ditinggali keluarga Damar, jadi di pinggir talang yang ada cuma bekas Kakek, pohon gagak, layangan Ucup, dan sepasang mata di semak. Tidak ada pos ronda atau warga di situ.
- **Keranjang gantung menghadap timur**, ke pohon baikan. Tiangnya di luar pagar selatan halaman.
- **Lampu angkot** terlihat dari semua tempat malam, bukan cuma dari halaman.

## Gerak dan perpindahan (30 Desember 2026)

- **Posisi badan harus masuk akal.** Di talang Damar duduk selonjor, tumitnya buat ngerem, bukan berdiri. Tiap gerak baru diperiksa dari samping.
- **Tidak ada teleportasi.** Pindah tempat dijalani pemain sendiri. Adegan tidak boleh memindahkan tokoh jauh. Tempat yang terpisah disambung jalan setapak pendek yang ada pemandangan, rintangan kecil, dan obrolannya.
- **Damar tidak membidik barang titipan.** Penguji kesusahan mengarahkannya. Rumahnya disandarkan, lalu Damar cuma mengatur miring dan Kirana melepas. Bagian lain yang butuh posisi dan sudut pas sekaligus harus dibuat dengan cara yang sama: yang satu dikunci dulu, baru yang lain diatur.
- **Petunjuk cara main cuma di awal,** tidak menempel terus di layar. Yang lupa bisa bertanya ke Pak Jago. Tugas di atas layar tetap ada.

## Bahaya, akibat, dan dunia yang hidup (30 Desember 2026)

- **Tidak ada "Bersambung".** Bagian lama dan baru dijalani sebagai satu cerita dari jam tiga pagi sampai jam delapan. Layar terakhirnya "Tamat". Album bab dan daftar bab yang belum jadi dibuang dari game.
- **Waktu dan cuaca berubah pelan.** Jamnya berjalan sepanjang bagian: gelap, hujan turun waktu mereka naik Tangga Air, reda sebelum kampung, matahari terbit di balai, kabut tipis, lalu terang. Tidak boleh berganti sekaligus. Angkanya di `RdtStoryLangit.cpp`.
- **Celaka itu serius.** Bangkitnya 30 detik, dan bisa dipercepat dengan menekan tombol sendiri berkali-kali. Kalau dua-duanya celaka, bagian itu diulang dari awal. Yang diulang bagiannya, bukan seluruh cerita.
- **Ada adegan yang dikejar waktu.** Kirana bisa tenggelam di Tangga Air dan di gorong-gorong.
- **Gagal meninggalkan bekas.** Atap rumahnya makin banyak tambalan, langit-langit ruang tamunya bocor ke panci, yang habis kecebur menggigil dan jalannya berat, dan obrolan di akhir cerita berbeda menurut banyaknya celaka.
- **Sekitar tokoh harus ramai.** Semak, ilalang, dan pohon ditebar di sepanjang jalan yang benar-benar dilewati. Kodok, pipit, cicak, dan kunang-kunang bereaksi kalau didekati.
- **Tokohnya saling menyapa.** Tombol pakai saat tidak ada apa-apa di dekatnya jadi ketukan. Yang lain merasakannya, membalas, kadang mengobrol. Warga di dekatnya ikut melambai.
- **Damar dan Kirana tidak boleh kelihatan seperti tanah liat.** Kaus dan celana berserat dan kusut, kulit berpori, rambut per helai. Berdiri pun bernapas, memindahkan tumpuan, dan menoleh dulu sebelum berbelok.

## Cara kerja yang diminta

- Balas dalam bahasa Indonesia sehari-hari, singkat.
- Cari contoh atau riset dulu sebelum merancang hal baru.
- Lihat fotonya sendiri sebelum bilang selesai. Uji otomatis tidak bisa menilai rupa.
- Sebelum bilang selesai, periksa semua permintaan satu per satu di `checklist-perbaikan.md`.
- Sebut dengan jujur mana yang belum diuji manusia. Waktu pemain otomatis bukan waktu manusia.
- Tanya dulu sebelum mengunduh, membayar, mengunggah, atau menghapus.

## Detail di dua layar, balon, dan bos (30 Desember 2026, malam)

- **Kejadian yang sama harus tampak di kedua layar, sampai detail kecil.** Cakar yang masuk di layar Kirana juga masuk di layar Damar, jendela yang terbuka di dalam terbuka juga di rumah kecilnya, dan satu kucing cuma punya satu kepala.
- **Beban harus terasa di badan.** Damar yang ditindih kucing menekuk lutut, oleng ke sisi yang berat, dan rumahnya ikut miring.
- **Angka di layar jangan bisa disangka hal lain.** "0 dari 3" di bawah hati disangka nyawa. Sekarang hati adalah nyawa, dan "amarah Oyen" punya batangnya sendiri yang menyusut.
- **Cincin dan pusaran daun yang melayang tanpa sebab ditolak.** Jalur balon yang lama dinilai terlalu pendek, tidak masuk akal, dan kurang menarik. Gantinya udara naik yang sebabnya kelihatan di tanah, di atas kampung yang sudah pernah didatangi.
- **Bos lebih sulit, tetapi mengendur kalau pemainnya kalah.** Tiap kali rumahnya direbut, Oyen sedikit lebih lambat, paling banyak tiga kali. Tidak ada menu tingkat kesulitan.
- **Yang terasa hampa diisi orang yang punya alasan datang**, bukan hiasan: warga mengejar balon, lalu menonton di pagar dengan reaksinya masing-masing.

## Celaka di semua bagian, dan kerja yang seimbang (30 Desember 2026, malam)

- **Kedua tokoh harus bisa celaka di tiap bagian yang berbahaya,** seperti *It Takes Two*: yang jatuh bangkit kalau dibantu tombol, dan celaka berdua mengulang bagiannya. Sebelumnya gorong-gorong, balai, angkot, dan balon cuma menyendat sebentar.
- **Pingsan di tempat** (`EOut::Faint`) dipakai waktu tokohnya tidak punya tempat jatuh. Kalau yang masih pingsan kena lagi, pasangannya ikut kena. Aturannya satu, di `ARdtGameMode::Harm`.
- **Sebab celakanya selalu benda di tempat itu:** tiang terpal, lampu petromaks, batu langit-langit, tali yang lepas, panci yang meluap, bangau, dan pucuk pohon.
- **Tidak ada obrolan santai selama salah satunya celaka.** Kalimatnya ditunda sampai yang celaka bangkit.
- **Bagian yang tenang tetap tenang.** Titipan dan masak sup tidak diberi bahaya mati, supaya ada jeda.
- **Yang satu melihat, yang lain bekerja.** Di lumpur gorong-gorong, Damar melihat sisi yang amblas dan Kirana melompat di sisi seberangnya.

## Layar yang sepi dan cerita tiga jam (30 Desember 2026, malam)

- **Tulisan di layar terlalu ramai, jadi dikurangi.** "Jangan ikut celaka, nanti ulang dari awal", hitungan mundur bangkit, dan "Ulang dari awal bagian ini" dibuang. Akibatnya cukup dirasakan pemainnya sendiri.
- **Tulisan boleh muncul sekali, lalu gambar dan tokohnya yang berbicara.** Tugas tidak menetap di atas layar. Pasangan yang celaka dikabarkan lewat teriakan tokohnya.
- **Cerita minimal tiga jam.** Tambahannya harus kerja baru yang bersebab dan berbahaya untuk dua-duanya, bukan jalan kosong atau ulangan. Sembilan tambahannya di `rancangan-tiga-jam.md`.

## Celaka harus masuk akal (30 Desember 2026, malam)

- **Tidak ada pingsan tanpa sebab.** Urutannya selalu: bendanya terlihat, bendanya mengenai badan, badannya bereaksi menurut sebab itu. Yang tenggelam karena air, yang memar karena dicakar atau ketimpa.
- **Reaksinya dibedakan** lewat `EHurt`: terbentur (tangan memegangi kepala, berbintang), kepanasan (mundur, terduduk, berkipas, kepalanya mengepul, tanpa bintang), terbanting (terpental dulu baru terduduk), tersiram (terpental dan basah), dicakar (bekas goresan di layar).
- **Yang kena harus kelihatan di layarnya sendiri.** Di gorong-gorong kameranya mundur ke belakang Damar waktu batunya rontok.
- **Kalau celakanya menular ke pasangannya, sebabnya guncangan,** bukan benda yang sama.

| Tempat | Yang kena | Sebab yang terlihat |
|---|---|---|
| Gorong-gorong | Damar | Rumahnya membentur pipa, batu langit-langit rontok ke kepalanya |
| Gorong-gorong | Dua-duanya | Air parit menyusul dari belakang. Bunyinya terdengar lebih dulu |
| Lantai atas | Kirana | Perabot membentur ganjal, pecahan genteng rontok. Panci Nenek menahan dua kali |
| Balai | Damar | Tiang yang dibiarkan oleng roboh |
| Balai | Kirana | Terlalu lama menempel di lampu petromaks |
| Angkot | Damar | Tali lepas, rumahnya terguling, ia terpental di dalam |
| Angkot | Kirana | Dahan atau kabel yang melintang |
| Balon | Damar | Ditabrak bangau atau menyapu pucuk pohon |
| Balon | Kirana | Panci meluap, uap dan kuahnya menyembur |
| Tempuran | Kirana | Jembatan timbang tercelup, air masuk lewat jendela |

## Nama baru dan main jarak jauh (30 dan 31 Desember 2026)

- **Namanya "Gendong Rumah"**, dalam bahasa Inggris "Carry Home". Dipilih pemilik karena "Luar Dalam" kurang memorable. Repo, rilis, dan video promosi yang lama masih memakai nama lama.
- **Suara tokoh masih dinilai jelek.** Yang ada sekarang buatan VoxCPM2. Pilihannya: direkam orang sungguhan, direkam sendiri lalu diubah jadi suara tokohnya, atau layanan berbayar. Belum diputuskan.
- **Yang celaka harus ada di tiap parkour,** termasuk rakit di sumur.
- **Celah untuk berdua harus benar-benar tidak bisa dilompati sendirian.** Ukurannya diuji dengan pemain otomatis yang melompat dari bibir paling ujung, bukan dari hitungan saja.
- **Lewat Parsec, dua-duanya memakai WASD.** Keyboard dibagi dua cuma untuk yang duduk bersebelahan.
- **Barang yang dipakai tokohnya harus ada gunanya.** Pemilik bertanya untuk apa panci Nenek. Sekarang panci itu menahan genteng yang rontok di lantai atas.
- **Lemari jembatan yang pertama dibiarkan pendek** karena itu pelajarannya. Panjangnya ada di lantai atas sesudahnya, dengan perabot yang berbeda-beda.
- **Tidak ada tombol untuk pindah ruangan.** Tangga dipanjat dan pintu dimasuki dengan berjalan ke sana. Berlaku untuk Damar dan Kirana, termasuk mulut talang dan pintu tanah ke gua. Layarnya tidak boleh gelap di antaranya.
- **Isi di balik pintu harus kelihatan sebelum dimasuki.** Pemilik memintanya 31 Desember. Pintu yang memang terkunci dicoba dengan didorong, tanpa tombol.
- **Adegan mulai dari keadaan yang dilihat pemain,** bukan dari urutan tugas. Dua tokoh yang sudah berhadapan harus langsung bertemu.
- **Menu tombol memakai kata biasa.** Yang sedang ditunggu ditulis besar, lengkap dengan untuk siapa.
