# Gendong Rumah: Rancangan Game

> **Arsip rancangan awal, 25 Desember 2026.** Banyak gagasan cerita dan target durasi di sini sudah diganti. Build v0.2.0 dicatat di `status.md` dan mekaniknya di `cara-main.md`. Cerita/world building yang berlaku ada di `cerita-lengkap.md`, `rencana-6-bab.md`, `tokoh-dan-dunia.md`, dan `keputusan.md`. Jangan memakai daftar bab, urutan tempat, atau angka durasi dari dokumen ini sebagai arahan baru.

Status pada saat dokumen ini ditulis: pembuka dan Bab 1 bisa dimainkan; belum pernah ditamatkan manusia. Cara membangun dan menguji build sekarang ada di `cara-bangun-dan-uji.md`.

Judulnya **Gendong Rumah**, Inggrisnya *Carry Home*: Damar benar-benar menggendong rumahnya, dan ceritanya soal beban rumah yang selama ini dipikul sendirian. Sebelumnya bernama Luar Dalam. Judul paling lama, Rumah di Tangan, masih dipakai sebagai nama folder dan modul kode.

Kode seperti [J1] atau [W1] merujuk ke daftar sumber di bagian akhir. Kalimat tanpa kode adalah keputusan desain, bukan temuan riset.

---

> Catatan sumber dan keputusan awal untuk dibaca sebagai arsip. Untuk sumber dan arahan terbaru, gunakan prompt Claude dan dokumen cerita utuh.

## 1. Ringkasan

Game petualangan teka-teki untuk tepat dua pemain. Rumah nenek menyusut sampai sebesar koper dan satu saudara terjebak di dalamnya. Saudara yang lain harus membawa rumah itu pulang ke bukit tempat rumah tersebut pertama kali berdiri.

**Aturan inti: kejadian di luar terasa di dalam, dan kejadian di dalam terasa di luar.**

```
+---------------------------+---------------------------+
|  LUAR (Damar)             |  DALAM (Kirana)           |
|                           |                           |
|   memiringkan rumah  ---> |  lemari meluncur          |
|   ke kanan                |  dan jadi jembatan        |
|                           |                           |
|   air keluar dari    <--- |  membuka keran            |
|   pintu, kincir jalan     |                           |
+---------------------------+---------------------------+
```

## 2. Tujuan dan batas

**Maksud:** membuat game yang seseru *It Takes Two* untuk dimainkan berdua, dengan konsep yang belum dipakai game lain yang ditemukan dalam riset ini.

**Tujuan**
- Kedua pemain selalu punya pekerjaan dan selalu saling membutuhkan.
- Pemain baru paham aturan inti dalam satu menit tanpa membaca teks.
- Tiap bab membawa mainan baru tanpa mengganti aturan inti.
- Banyak tawa, sedikit frustrasi.

**Bukan tujuan (untuk saat ini)**
- Mode satu pemain, mode lebih dari dua pemain, dan mode kompetitif penuh.
- Main online bawaan. Tahap awal memakai satu PC, dan jarak jauh lewat Steam Remote Play Together.
- Grafik realistis.

**Anti-tujuan (tanda gagal walaupun gamenya jalan)**
- Pemain merasa pusing atau bingung melihat layar.
- Satu pemain menunggu lebih dari sekitar 15 detik tanpa melakukan apa pun.
- Satu pemain menyuruh dan yang lain hanya menurut.
- Miring hanya jadi tempelan, bukan inti permainan.

## 3. Cerita dan tokoh

### 3.1 Masalah

Ditulis ulang 26 Desember 2026. Versi lama menjelaskan semuanya lewat obrolan, dan tujuannya datang dari Pak Jago. Sekarang tiap kejadian menyebabkan kejadian berikutnya, dan pemain melihatnya sendiri.

Nenek sudah tiada. **Damar** (kakak) merawat rumahnya sendirian selama tiga tahun. **Kirana** (adik) tinggal di kota dan tidak pernah pulang.

1. Suatu sore Kirana pulang sebagai kejutan. Damar sedang memasang papan "DIJUAL" dan menyembunyikannya di belakang badan.
2. Kirana membaca papannya. Pembelinya datang **besok pagi**, dan Damar belum bilang apa-apa.
3. Mereka saling teriak. Tiap teriakan membuat rumahnya ciut sedikit. Pemain melihat aturannya sebelum ada yang menjelaskan.
4. Kirana masuk dan mengunci diri sampai papan itu dicabut. Kuncinya patah di lubangnya.
5. Rumahnya tinggal sebesar koper, dengan Kirana terkunci di dalam.

**Masalah tokoh adalah aturan mainnya.** Damar, yang selama ini memikul rumah sendirian, sekarang benar-benar menjunjungnya. Kirana, yang selama ini tidak tahu apa-apa, sekarang ikut merasakan setiap akibat dari langkah kakaknya.

Kenapa Kirana tidak pernah tahu Nenek sakit **belum** dibahas di Bab 1. Bab itu hanya menutup dengan satu kancing bertulisan "TANYA KAKAKMU SOAL RUMAH SAKIT", dan jawabannya milik Bab 2.

### 3.2 Tujuan

**Mengambil kunci cadangan di pohon baikan, di puncak bukit, sebelum pembelinya datang pagi-pagi.** Pohonnya terlihat dari halaman sejak menit pertama. Seluruh cerita terjadi dalam satu malam.

Tujuan ini lahir dari kejadian, bukan dari perintah:

- Kirana terkunci, jadi mereka mencari kunci cadangan di bawah pot, tempat Nenek biasa menaruhnya.
- Di bawah pot hanya ada kertas: "Kuncinya kugantung di pohon baikan. Ambilnya berdua, ya." Dulu, tiap bertengkar dengan Kakek, Nenek menggantung kuncinya di sana. Sampai di atas mereka sudah lupa apa yang diributkan.
- Damar mau pergi sendiri. Rumahnya langsung ciut lagi, dan plafonnya turun. Jadi rumahnya harus dibawa, dan mereka harus naik berdua.

**Yang dibaca pemain di layar:**

| | Tujuan |
|---|---|
| Seluruh game | Ambil kunci cadangan di pohon baikan, di atas bukit. Berdua, sebelum pagi |
| Pembuka | Angkat rumahnya, cari cara mengeluarkan Kirana |
| Bab 1 | Betulkan kincir, buka gerbang, bawa rumah keluar dari halaman |

Tujuan itu muncul sebagai kartu di awal bagian, di menu jeda, dan di jalur kecil menuju pohon.

**Mengapa mengecil, dua kali:**

1. **Rumahnya ciut karena mereka teriak.** Teriak sekali, ciut sekali.
2. **Kirana mengecil karena kecil hati.** Damar bilang "Tiga tahun, Kir! Lama-lama aku lupa punya adik!", dan Kirana cuma menjawab "...Oh." Rumah ini menelan ucapan mentah-mentah. Kirana membesar lagi sesudah mereka saling mengaku salah.

**Sebab dan akibat di Bab 1.** Rumahnya hanya mau berangkat kalau empat pesan di daftar Nenek sudah beres: (1) betulkan yang rusak, (2) balikin yang dipinjam, (3) makan dulu, (4) jangan ada yang ditinggal. Tiap tantangan lahir dari akibat yang sebelumnya:

| Tantangan | Kenapa terjadi | Pesan Nenek |
|---|---|---|
| Miringkan lemari | Lantai ambrol waktu rumahnya ciut, padahal perkakas Kakek ada di loteng dan jalannya lewat dapur | 1 |
| Lempar bareng di tangga | Tangga loteng ikut ambruk oleh ciutan yang sama | 1 |
| Kincir | Gerbang rumah dibuka oleh kincir, dan baling-balingnya lepas terbang | 1 |
| Gua dengan rakit | Kincirnya sudah utuh tetapi kering, jadi mereka turun ke mata air Kakek | 1 |
| Air dari dapur | Talangnya jebol oleh air yang baru datang. Gagang kerannya dicopot Damar karena menetes tiap malam | 1 |
| Titipan dan layangan | Rumahnya mogok selama masih membawa barang pinjaman tetangga | 2 |
| Sup | Kabut menutup jalan bukit, dan hanya wangi sup yang tahu jalan | 3 |
| Balon | Uap sup meniup selimut perca sampai rumahnya terangkat | 3 |
| Raksasa | Oyen tertinggal dan mengejar. Mereka bertengkar, dan Kirana jadi kecil hati | 4 |
| Bos Oyen | Kardus tempat tidurnya dibuang Damar tanpa bilang. Marahnya besar, jadi badannya ikut besar | 4 |

**Barang penting dicari, bukan diberikan.** Kunci cadangan, gagang keran, resep, dan pohon jeruk masing-masing punya beberapa tempat yang masuk akal untuk digeledah. Tempat yang salah tetap memberi cerita atau lelucon. Panah tidak pernah muncul sendiri di sini. Ia baru muncul setelah pemain dua kali bertanya ke Pak Jago. Datanya di `RdtStorySearch.cpp`.

**Tidak ada tempat yang muncul atau hilang tanpa sebab.** Pintu loteng dan pintu gudang sudah terlihat sejak awal, tetapi digembok. Gemboknya dibuka di dalam cerita. Batas halaman selalu berupa benda: pagar, batu, semak, dan sungai.

Di puncak, mereka memutuskan bersama: rumah itu **dijual** atau **dijaga**. Papan "DIJUAL" di halaman bisa berubah satu kata.

### 3.3 Mengapa harus berdua

| Damar punya | Kirana punya | Tanpa yang lain |
|---|---|---|
| Kaki, tenaga, dan arah miring rumah | Tangan di dalam rumah: keran, tuas, alat musik | Damar tidak bisa menyentuh isi rumah, Kirana tidak bisa memindahkan rumah |
| Separuh kenangan: yang terjadi di luar | Separuh kenangan: yang terjadi di dalam | Satu kenangan baru lengkap kalau dua versinya bertemu |
| Rahasia: Nenek melarangnya bercerita soal sakit dan utang | Rahasia: ia mengirim uang tiap bulan, dan Nenek memintanya diam | Masing-masing mengira yang lain tidak peduli |

Uang kiriman Kirana tidak pernah dipakai Nenek. Semuanya tersimpan di **kaleng biskuit** yang selama ini dikira berisi alat jahit. Kedua rahasia itu bertemu di bab badai.

Perbandingan dengan *It Takes Two*: di sana suami istri yang akan bercerai ingin jadi manusia lagi. Di sini dua saudara yang tidak lagi bicara harus mengambil satu kunci bersama-sama sebelum pagi. Yang diperbaiki bukan asmara, melainkan persaudaraan.

### 3.4 Alur tiap tokoh

Setiap tokoh yang muncul punya keinginan, sesuatu yang ditutupi, dan perubahan. Tidak ada yang hanya jadi pajangan.

| Tokoh | Keinginan | Yang ditutupi | Berubah menjadi | Terlihat di bab |
|---|---|---|---|---|
| **Damar**, "si Kulkas": badan persegi, muka datar, rambut jamur dengan satu jambul lemas, kain batik melingkar di kepala sebagai alas junjungan | Menyelesaikan semuanya tanpa merepotkan siapa pun | Capek, dan marah karena merasa ditinggal | Berani bilang "tolong pegang sebentar" | Semua |
| **Kirana**, "si Bola Wol": kecil, rambut mengembang, kardigan kebesaran milik Nenek | Dianggap cukup dewasa untuk diberi tahu | Malu karena tidak pulang tepat waktu | Memikul rumah itu sendiri di Bab 4 | Semua |
| **Rumah** | Tidak ditinggal lagi | Takut kosong | Mau ditempati dengan cara baru, tidak harus seperti dulu | Semua |
| **Nenek** (lewat surat, benda, dan rekaman) | Kedua cucunya akur tanpa ia minta | Bahwa ia sakit, dan bahwa ia menyembunyikan dua rahasia sekaligus | Surat terakhirnya meminta maaf karena menyuruh mereka diam | 1, 2, 5, 6 |
| **Kakek** (lewat barang buatannya) | Membuat rumah yang bisa diajak bermain | Ia pernah hampir menjual rumah ini juga | Alasan ia batal menjual menjadi bekal keputusan akhir | 1, 4, 6 |
| **Oyen**, kucing oranye | Kardus tempat tidurnya, yang dibuang Damar minggu lalu | Ia mencari Nenek, bukan kardus | Tidur di kardus sungguhan, lalu ikut perjalanan | 1, lalu jadi teman |
| **Bu Minah**, tetangga yang memberi tahu Kirana | Membantu, dan didengar | Ia merasa bersalah karena terlambat memberi kabar | Menahan pembeli di pagar supaya kedua saudara sempat bicara | 0 (telepon), 4, 6 |
| **Pak Surya**, calon pembeli | Rumah dengan halaman untuk ibunya yang mulai pikun | Ibunya dulu tinggal di kampung ini | Tamu pertama di rumah yang dijaga, atau pemilik baru yang merawatnya. Tergantung pilihan pemain | 0 (surat), 6 |
| **Bang Togar**, sopir angkot keroncong | Mengejar setoran terakhir | Ia dulu pemain keroncong dan berhenti sejak temannya pindah | Memainkan lagu itu lagi bersama kedua pemain | 4 |
| **Tiga ayam**: Bu RT, Bu RW, dan Bu Lurah | Pulang ke kandang yang benar | Mereka hanya mau ikut kalau ada lagu Nenek | Penonton tetap di setiap minigame | 1, lalu figuran |

Bu Minah, Pak Surya, dan Bang Togar belum dibuat di game. Nama mereka masih usulan.

Benda sehari-hari di rumah Nenek dipilih supaya memancing nostalgia. Di penelitian pada 28 negara, mengingat kenangan nostalgia meningkatkan rasa terhubung dengan orang lain [J11].

### 3.5 Plot twist Bab 1

Ditambahkan 26 Desember 2026. Tiap kejutan punya petunjuk yang sudah lewat di depan mata pemain, jadi waktu terbuka rasanya "oh, pantesan", bukan tiba-tiba.

| Kapan | Yang dikira | Yang sebenarnya | Petunjuk sebelumnya |
|---|---|---|---|
| Titipan | Damar menjaga rumah sendirian | Sekampung bergantian menjaga dan memasak untuknya | Kaitan kentongan kosong, makanan di depan pintu |
| Sesudah bos | Oyen marah karena kardusnya dibuang | Oyen menunggu Nenek. Kardus itu bekas selimut Nenek, dan ia baru tenang di kardus baju Nenek | Oyen selalu mengantuk mendengar lagu Nenek |
| Di gerbang bukit | Kuncinya patah karena sial, dan Pak Jago cuma ayam penunjuk angin | Yang bicara selama ini **rumahnya sendiri**, dan ia sengaja mematahkan kuncinya. Kalau Kirana keluar, Kirana pulang ke kota, Damar menjual rumah, dan ia kosong lagi | Kuncinya patah sebelum diputar, semua gembok lepas sendiri, Pak Jago ikut "ciut", ia mendengar batuk Nenek "dari semua dinding" |
| Gambar terakhir | Damar yang mau menjual rumah | Papan DIJUAL ditulis **Nenek**. Yang bercerita selama ini juga Nenek | Tulisannya miring, sama seperti resep yang ditulis saat tangannya sakit. Damar menyimpan papan itu tiga tahun |

Alasan Nenek menulisnya baru dibuka di bab berikutnya: ia ingin rumahnya dijual untuk membayar rumah sakit, dan Damar menolak lalu berutang sendiri. Kuitansinya ada di Bab 4.

Pengakuan rumah tidak mengubah tujuan. Kunci yang patah tetap patah, jadi mereka tetap harus naik ke pohon, sekarang bertiga.

**Obrolan dengan Pak Jago** ada di `RdtStoryTalk.cpp`: siapa dia, kenapa rumahnya ciut, apakah bisa pulih, apa jadinya kalau besok pagi masih kecil, kenapa ia tidak turun membantu, cita-citanya, dan yang tidak mau ia jawab. Muncul saat suasananya tenang, paling cepat 48 detik sekali, dan diulang sekali kalau terpotong.

### 3.5b Garis besar

1. **Pergi:** Damar membawa rumah, Kirana di dalam. Mereka masih saling menyalahkan.
2. **Tertukar (akhir Bab 3):** rumah "menelan" Damar dan mengeluarkan Kirana. Masing-masing merasakan beratnya posisi yang lain.
3. **Dua rahasia (Bab 5):** kaleng biskuit terbuka di tengah badai.
4. **Saling memegang (Bab 6):** di kamar Nenek ada rumah boneka. Isinya adalah dunia luar. Kedua pemain kini memegang dunia satu sama lain.
5. **Penutup:** rumah berdiri lagi, lengkap dengan semua barang yang pecah, bergeser, dan tergambar selama perjalanan. Tidak ada rumah akhir yang persis sama.

### 3.6 Tempat: Kampung Lereng Jingga

Bagian ini ditambahkan 25 Desember 2026. Sebelumnya rancangan ini hanya menyebut "halaman" dan "puncak bukit", dan di luar pagar memang tidak ada apa-apa selain padang rumput.

**Di mana.** Kampung kecil di lereng pegunungan yang sejuk. Isinya belasan rumah, sawah bertingkat, satu balai, satu warung, dan satu jalan tanah. Namanya dari pohon-pohon yang daunnya jingga sepanjang tahun. Yang paling tua adalah pohon oranye di puncak bukit. Semua orang saling kenal, dan semua orang pernah makan sup Nenek. Tempat ini karangan, bukan kampung sungguhan.

**Rumah Nenek** adalah rumah paling ujung. Sesudahnya tidak ada jalan lagi, hanya jalan setapak ke bukit. Karena itu tidak ada orang yang lewat kalau tidak sengaja datang.

| Arah dari halaman | Isi | Gunanya |
|---|---|---|
| Barat | Gapura, pos ronda, jalan kampung dengan tiang listrik, belasan rumah, balai di ujung jalan | Dari sini mereka datang, dan dari sini pembeli rumahnya akan datang |
| Utara | Kebun Nenek, rumah dan warung Bu Minah, sawah bertingkat, kerbau | Bu Minah tetangga terdekat |
| Selatan | Lembah sungai dengan kincir Kakek, sawah di seberangnya | Bagian Kincir |
| Timur | Gerbang, jalan setapak, bukit, pohon oranye | Tujuan seluruh game |
| Jauh | Satu gunung besar dan barisan pegunungan | Penanda arah: gunungnya selalu di barat laut |

**Kapan.** Sore menjelang malam, sehari sebelum **Pesta Panen**. Padi sebagian sudah menguning.

**Mengapa tidak ada yang menolong.** Orang sekampung sedang di balai, menyiapkan pesta dengan gamelan yang keras. Damar sempat berteriak memanggil Bu Minah, dan Pak Jago yang menjelaskannya. Gamelannya memang terdengar sayup-sayup dari arah balai. Lampu rumah-rumahnya menyala, asap dapurnya naik, tetapi orangnya hanya kelihatan dari jauh: menari di balai, atau main layang-layang di sawah.

**Aturan rasa.** Hangat, sejuk, dan ramah. Ramainya di kejauhan, supaya halaman Nenek terasa sepi karena ditinggalkan dan bukan karena dunianya kosong. Tidak ada mobil dan tidak ada papan iklan. Satu-satunya papan yang asing adalah "DIJUAL".

**Hubungannya dengan tokoh.**

- Damar tinggal di kampung ini terus. Semua tetangga tahu ia merawat Nenek sendirian, dan ia tidak pernah minta tolong.
- Kirana pergi ke kota. Yang mengabari bahwa Nenek sakit adalah Bu Minah, bukan Damar.
- Ibunya Pak Surya, calon pembeli rumah, dulu tinggal di kampung ini.
- Pak Jago seharusnya menjadi pembawa acara Pesta Panen. Setiap tahun ia ditertawakan karena cuma ayam besi.

**Letaknya di berkas.** Semua angkanya di `Tools/denah.py` bagian "Kampung Lereng Jingga". Bentuknya di `Tools/buat_kampung.py`, susunannya di `village()` dalam `Tools/unreal/level.py`, dan yang bergerak di `RdtVillage.cpp`.

## 4. Cara main

### 4.1 Dua peran

| | Luar | Dalam |
|---|---|---|
| Sudut pandang | Dunia luas, rumah di tangan | Ruangan seukuran manusia |
| Gerak dasar | Jalan, lari, lompat pendek, panjat | Jalan, lari, lompat, berpegangan |
| Kekuatan | Miringkan, guncang, taruh, lempar pelan, ketuk | Nyalakan, buka, tarik, dorong, oper barang |
| Sifat permainan | Ruang, arah, waktu | Lompat, susun, rawat mesin rumah |

Pemain merasa lebih terhubung saat perannya berbeda, dan efeknya bisa diperkuat lewat waktu aksi serta arah ketergantungan [J1]. Karena itu arah ketergantungan sengaja dibolak-balik: kadang Luar menolong Dalam, kadang sebaliknya, kadang harus serentak.

### 4.2 Kontrol yang sekarang dipakai

Disusun ulang 26 Desember 2026. Patokannya kebiasaan game berdua di satu papan ketik: tiap pemain satu tangan untuk jalan dan satu untuk aksi, dan tombol stik mengikuti kebiasaan umum (A untuk lompat).

| Aksi | Damar, papan ketik | Kirana, papan ketik | Stik (keduanya) |
|---|---|---|---|
| Jalan | Panah | WASD | Stik kiri |
| Lompat | Enter | Spasi | A / silang |
| Pakai, tembak | P | E | Y / segitiga (tembak: RT) |
| Miringkan rumah | Tahan Shift kanan + panah | - | Tahan LT, lalu stik kanan (Damar) |
| Berpegangan | - | Shift kiri | RT (Kirana) |
| Kamera | `,` dan `.` | Z dan C | Stik kanan |
| Lewati percakapan | Backspace | Q | B / lingkaran |
| Tanya Pak Jago | H | H | - |
| Jeda | Esc | Esc | Start |

- **Semua tombol bisa diganti** di "Ganti tombol", dari menu awal, menu jeda, atau Pengaturan. Tiap pemain punya lembarnya sendiri. Kalau tombolnya sudah dipakai, keduanya ditukar.
- Sebelum main ada kartu "Siapa pegang apa?" untuk menukar pemain dan alatnya.
- Kalau satu orang memakai stik, orang yang satunya boleh memakai seluruh papan ketik.
- Tulisan petunjuk di layar mengikuti tombol yang sedang dipakai, termasuk ikon Xbox atau PlayStation.

### 4.3 Dua macam miring

- **Miring halus:** analog, maksimum 35 derajat ke segala arah, selama rumah dipegang. Benda meluncur. Pemain Dalam terdorong tetapi tetap berdiri.
- **Guling:** tepat 90 derajat, hanya saat rumah ditaruh di dudukan (tunggul, meja, batu datar). Dinding jadi lantai. Pada bab awal hanya ada dua posisi, yaitu tegak dan guling kanan.

Pelajaran dari *The Plucky Squire*: mekanik memiringkan buku dipuji sebagai ide, tetapi dikritik karena jarang dipakai [W1], sulit dikendalikan [W2], dan bendanya hanya bergerak di jalur tetap [W3]. Jadi di sini miring dipakai di setiap bab, analog, dan mempengaruhi hampir semua benda.

### 4.4 Pola teka-teki

Setiap mainan baru melewati lima langkah: **Kenal, Pakai, Gabung, Balik, Pamer.** Pada langkah Balik, cara yang tadi berhasil kini berakibat lucu dan pemain harus memikirkan ulang.

Setiap teka-teki wajib lolos empat tes:
1. **Dua kunci:** tidak bisa selesai oleh satu pemain.
2. **Satu detik:** akibat dari aksi terlihat di layar pasangan dalam satu detik.
3. **Tidak menunggu:** pemain yang belum mendapat giliran punya sesuatu untuk disiapkan.
4. **Gagal lucu:** kegagalan menghasilkan kejadian lucu, lalu main lagi dalam dua detik.

### 4.5 Petunjuk tanpa menggurui

Pemain bertanya kepada rumah dengan mengetuk tiga kali. Petunjuk bertingkat:
1. Rumah berderit ke arah benda penting.
2. Lampu di dekat benda itu berkedip.
3. Foto di dinding berubah dan menampilkan gambar solusi.

Rumah tidak memberi petunjuk tanpa diminta. Setelah tiga menit tanpa kemajuan, ia hanya batuk pelan sebagai tawaran. Petunjuk bertingkat termasuk prinsip utama dalam desain fiksi interaktif [J14].

### 4.6 Kalau kemampuan pemain tidak setara

- Pemain memilih sendiri siapa yang mulai di Dalam. Sisi Luar lebih ringan dalam urusan lompat-melompat.
- Pemain Dalam selalu bisa berpegangan, sehingga pasangan yang ceroboh tidak membuatnya terus jatuh.
- Bantuan opsional per pemain: lompatan lebih jauh, miring lebih lambat, sasaran lebih besar. Bantuan ini tampak sebagai bagian dari cerita, yaitu "rumah sedang berbaik hati".

Studi kecil menyarankan penyeimbangan yang menyatu dengan permainan dan tetap memberi pemain kendali [J13]. Tesis lain, dengan 10 pasangan, mencatat bahwa pemain yang lebih mahir menanggung beban menjelaskan [J12]. Itu sebabnya petunjuk datang dari rumah, bukan hanya dari pasangan.

## 5. Daftar bab

> Rancangan cerita utuh yang berlaku ada di [cerita-lengkap.md](cerita-lengkap.md), dengan peta produksi di [rencana-6-bab.md](rencana-6-bab.md). Dokumen rancangan ini adalah catatan awal dan bagian ceritanya bisa sudah kedaluwarsa.

Album di dalam game punya tujuh halaman: Pembuka dan enam bab. Pembuka dan Bab 1 bisa dimainkan. Halaman lain sudah ada di album dengan tanda "sedang dijahit" dan belum punya isi.

### 5.1 Lama main yang dituju

Angka ini ditetapkan pemilik game untuk **satu bab**:

| Cara main | Lama |
|---|---|
| Santai, mengikuti cerita | 1,5 sampai 2 jam |
| Menjelajah dan mencari semua minigame | 2 sampai 2,5 jam |
| Sudah tahu alurnya dan main cepat | 1 sampai 1,5 jam |

Angka itu sejalan dengan *It Takes Two*. Toko resmi Hazelight menulis 1,5 sampai 3 jam per bab dan 12 sampai 16 jam untuk seluruh game [W11]. Liputan lain menyebut angka yang lebih kecil, yaitu sekitar satu jam per bab [W12], atau sekitar 13 jam 42 menit untuk cerita utama dan 21 jam 18 menit untuk semuanya [W13].

### 5.2 Isi tiap bab

Setiap bab adalah **satu kenangan dengan dua versi**: versi Damar di luar dan versi Kirana di dalam. Setiap bab punya mainan, suasana, dan bos sendiri.

| Bab | Dunia luar (Damar) | Tempat Kirana | Mainan baru | Pertanyaan ceritanya |
|---|---|---|---|---|
| Pembuka: Rumah yang Ngambek | Halaman Nenek | Ruang tamu, ukuran normal | Miring halus | Kuncinya patah, Kirana terkurung di dalam, pembeli datang besok pagi |
| 1: Kaleng Biskuit | Halaman, lembah, gua mata air, kampung, langit, dan kebun samping | Dapur, ruang tangga, loteng, gudang, lalu ruang keluarga raksasa saat ia sebesar kancing | Jembatan, air, balon, ukuran mungil | Kunci cadangannya di pohon baikan, dan harus diambil berdua |
| 2: Kapal Selam Selokan | Selokan saat hujan besar | Kamar mandi, dalam pipa, lalu keluar lewat saluran air | Menyelam, udara, gelembung | Kenapa Kirana tidak pernah tahu Nenek sakit? |
| 3: Pasar Malam Kertas | Pasar malam | Kamar mainan yang berubah jadi pasar malam mini, lalu keduanya **tertukar** | Gambar jadi benda | Bermain lagi seperti waktu kecil |
| 4: Angkot Keroncong | (Damar di dalam, ruang musik) | **Di luar**: jalan kota, memikul rumah | Irama dan ketukan | Kirana memikul, Damar yang terguncang |
| 5: Layangan Badai | Lereng gunung berangin | Loteng, lalu di atas layangan | Angin, cahaya dan bayangan | Dua rahasia yang Nenek minta mereka simpan |
| 6: Rumah Boneka | Puncak bukit | Kamar Nenek dan rumah boneka, lalu puncak bukit bersama Damar | Saling memegang dunia | Dijual atau dijaga? |

Jadi Kirana tidak tinggal di ruang yang sama. Ia mendapat tempat baru di setiap bab, dan di Bab 4 ia yang berada di luar.

### 5.3 Bos tiap bab

Bos di game ini adalah perasaan yang harus ditenangkan, bukan musuh yang harus dibunuh. Polanya diambil dari pengamatan atas bos *It Takes Two*: satu pemain membuka kelemahan, yang lain menyelesaikannya, dalam dua sampai tiga fase [W14]. Sutradaranya juga menyebut bos dan mekanik dirancang bersama [W15].

| Bab | Bos | Yang membuatnya marah | Cara menenangkan |
|---|---|---|---|
| 1 | **Oyen, si penagih kardus** | Kardus tidurnya dibuang Damar | Kelitik cakar, bola benang, lalu tuntun pulang dengan lagu |
| 2 | **Raja Sumbat**, gumpalan rambut dan sabun di saluran air | Semua yang tidak pernah dibicarakan menumpuk di pipa | Damar mengatur arus dari luar, Kirana menarik simpulnya satu per satu |
| 3 | **Ondel-ondel kertas** yang melipat dirinya makin besar | Ia tidak mau pesta selesai | Damar menggambar pasangan untuknya, Kirana membuka lipatannya |
| 4 | **Angkot ugal-ugalan**, duel irama | Kaset lagunya kusut | Kirana menjaga langkah, Damar memutar pita kaset pada ketukan yang sama |
| 5 | **Naga layangan**, dijahit dari dua rahasia | Kedua benangnya ditarik ke arah berlawanan | Masing-masing membacakan rahasianya, lalu menggulung benang bersama |
| 6 | **Rumah itu sendiri**, pukul 08.00 | Takut kosong | Tidak bisa dikalahkan. Selesai dengan satu pilihan yang ditekan bersamaan |

Bos Bab 1 sudah dibuat. Yang lain masih rancangan.

**Ide khas tiap bab**
- **Bab 2:** Luar menutup jendela dari luar dengan daun, Dalam memompa udara. Kalau rumah terbalik, udara pindah ke lantai dan Dalam berjalan di langit-langit.
- **Bab 3:** Luar menggambar di kertas lalu menyelipkannya lewat jendela. Di dalam, gambar itu jadi benda karton yang bisa dipakai. Gambar jelek tetap berfungsi, hanya jalannya pincang.
- **Bab 4:** Luar mengetuk dinding sebagai drum, Dalam memainkan alat musik. Gerak yang serempak dengan tujuan bersama meningkatkan kerja sama di penelitian [J5], jadi bab ini ditempatkan tepat setelah peran tertukar, saat hubungan tokoh mulai membaik.
- **Bab 5:** arah matahari masuk lewat jendela mengikuti posisi rumah. Luar memutar rumah untuk menyapu cahaya, Dalam memantulkannya dengan cermin.
- **Bab 6:** apa pun yang dilakukan pemain pada rumah boneka terjadi pada dunia pasangannya. Bagian ini sengaja pendek supaya tidak membingungkan.

Kebaruan terbukti memprediksi kepuasan dan komitmen pemain secara terpisah dari kebutuhan psikologis lain, dalam survei 390 pemain [J3]. Karena itu tiap bab membawa mainan baru, tetapi aturan intinya tidak berubah agar tidak memusingkan.

### 5.4 Luas peta

Tidak ditemukan ukuran peta *It Takes Two* yang resmi. Yang terbaca dari daftar babnya: tujuh bab itu terjadi di satu rumah dan halamannya, dan terasa luas karena tokohnya seukuran boneka [W16]. Cara yang sama dipakai di sini. Ruang keluarga Nenek yang hanya 12 x 5 meter menjadi 120 x 50 meter bagi Kirana yang mengecil sepuluh kali, dan setiap perabot menjadi tempat.

## 6. Bab 1 secara rinci: Kaleng Biskuit

Bab 1 punya sepuluh bagian: Lemari Jembatan, Tangga Ambruk, Kincir Ompong, Mata Air Kakek, Keran dan Kincir, Titipan Tetangga, Sup Wangi, Balon Kompor, Kecil Hati, dan bos Oyen (Raja Kardus). Bagian yang ditambahkan belakangan dijelaskan di akhir bagian ini dan di `rencana-6-bab.md`.

### Bagian 1. Lemari Jembatan (miring)
- **Masalah:** lantai runtuh selebar 3 meter. Kirana hanya bisa melompat 2 meter.
- **Solusi:** Damar memiringkan rumah sampai lemari meluncur dan menyangkut di atas lubang. Kirana berpegangan, lalu menyeberang.
- **Cara pemain paham sendiri:** toples yang ringan meluncur lebih dulu pada miring kecil, sehingga arah dan akibatnya terbaca.
- **Gagal lucu:** miring terlalu cepat membuat lemari lewat dan menabrak dinding.

### Bagian 2. Keran dan Kincir (air)
- **Masalah:** gerbang digerakkan kincir, tetapi salurannya kering.
- **Solusi:** Kirana memasang gagang dan membuka keran, lalu naik ke meja. Damar memiringkan rumah supaya air tumpah dan memutar kincir.
- **Gagal lucu:** kalau Kirana tidak naik ke meja, ia hanyut dan mendarat di saku Damar.

### Bagian 3. Kecil Hati (ruang raksasa dan kebun)
Oyen marah karena kardus tempat tidurnya dibuang Damar, lalu mengejarnya ke kebun samping. Kirana terlempar, mereka bertengkar lagi, dan Kirana "kecil hati" dalam arti sebenarnya: ia mengecil sampai sebesar kancing. Dapur dan ruang keluarga menjadi dunia raksasa.

Bagian ini terbuka. Empat kenangan boleh dikerjakan dengan urutan bebas. Setiap kenangan punya benda di kebun dan pasangannya di dalam rumah, dan memberi satu **kancing hati**.

| Di kebun (Damar) | Di ruang raksasa (Kirana) | Kerja samanya |
|---|---|---|
| Ayunan | Piring lampu yang tergantung | Ayunan Damar mengayunkan piring. Kirana melompat saat jaraknya pas, Damar menahan ayunan di udara |
| Sumur | Perahu kertas | Damar memutar engkol supaya air naik. Kirana berlayar dan mencabut sumbat |
| Sepeda Kakek | Mobil rel menuju helm kuning | Kayuhan Damar menjadi tenaga mobil. Kirana memindahkan wesel dan mengerem |
| Kandang ayam | Gambang dan celengan | Lagu Kirana membuat Bu RT, Bu RW, dan Bu Lurah mau dituntun Damar ke kandang |

Tambahan yang tidak wajib: bantal pantul, 12 manik kenangan (6 di kebun, 6 di dalam), kamera tua Kakek, dan kotak foto.

### Bagian 4. Bos: Oyen si penagih kardus
- **Ancamannya nyata:** Oyen tumbuh dalam tiga sentakan saat muncul, paling besar 3,4 kali ukuran aslinya, dan menciut tiap ditenangkan. Langitnya ikut keruh. Damar punya raut takut sendiri, gemetar, dan jantungnya terdengar. Kamera menoleh sendiri ke arah Oyen saat ia meraung dan bersiap menerkam, kecuali pemain sedang memutar kamera.
- **Fase 1, cakar:** Oyen berdiri dan merogoh rumah. Kirana menghindari bayangan cakar sampai cakarnya nyangkut, lalu mengelitiknya. Pada saat yang sama Damar mengelusnya.
- **Fase 2, terkam:** Damar menyingkir saat pantat Oyen bergoyang. Oyen lalu mengintip lewat jendela. Damar memiringkan rumah supaya bola benang menggelinding, Kirana menendangnya tepat saat segaris dengan mata Oyen. Layar Kirana memperlihatkan muka Oyen, dan layar Damar memberi tahu arah gulirannya.
- **Fase 3, pulang:** Kirana memainkan gambang dan Damar menuntun Oyen pelan-pelan ke kardus. Lagu yang putus membuat Oyen berhenti.
- **Akhir:** Oyen tidur di kardus sungguhan. Kirana "berbesar hati" dan kembali ke ukuran semula. Oyen tidak pernah disakiti.

### Tingkat kesulitan (25 Desember 2026)

Pemain diharapkan gagal sekali atau dua kali, paham sebabnya, lalu berhasil. Gagal tidak pernah mengulang lebih dari beberapa detik.

| Bagian | Yang dibuat lebih menantang |
|---|---|
| Kincir | Tali baling-baling butuh dua tembakan. Sesudah yang pertama, gagaknya curiga dan pulang, jadi harus dipancing lagi. Teratai menutup lebih cepat dan batang hanyut lebih gesit |
| Sup | Lagu jamur mulai dari empat nada. Daun jeruk empat lembar dan makin berayun. Arah mengaduk berbalik tiga kali, dan api yang kepanasan memundurkan supnya |
| Balon | Delapan belas cincin dan enam gagak. Kurang dari sembilan cincin berarti terbang memutar lagi, paling banyak dua kali, dengan cincin yang makin mudah |
| Bos Oyen | Empat kelitikan dan empat bola benang. Oyen memancing: ia memukul dua atau tiga kali sebelum cakarnya tersangkut, dan menerkam dua kali berturut-turut |

### Foto berdua
Tombol `F` (atau panah atas di stik) membuka tempat foto sejak rumah sudah dijunjung, asalkan tidak ada adegan. Kamera tua Kakek di kebun dan kotak foto di ruang raksasa membuka hal yang sama.
- Empat jepretan, enam gaya untuk tiap tokoh: dua jari, rangkul, lompat, ngambek, heboh, sok keren.
- Enam latar. Dua terbuka sejak awal, empat dibuka oleh kancing hati. Di latar "Di telapak tangan", Kirana yang mungil berdiri di tangan Damar.
- Hasilnya satu strip foto PNG di `Saved/Foto`.

### Perluasan Bab 1 (24 Desember 2026)

Dasarnya umpan balik pengguna setelah main sendiri: Damar terasa cuma berjalan sambil menggoyang rumah, ruang Kirana terlalu sempit, dan Bab 1 harus paling sedikit 30 menit. Patokannya sekarang: **di setiap bagian, kedua tokoh punya sesuatu untuk dijelajahi sendiri, dan tiap penjelajahan butuh satu bantuan dari dunia sebelah.**

**Alat Damar**

| Alat | Cara kerjanya |
|---|---|
| Taruh rumah (`P`) | Rumah diletakkan di batu ceper. Damar bebas: jalan lebih cepat, lompat lebih tinggi, memanjat. Kirana bebas di dalam karena lantainya tenang |
| Panjat | Sulur dan tangga di dinding tinggi. Dekati sambil maju |
| Ketapel Kakek | Tanpa rumah, `IJKL` membidik dan `P` menembak. Bisa menembak benda di luar, dan bisa menembak **rumahnya** |
| Putar badan | Selama Kirana di gudang, rumah di tangan Damar ikut berputar bersama kameranya. Cahaya yang masuk ke gudang ikut bergeser |
| Kentongan | Tiga kentongan berwarna di pagar. `P` memukul yang terdekat |

**Alat Kirana**

| Alat | Cara kerjanya |
|---|---|
| Loteng, 20 x 11 m | Naik tangga tali di ruang tamu. Rumahnya lebih besar di dalam daripada di luar, dan mereka berdua membahasnya |
| Gudang bawah, 24 x 10 m | Turun lewat pintu lantai dapur. Hanya ada satu sinar dari jendela kecil, dan arahnya ditentukan Damar |
| Payung Nenek | Tahan `Spasi` di udara untuk melayang. Di dapur, payungnya dibalik menjadi mangkuk untuk menangkap daun |
| Kaca pembesar Kakek | Di jendela bundar loteng. Kirana mengarahkan sinar matahari ke lembah |

**Urutan baru**

1. **Jembatan.** Tidak berubah.
2. **Kincir (sudah bisa dimainkan).** Kincirnya kehilangan tiga bilah dan tiga pasak. Damar menaruh rumah di tunggul, lalu turun ke lembah sungai di selatan halaman. Kirana naik ke loteng, bengkel lama Kakek.
   - Damar menembak ayam atap dengan ketapel. Getarannya menjatuhkan peti Kakek di loteng, dan isinya kaca pembesar.
   - Kirana memasangnya di jendela bundar dan mengarahkan cahaya matahari ke lembah. Kaca pembesar ini menggantikan teropong: ia tidak hanya menandai benda, ia mengubah dunia di luar.
   - Bilah pertama tergantung di pohon mati dan dijaga gagak. Cahaya memancing gagaknya pergi, baru batu Damar bisa memutus talinya.
   - Bilah kedua ada di atas tebing. Teratai hanya mekar selama disinari, lalu Damar memantul di jamur, memanjat sulur, dan pulang lewat tali luncur.
   - Bilah ketiga ada di pulau batu dan digigit kuncup teratai raksasa. Damar menumpang batang hanyut, tetapi kuncupnya hanya lepas selama Kirana menyinarinya. Tidak ada bilah yang bisa diambil Damar sendirian.
   - Kirana mencari tiga pasak dengan memanjat tumpukan barang, titian, dan ayunan di loteng.
   - Baru setelah itu keran dan tuang air.
   - Lompatan ke pijakan sempit dibantu sedikit di udara. Tercebur hanya mengembalikan Damar ke pijakan terakhir.
3. **Keran.** Tidak berubah. Begitu Damar mendekati gerbang, kabut turun dan jalannya hilang.
4. **Sup Wangi (sudah bisa dimainkan).** Kakek dulu pernah nyasar di kabut yang sama, dan pulang mengikuti bau sup Nenek. Kirana yang punya ide memasaknya. Tiga bahan:

| Bahan | Penjelajahnya | Bantuan dari dunia sebelah |
|---|---|---|
| Garam di gudang bawah | Kirana melayang dengan payung di atas jamur yang mekar kena cahaya | Damar memutar badan supaya sinarnya pindah dari jamur ke jamur |
| Sereh di rak tinggi gudang | Damar menaruh rumah, lalu mengulangi lagu tiga warna di kentongan. Tiap lagu yang benar menumbuhkan satu anak tangga jamur | Hanya Kirana yang melihat dan mendengar jamurnya menyanyi, jadi ia harus menyebutkan urutannya |
| Tiga daun jeruk | Damar menggoyang pohon, lalu menaruh mulut cerobong tepat di bawah daunnya | Di dalam, daun itu sebesar karpet. Kirana menangkapnya dengan payung terbalik |

   Lalu memasak: Kirana memasukkan bahan dan mengipas api, Damar mengaduk dengan menggoyang rumah melingkar. Selama memasak, miringnya dibatasi 7 derajat supaya Kirana tidak meluncur. Kabutnya pergi mengikuti wangi, dan untuk pertama kali Damar mengaku pernah memasak sup ini sendirian untuk Nenek.
5. **Balon Kompor (sudah bisa dimainkan).** Uap supnya meniup selimut perca Nenek keluar dari cerobong sampai jadi balon. Damar bergelantungan di bawah rumah, berayun lewat cincin wangi, dan melempar jeruk ke gagak yang mematuk selimut. Kirana mengipas api dan menutup jendela yang terbuka kena angin. Tidak ada cara kalah: kalau apinya kecil, balonnya hanya turun lebih rendah. Mendarat di halaman, dan Oyen terbangun karena mencium bau sup.
6. **Kecil Hati**, 7. **Bos Oyen.** Tidak berubah.

Yang dipangkas dari rancangan awal: ikan di kolam soang, panci di loteng, dan rumah pohon. Alasannya, tiga bahan yang masing-masing punya cara main baru lebih baik daripada lima yang mirip.

**Pak Jago, bahasa, dan penunjuk arah**

- **Pak Jago**, ayam penunjuk angin di atap, adalah penengah. Di akhir Bab 1 terbuka bahwa yang bicara lewat dia adalah rumahnya. Ia melihat luar dan dalam sekaligus, memberi petunjuk bertingkat kalau pemain lama tidak maju, dan bisa ditanya kapan saja.
- Semua dialog memakai bahasa sehari-hari, paling banyak tiga baris di kotak kecil.
- Setiap misi dimulai dari alasan di cerita: sesuatu terjadi, salah satu tokoh punya ide, baru tujuannya muncul.
- **Teka-teki tidak dijawabkan** (26 Desember 2026). Tulisan tugas menyebut tujuannya, bukan caranya. Dialog hanya berisi pengamatan ("Kok nggak jalan?"), bukan perintah. Reaksi yang menjelaskan baru keluar setelah pemain melakukannya. Pak Jago diam sampai ditanya: tanya pertama memberi arah, tanya kedua memberi cara dan panah. Keseringannya bisa diubah di pengaturan.
- Panah kuning tanpa ditanya hanya untuk pindah ke tempat baru: mendekati rumah di awal, lewat gerbang, jalan ke rumah tetangga, dan lari ke kebun. Pemain yang menyimpang di bagian itu ditegur dengan lucu.

**Menu, pembuka, dan cutscene**

- Menu awal: Lanjutkan, Main Baru, Pilih Bab, Pengaturan, Keluar. Di tengah permainan `Esc` membuka jeda, bukan membuang kemajuan.
- Setiap bagian adalah titik simpan.
- Adegan pembuka memakai satu layar penuh. Saat rumahnya menyusut, layarnya terbelah dua untuk pertama kali: itulah momen kedua saudara benar-benar terpisah.
- Semua adegan bisa dilewati, dan tidak ada yang lebih dari 75 detik.

### Perbaikan gua, sumur, lembah, dan perkenalan tokoh (26 Desember 2026)

Dasarnya umpan balik pengguna: mekanik sumur, gua, dan lembah tidak jelas dan terasa bisa dilewati, dan ada tokoh yang muncul tanpa dikenalkan.

- **Rakit di sumur.** Dulu balok yang mengganjal patah sendiri sesudah 9 detik, jadi pemain bisa diam saja sampai atas. Sekarang airnya menunggu. Satu orang hanya bisa memiringkan rakit. Rakitnya baru bergeser kalau Damar dan Kirana berat ke sisi yang sama, dan mengerem begitu salah satu kembali ke tengah. Balok pertama adalah tempat belajar yang aman. Gambar sumur dari samping sekarang tampil di kedua layar, dengan titik hijau untuk Damar dan kuning untuk Kirana.
- **Gua.** Adegan pembukanya memperlihatkan sebab dan akibat dalam dua layar: Kirana bergeser, lorinya melaju. Kelelawar datang lebih cepat (1,1 detik gelap), jadi bagian itu tidak bisa ditembus dengan berlari.
- **Lembah.** Adegan pertama memperlihatkan ketiga bilah dan penghalangnya, tanpa menyebutkan caranya. Adegan kedua memperlihatkan cahaya kaca pembesar membuka satu bunga.
- **Aturan perkenalan.** Tokoh diberi kartu nama dan satu alasan untuk dipedulikan **sebelum** ia dibutuhkan. Pak Jago: dibuat Kakek dari kaleng kerupuk, teman ngobrol Nenek tiap pagi, dan ia yang menyampaikan janji Kakek tentang ukuran rumah. Mbok Jum: ayam pertama Nenek, budek, tiap sore menunggu jagung di batang pohon, dan belum ada yang memberitahunya bahwa Nenek tidak akan datang. Kirana berjanji membawakan jagungnya, dan di penutup bab janji itu disebut lagi.

### Lama main sekarang dan jarak ke target

**Bukti dari manusia:** satu sesi pengguna, 24 Desember 2026. Pembuka selesai dalam 91 detik. Bab 1 belum pernah ditamatkan dan ditinggalkan empat kali.

**Pemain otomatis** tidak pernah salah dan tidak pernah mencari, jadi angkanya bukan waktu manusia. Sebelum perluasan ini ia menamatkan Pembuka dan Bab 1 dalam 384 detik. Dengan bagian Kincir, Sup Wangi, Balon Kompor, dan semua adegan, angkanya 649 detik (diukur 25 Desember 2026). Kalau manusia butuh 2,5 kali lebih lama, itu kira-kira 27 menit, sedikit di bawah target 30 menit. Pengali itu tebakan, belum diukur.

Minigame berdua yang masih direncanakan: Petak Umpet Jendela, Kelereng Miring, Balap Perahu Kertas, dan Tebak Lagu Gambang. *It Takes Two* punya 25 minigame yang semuanya boleh dilewati [W17].

## 7. Fisika

**Prinsip: konsisten dan mudah ditebak lebih penting daripada realistis.**

1. **Pakai fisika ukuran manusia di dalam rumah.** Dalam percobaan VR dengan 84 orang, saat pemain dikecilkan sepuluh kali, sebagian besar menganggap fisika ukuran normal lebih realistis daripada fisika yang benar secara ilmiah [J6]. Jadi benda di dalam rumah jatuh dengan gravitasi biasa.
2. **Tiga kelas berat yang bisa dihafal.** Pemain belajar "sendok dulu, kursi kemudian, lemari terakhir".

| Kelas | Contoh | Mulai meluncur | Gesekan awal |
|---|---|---|---|
| Ringan | Sendok, toples, buah | 8 derajat | 0,14 |
| Sedang | Kursi, panci isi | 18 derajat | 0,32 |
| Berat | Lemari, tungku lepas | 28 derajat | 0,53 |

   Angka gesekan dihitung dari tangen sudut luncur. Nilai akhirnya disetel lewat uji main.
3. **Benda kunci dibuat aman.** Benda yang dibutuhkan teka-teki bergerak pada sumbu yang dibatasi dan kembali ke tempatnya kalau tersangkut. Benda hiasan bebas berantakan.
4. **Lentur sedikit.** Panci dan sofa memipih sedikit saat mendarat. Lenturan kecil dinilai sama masuk akalnya dengan gerak asli dalam percobaan bola memantul [J7].
5. **Air bukan simulasi cairan.** Air adalah satu nilai ketinggian dengan permukaan yang ikut miring, sedikit terlambat, dan mengapungkan benda ringan.
6. **Panas adalah satu nilai dari 0 sampai 1.** Ia mempengaruhi daya angkat, uap di kaca, dan warna cahaya.
7. **Maksimum sekitar 25 benda bergerak per ruangan** sebagai batas awal, lalu disesuaikan dari pengukuran.

## 8. Detail kecil yang membuat dunia terasa hidup

**Hubungan dua dunia**
- Mata raksasa Damar muncul di jendela saat ia mengintip. Kirana bisa melambai, dan Damar melihat lambaian kecil itu dari luar.
- Saat Damar berlari, piring bergetar dan lampu gantung berayun mengikuti langkahnya.
- Saat Damar diam lama, ia mengantuk dan dengkurannya menggetarkan gelas.
- Hujan di luar membasahi kaca. Kalau jendela dibuka, lantai basah dan licin.
- Masakan Kirana keluar sebagai asap cerobong, dan warga di luar berkomentar soal baunya.
- Kalau rumah ditaruh terbalik, terdengar teriakan kecil dari dalam.

Pemain yang dunianya terpisah lebih terhubung lewat usaha yang terlihat dan gangguan yang jenaka dari pasangan. Itu saran dari studi dengan 88 peserta [J2].

**Ingatan rumah**
- Bingkai foto yang miring tetap miring sampai ada yang meluruskannya.
- Barang yang pecah ditambal dan tetap terlihat tambalannya sampai akhir game.
- Tinggi badan kedua tokoh tergores di kusen pintu. Goresannya bertambah tiap bab.
- Gambar buatan pemain di Bab 3 tertempel di kulkas sampai tamat.

**Saling jahil**
- Damar bisa mengguncang rumah. Kirana bisa membalas dengan melempar kaus kaki lewat jendela.
- Setelah tiga kali dijahili, rumah membela yang lemah dengan menyemprot air atau menutup pintu.

**Sentuhan Indonesia**
- Kaleng biskuit berisi alat jahit, kalender toko, kipas angin yang menggeleng, tudung saji, setrika arang, dan gantungan kunci dari tempat wisata.
- Angkot, pasar malam, layang-layang, dan hujan sore sebagai panggung, bukan pajangan.

## 9. Suara dan getaran

**Stik pemain Luar adalah rumahnya.** Setiap langkah, lompatan, dan benda jatuh di dalam terasa sebagai getaran di tangan pemain Luar. Pemain Dalam merasakan langkah Damar sebagai getaran berat. Ini fitur khas yang murah dibuat dan sesuai dengan judulnya.

- **Suara benda dibuat realistis walaupun gambarnya bergaya.** Perancang suara *Untitled Goose Game* memakai cara ini supaya pemain merasa memegang benda sungguhan [W4].
- **Suara tergantung permukaan.** Tim *Unpacking* merekam benda di setiap jenis permukaan [W5]. Versi hemat untuk game ini: lima bahan (kayu, keramik, logam, kain, kaca) dikali empat kejadian (ambil, taruh, geser, bentur), jadi 20 kelompok suara.
- **Suara menembus dinding.** Suara Damar terdengar berat dan teredam dari dalam. Suara Kirana terdengar kecil dan cempreng dari luar.
- **Satu lagu, dua aransemen.** Di dalam terdengar seperti kotak musik, di luar dimainkan lengkap. Keduanya berjalan serempak, dan nadanya goyah sedikit saat rumah miring.
- **Umpan balik mengikuti keberhasilan.** Dalam percobaan dengan 1.699 peserta, umpan balik yang bergantung pada keberhasilan menaikkan motivasi, sedangkan efek yang sekadar dibesar-besarkan menurunkannya [J4]. Jadi efek besar disimpan untuk teka-teki yang selesai.

- **Yang sudah ada:** semua suara sekarang dibuat dengan sintesis. Belum ada rekaman pengisi suara dan musik penuh.
- **Suara khas tiap tokoh.** Sejak 26 Desember 2026 semua kalimat diucapkan, kata demi kata, oleh mesin bicara buatan sendiri (`buat_bicara.py`). Hasilnya terdengar seperti boneka bersuara, bukan seperti manusia. Rekaman pengisi suara menggantikannya kalau berkasnya ada.

| Tokoh | Suaranya | Arahan untuk pengisi suara |
|---|---|---|
| Damar | Rendah, serak, malas, turun di akhir kalimat | Kakak yang capek tapi sayang. Menggerutu dulu, baru membantu |
| Kirana | Tinggi, cepat, jernih, naik di akhir kalimat | Adik yang cerewet dan gampang heboh. Kalau sedih, tiba-tiba pelan |
| Pak Jago | Sengau, cempreng, bergema seperti kaleng | Pembawa acara kampung yang sok tahu. Melafalkan kata penting terlalu keras |
| Nenek | Pelan, hangat, sedikit bergetar | Seperti membacakan surat sambil tersenyum |

**Pak Jago terlihat, dan rumahnya selalu sama.** Ia tinggal di atap sebagai penunjuk angin, jadi Damar selalu bisa melihatnya. Untuk Kirana, ia menjulurkan kepala dari plafon (atau dari jendela di ruang raksasa) selama bicara, lalu masuk lagi. Ia tidak pernah muncul begitu saja di udara.

## 10. Grafik

**Gaya: diorama buatan tangan.** Kayu, kain, kertas, dan cat yang terlihat sapuannya. Gaya ini menutupi keterbatasan jumlah aset dan cocok dengan tema rumah kecil.

- **Skala terbaca lewat fokus kamera.** Keburaman yang bertingkat membuat pemandangan terlihat seperti miniatur [J9], dan arah gradasinya penting [J10]. Di sisi Luar, rumah diberi latar buram saat dilihat dekat sehingga terasa mungil. Di sisi Dalam, hampir tidak ada buram sehingga ruangan terasa seukuran asli.
- **Matahari ikut bergerak.** Berkas cahaya dari jendela menyapu lantai saat rumah dimiringkan. Ini indah, sekaligus memberi tahu pemain Dalam arah miringnya.
- **Warna per bab.** Dapur kuning tomat, kamar mandi hijau toska, kamar mainan merah muda, ruang musik ungu malam, loteng jingga debu, kamar nenek putih pagi.
- **Debu, uap, dan remah** jatuh mengikuti arah gravitasi di dalam rumah.
- **Tampilan layar dijahit dari kain perca.** Kotak dialog, label, dan tombol tampak seperti jahitan, dengan huruf "Perca" yang dibuat khusus untuk game ini. Titik huruf i berbentuk rumah. Kotak Damar bertepi batik, kotak Kirana bertepi rajutan, sehingga pembicaranya langsung terbaca.
- **Benda penting dikenali dari bentuk dan gerak kecil**, bukan hanya dari warna atau garis kuning.

**Alur Blender**
- Semua ruangan dibangun dari potongan modular dengan kisi 1 meter.
- Rumah sebesar koper adalah versi sederhana dari model yang sama dengan skala 1:20. Rumah 12 meter menjadi 60 sentimeter, sehingga bentuk luar dan dalam selalu cocok.
- Satu lembar tekstur bersama untuk kayu, dinding, dan logam, supaya hemat dan seragam.

## 11. Kamera dan kenyamanan

Kamera adalah risiko terbesar untuk rasa pusing, jadi aturannya ketat.

- Pada miring halus, kamera Dalam hanya ikut miring 30 persen dari sudut sebenarnya. Ada pilihan 0 persen.
- Pada guling 90 derajat, kamera berputar sekali selama 0,35 detik. Ada pilihan potong langsung tanpa putaran.
- Kamera Luar tidak pernah ikut miring.
- Di layar yang lebih sempit daripada 16:9, sudut pandang dilebarkan supaya sisi kiri dan kanan tidak terpotong.
- Guncangan layar kecil secara bawaan dan bisa dimatikan.
- Layar dibagi kiri dan kanan. Garis pembatasnya adalah dinding rumah.

Dalam studi VR dengan 201 orang, putaran instan dan penyempitan pandangan masing-masing mengurangi mual, tetapi menggabungkan keduanya tidak menambah manfaat [J8]. Jadi game ini memakai satu cara saja, yaitu potong langsung. Bukti itu berasal dari VR, sehingga tetap harus diuji di layar biasa.

**Aksesibilitas:** tombol bisa diubah, tahan bisa diganti tekan sekali, teks percakapan, penanda selain warna, dan getaran bisa diatur.

## 12. Rancangan teknis (Unreal Engine 5.9)

### 12.1 Pendekatan yang dipertimbangkan

| Pendekatan | Kelebihan | Kekurangan |
|---|---|---|
| **A. Ruangan diam, arah gravitasi yang berubah** (dipilih) | Tabrakan stabil, cahaya bisa dipanggang, kamera mudah diatur | Benda perlu gravitasi khusus |
| B. Ruangan benar-benar diputar | Gravitasi biasa langsung berfungsi | Lantai bergerak membuat karakter dan benda bergetar |
| C. Ruangan mungil sungguhan di tangan Damar | Tembus pandang secara alami | Fisika pada benda sangat kecil sulit stabil |

Pendekatan A adalah keputusan penyusun rancangan karena pengguna menyerahkan urusan teknis. Fakta pendukung dari source UE 5.9 di komputer ini:
- `UCharacterMovementComponent::SetGravityDirection` tersedia dan bisa dipanggil dari Blueprint.
- Tiap benda fisika punya `GravityGroupIndex` (0 sampai 7).
- Pada kode yang diperiksa, engine hanya mengisi gravitasi untuk grup 0. Grup lain perlu diisi lewat C++.
- `ACharacter` punya `ReplicatedGravityDirection`, sehingga versi online di masa depan punya pijakan. Komentar di source menyebut arah gravitasi antara pemilik dan server tetap harus disinkronkan sendiri.

### 12.2 Susunan

- **Satu level, tiga tempat.** Halaman dan kebun, bagian dalam rumah (500 meter dari sana), dan ruang raksasa (skala 10 kali).
- **`UHouseStateSubsystem`** menyimpan keadaan rumah: miring, air, babak cerita, dan kenangan. Semua tempat hanya saling bicara lewat sini. Bab baru berarti menambah nilai baru, bukan membuat sistem baru.
- **`AHouseCarried`** adalah rumah di tangan Damar. Ia mengubah masukan stik menjadi nilai miring.
- **`RdtMemories`** berisi hitungan murni untuk ayunan, sumur, rel, ayam, dan Oyen. Karena tidak bergantung pada level, semuanya bisa diuji tanpa membuka game.
- **`ARdtGarden` dan `ARdtGiantRoom`** (`RdtPlaces`) menggerakkan benda di kebun dan ruang raksasa mengikuti hitungan itu.
- **`RdtChapters`** menyimpan daftar bab, suasana tiap bab, album, dan kemajuan pemain.
- **`FRdtPhoto`** mengatur foto berdua dan menyimpan strip fotonya.
- **`FRdtQuality`** menjaga kelancaran (lihat 12.5).
- **`RdtAutopilot`** memainkan seluruh cerita sendiri untuk pengujian.

### 12.3 Aturan gravitasi

- Arah gravitasi di dalam sama dengan arah bawah dunia yang diubah ke sumbu lokal rumah: `HouseRotation.UnrotateVector(FVector::DownVector)`.
- **Benda:** versi awal mematikan gravitasi bawaan dan memakai `AddForce` dengan mode percepatan. Benda dibangunkan saat miring berubah. Kalau hasilnya kurang stabil, pindah ke `GravityGroupIndex` 1 lewat C++.
- **Karakter saat miring halus:** gravitasi tetap ke lantai, ditambah dorongan ke arah miring. Ini menjaga kendali tetap enak.
- **Karakter saat guling:** panggil `SetGravityDirection` ke lantai yang baru.

### 12.4 Trik hemat

- Damar di jendela adalah model kepala raksasa di luar ruangan Dalam yang meniru posenya. Tidak perlu merender dunia dua kali.
- Kirana di jendela rumah kecil adalah model mungil yang meniru posenya.
- Matahari dalam ruangan adalah lampu sorot per jendela yang arahnya mengikuti rumah.

### 12.5 Performa

- Target: 60 fps pada 1080p split-screen di laptop pengembang (RTX 4060 Laptop, i7-13650HX, RAM 32 GB).
- **Lapis pertama:** resolusi dinamis bawaan mesin. Gambar dirender lebih kecil saat ramai, lalu dinaikkan TSR.
- **Lapis kedua:** `FRdtQuality`. Kalau GPU tetap melewati 16 milidetik, mutu cahaya dan bayangan turun setingkat demi setingkat, paling banyak tiga tingkat, dan tidak naik lagi selama permainan berjalan supaya tidak berkedip.
- **Setiap bab harus memuat dunianya sendiri.** Isi bab lain tidak boleh ikut dimuat, supaya game panjang tidak makin berat.
- Hasil pengukuran ada di `cara-bangun-dan-uji.md`.
- Liputan atas analisis Digital Foundry menyebut *Split Fiction* menghindari fitur UE5 terberat dan hasilnya mulus [W6].

### 12.6 Alat kerja

- Semua sistem dan teka-teki ditulis di C++. Model, tekstur, huruf, dan suara dibuat oleh skrip di `Tools`, jadi bisa dibangun ulang kapan saja.
- Proyek ini belum disimpan di Git. Sebaiknya memakai Git dengan LFS untuk aset. Sisa ruang drive E sekitar 68 GB, jadi pantau ukuran aset.

## 13. Tahap pengerjaan

**Tahap 0: Uji miring.** Satu ruangan kotak abu-abu, satu lemari, satu lubang, dan split-screen. Tanpa seni.
- Lulus kalau minimal dua dari tiga pasangan penguji menyelesaikan jembatan tanpa diberi tahu caranya, tidak ada yang mengeluh pusing setelah 10 menit, dan 60 fps tercapai.
- Kalau gagal, perbaiki kamera dan kontrol dulu. Jangan lanjut ke tahap berikutnya.

**Tahap 1: Bab 1 bisa ditamatkan.** Empat bagian dari jembatan sampai bos Oyen, dengan suara sementara. **Sudah lulus uji otomatis.**
- Baru benar-benar lulus kalau kedua pemain di tiap pasangan tertawa atau berseru minimal tiga kali, tidak ada yang menunggu lebih dari 15 detik, dan mereka mau main lagi dengan bertukar peran. **Uji main ini belum dilakukan.**

**Tahap 2: Bab 1 mencapai 1,5 sampai 2 jam.** Balon Kompor, Sup Wangi, babak kedua di setiap kenangan, dan empat minigame berdua. Ukur lamanya dengan minimal tiga pasangan pemain, bukan dengan pemain otomatis.

**Tahap 3: Keputusan.** Lanjut ke bab lain, kecilkan jadi game pendek, atau berhenti. Bab 2 sampai 6 tidak dikerjakan sebelum titik ini. Sebagai gambaran besarnya pekerjaan: studio pembuat *It Takes Two* berisi sekitar 60 orang [W18].

## 14. Supaya tidak cepat bosan

- Mainan baru di tiap bab dan peran yang tertukar di tengah game.
- **Main ulang dengan sisi sebaliknya:** mulai di posisi pasangan, sehingga tiap bab terasa berbeda.
- Banyak solusi untuk teka-teki yang memungkinkan, dan rumah mengingat cara yang dipakai.
- Foto Nenek dan minigame di tiap bab: Petak Umpet Jendela, Kelereng Miring, Masak Darurat, dan Balap Angkot.
- Rumah akhir yang berbeda untuk tiap pasangan, bisa difoto dan dibagikan.

*Split Fiction* dikritik satu ulasan karena nilai main ulangnya rendah [W7], jadi bagian ini adalah peluang pembeda.

## 15. Risiko

| Risiko | Dampak | Penanganan |
|---|---|---|
| Miring membuat pusing | Konsep gagal | Diuji paling awal di Tahap 0 |
| Pemain Luar bosan | Kerja sama timpang | Luar punya rintangan sendiri di setiap teka-teki |
| Benda fisika tersangkut | Teka-teki macet | Sumbu dibatasi dan kembali otomatis |
| Cakupan terlalu besar untuk tim kecil | Tidak pernah selesai | Berhenti dan menilai setelah satu bab. *Split Fiction* dikerjakan 80 orang [W8] |
| Game serupa muncul lebih dulu | Kurang unik | *Age Twisters* (2027) [W9] dan *It Takes Another Two* (2028) [W10] bertema keluarga, tetapi aturan intinya berbeda |

## 16. Keputusan penyusun yang boleh diubah

- Nama tokoh, Oyen, dan alasan rumah menyusut.
- Dibuat oleh satu orang atau tim sangat kecil.
- PC lebih dulu, dengan bahasa Indonesia dan Inggris.
- Split-screen satu PC sebelum online. Sebuah tesis menemukan manfaat main bareng di satu tempat cenderung berkurang saat main online dengan orang asing [J15].
- Semua angka di dokumen ini adalah titik awal untuk uji main.

## 17. Sumber

Jurnal dibaca dari abstraknya. Artikel web dibaca dari ringkasan pencarian, kecuali W8 yang halamannya dibuka.

**Jurnal dan tesis**
- [J1] [To Asymmetry and Beyond!](https://consensus.app/papers/details/w:417c0636-0d1b-4d5e-ae0f-a8a6ebfddc9b/?utm_source=claude_code) Harris dkk., 2019, CHI.
- [J2] [Asymmetric Gaming Further Apart](https://consensus.app/papers/details/w:3d838378-cee2-46b1-9089-90269cdf8ed2/?utm_source=claude_code) Gonçalves dkk., 2026, PACM HCI.
- [J3] [Exploration of Novelty as Part of the Player Experience](https://consensus.app/papers/details/w:ebb62e7c-9f70-4362-8ad8-7e5b39805611/?utm_source=claude_code) Kosa dkk., 2024, Interacting with Computers.
- [J4] [How does Juicy Game Feedback Motivate?](https://consensus.app/papers/details/w:a71c36fe-c9c8-4bd9-8964-55554f0aaf97/?utm_source=claude_code) Kao dkk., 2024, CHI.
- [J5] [Let's Dance Together](https://consensus.app/papers/details/w:23a53c43-69d4-4266-a2bf-f8aa43e829e6/?utm_source=claude_code) Reddish dkk., 2013, PLoS ONE.
- [J6] [The Plausibility Paradox for Resized Users](https://consensus.app/papers/details/w:8330112e-c89e-462f-a26e-a4e77d5b6729/?utm_source=claude_code) Pouke dkk., 2021, Frontiers in Virtual Reality.
- [J7] [Perceptual plausibility of exaggerated realistic motion](https://consensus.app/papers/details/w:51096e45-97aa-42f0-968b-2d3a5874c2f7/?utm_source=claude_code) Schmidt dkk., 2024, Cognition.
- [J8] [Field of View Restriction and Snap Turning](https://consensus.app/papers/details/w:579e51cc-5c6d-4b8a-a14c-24e28fc33e38/?utm_source=claude_code) Kelly dkk., 2024, IEEE TVCG.
- [J9] [Using blur to affect perceived distance and size](https://consensus.app/papers/details/w:bb000d04-ced9-4b2b-94b9-72e1af0cc591/?utm_source=claude_code) Held dkk., 2010, ACM Transactions on Graphics.
- [J10] [Blurring the boundary between models and reality](https://consensus.app/papers/details/w:5f17ec80-8651-441a-bb82-17403d83f8a5/?utm_source=claude_code) Meese dkk., 2023, PLoS ONE.
- [J11] [Pancultural nostalgia in action](https://consensus.app/papers/details/w:af9bcd26-394e-43b8-be4a-48e2a1e53f42/?utm_source=claude_code) Hepper dkk., 2024, Journal of Experimental Psychology: General.
- [J12] [The Role of Skill Disparities in Cooperative Gaming](https://consensus.app/papers/details/w:869e7241-3257-4886-aab9-403d51699921/?utm_source=claude_code) Weerakoon Achchige, 2026, tesis Tampere University.
- [J13] [The Trick is to Stay Behind?](https://consensus.app/papers/details/w:328c992a-5970-4fbf-9ffb-279fcfeb9174/?utm_source=claude_code) Gonçalves dkk., 2024, CHI.
- [J14] [Puzzle, World, Trust](https://consensus.app/papers/details/w:2fb77bb7-b247-4865-8b3c-d0888cd3bb21/?utm_source=claude_code) Spies, 2026, European Conference on Games Based Learning.
- [J15] [Player experience during interdependent and cooperative gameplay](https://consensus.app/papers/details/w:98facf9e-d842-4d6e-b338-85479b49be74/?utm_source=claude_code) Lee, 2022, tesis Queensland University of Technology.

**Web**
- [W1] [Push Square: The Plucky Squire](https://www.pushsquare.com/reviews/ps5/the-plucky-squire)
- [W2] [Hot Games Only: The Plucky Squire](https://hotgamesonly.com/review/the-plucky-squire)
- [W3] [Gametrodon: The Plucky Squire](https://gametrodon.com/the-plucky-squire/)
- [W4] [FMOD: The sound of Untitled Goose Game](https://www.fmod.com/blog/untitled-goose-game-interview)
- [W5] [ACMI: panduan desain suara](https://www.acmi.net.au/education/school-program-and-resources/game-guide-analysing-videogames-english-media/game-guide-sound-design/)
- [W6] [MundoGamer: Digital Foundry soal Split Fiction](https://mundogamer.community/en/articles/digital-foundry-praises-split-fiction-simply-brilliant-and-one-of-the-most-polished-releases-in-recent-times)
- [W7] [Game8: ulasan Split Fiction](https://game8.co/articles/reviews/6642)
- [W8] [Wikipedia: Split Fiction](https://en.wikipedia.org/wiki/Split_Fiction)
- [W9] [Noisy Pixel: Age Twisters](https://noisypixel.net/age-twisters-co-op-adventure-age-changing-puzzles-2027/)
- [W10] [VGC: It Takes Another Two](https://www.videogameschronicle.com/news/it-takes-another-two-announced-at-the-game-awards/)
- [W11] [Toko Hazelight: How long is It Takes Two](https://store.hazelight.se/blogs/it-takes-two/how-long-is-it-takes-two-a-co-op-adventure-that-feels-bigger-than-you-expect)
- [W12] [Inverse: It Takes Two playtime](https://www.inverse.com/gaming/it-takes-two-playtime-how-many-chapters-list-how-long-to-beat)
- [W13] [Expert Beacon, mengutip HowLongToBeat](https://expertbeacon.com/how-long-does-it-take-to-finish-it-takes-two-2/)
- [W14] [Irrogix: cara mengalahkan setiap bos](https://irrogix.pages.dev/posts/it-takes-two-how-to-defeat-every-boss) (satu artikel penggemar)
- [W15] [Press Start: wawancara Josef Fares](https://press-start.com.au/?p=122824)
- [W16] [Hone: daftar bab It Takes Two](https://hone.gg/blog/it-takes-two-chapters-list/)
- [W17] [GameSkinny: semua minigame It Takes Two](https://www.gameskinny.com/tips/it-takes-two-guide-all-minigames-locations/)
- [W18] [Unreal Engine: wawancara Hazelight](https://www.unrealengine.com/developer-interviews/it-takes-two-lovingly-marries-story-and-gameplay-together)
