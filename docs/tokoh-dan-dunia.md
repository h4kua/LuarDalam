# Tokoh dan dunia

Dicocokkan dengan game versi 0.2.0. Alur ceritanya ada di `cerita-lengkap.md`.

Huruf di kolom "Kode" adalah huruf pertama tiap baris dialog, misalnya `TEXT("K?...")`.

## Tokoh yang sudah ada di game

| Tokoh | Kode | Siapa | Yang diinginkan | Yang ditutupi |
|---|---|---|---|---|
| **Damar** | D | Kakak. Tinggal di rumah Nenek dan merawatnya sendirian | Membereskan semuanya tanpa merepotkan orang | Capek, dan marah karena merasa ditinggal |
| **Kirana** | K | Adik. Kuliah lalu tinggal di kota, tiga tahun tidak pulang | Dianggap cukup dewasa untuk diberi tahu | Malu karena terlambat |
| **Pak Jago** | J | Ayam penunjuk angin dari kaleng kerupuk. Sebenarnya suara rumahnya | Tidak ditinggal lagi | Ia yang mematahkan kuncinya |
| **Nenek** | N, C | Pencerita (N) dan penulis catatan (C). Sudah tiada | Kedua cucunya akur | Papan DIJUAL itu tulisannya |
| **Kakek** | H | Hanya lewat tulisan dan barang buatannya | Rumah yang bisa diajak bermain | Di gua ada kaleng-kaleng balsem kosong: ia menyembunyikan sakitnya |
| **Oyen** | - | Kucing oranye. Bos Bab 1, lalu ikut perjalanan | Nenek pulang | Kelihatannya cuma marah soal kardus |
| **Mbok Jum** | - | Ayam pertama Nenek, budek dan rabun | Jagung dari pangkuan Nenek | Belum tahu Nenek sudah tiada |
| **Bu Minah** | M | Pemilik warung, tetangga terdekat | Damar mau mampir dan bercerita | Ia yang menggantung makanan tiap pagi |
| **Pak Darto** | R | Penjaga pos ronda. Semua dicatat | Semua orang aman, laporannya rapi | Tiap malam rumah Nenek dijaga bergantian |
| **Ucup** | U | Bocah sebelah, pemilik layangan | Belajar belok kanan | Dulu menunggu Kirana sampai magrib |

Rencana untuk bab berikutnya, belum dibuat: **Pak Surya** (calon pembeli) dan **Bang Togar** (sopir angkot keroncong).

### Cara bicara

- **Damar**: pendek, datar, bercanda kering, menghindar kalau ditanya soal perasaan ("Satu lagi, Kir. Tebingnya licin nih.").
- **Kirana**: cepat, meledek, gampang heboh. Diam kalau benar-benar tersinggung ("...Oh.").
- **Pak Jago**: tua, cerewet, sok tahu. Contohnya: "Permisi saja nggak pernah." Tidak memberi jawaban teka-teki kecuali ditanya.
- **Nenek**: lembut dan iseng. Tahu semuanya.
- **Kakek**: galak di kata pertama, menyerah di kata terakhir.
- **Bu Minah**: latah ("e copot, copot"), ujungnya selalu soal makan.
- **Pak Darto**: resmi seperti laporan, isinya sering tidak masuk akal.
- **Ucup**: lurus dan menagih janji.

Bahasanya bahasa sehari-hari: "nggak", "deh", "kok", "udah". Kalimat boleh terpotong dan meleset. Yang ditolak pemilik game: kalimat puitis, kalimat yang menjelaskan perasaan, dan kalimat yang memberi tahu jawaban.

### Rupa

- **Damar**: persegi dan besar, muka datar, rambut jamur yang kempes tertindih rumah dan tegak lagi kalau rumahnya ditaruh. Rambut lamanya yang runcing ke atas ditolak karena pasti menusuk rumah.
- **Kirana**: kecil, rambut mengembang seperti bola wol, sweter dan kacamata milik Nenek, sepatu bot, helm dari panci Nenek. Lengan sweternya kebesaran, dan tersingsing sendiri waktu memegang sesuatu.
- **Pak Jago**: kaleng bercat. Harus terlihat oleh kedua pemain, dan tidak muncul lalu hilang tanpa sebab.

### Suara

Dibuat VoxCPM2 di komputer sendiri dari klip acuan `Tools/rekaman/acuan/<Tokoh>.wav`. Gambaran tiap suara ada di `CAST` pada `Tools/buat_bicara.py`.

Suara Kirana sengaja kekanakan, sekitar 314 Hz. Versi yang lebih dewasa sudah didengarkan pemilik game dan ditolak. **Jangan diganti tanpa mengirim contoh lebih dulu.** Hal yang sama berlaku untuk suara dasar tokoh lain.

## Tempat: Kampung Lereng Jingga

Kampung karangan di lereng gunung yang sejuk. Namanya dari pohon-pohon yang daunnya jingga sepanjang tahun. Rumah Nenek paling ujung. Sesudahnya hanya ada jalan setapak ke bukit.

| Arah dari halaman | Isi | Dipakai di |
|---|---|---|
| Barat | Gapura, pos ronda, belasan rumah, balai | Titipan Tetangga |
| Utara | Warung Bu Minah, sawah bertingkat | Titipan Tetangga |
| Selatan | Lembah sungai | Kincir Ompong |
| Timur | Gerbang, jalan setapak, pohon baikan berdaun oranye | Tujuan seluruh game. Belum boleh didatangi |
| Bawah tanah | Gua mata air dan sumur tua | Mata Air Kakek |
| Atas | Langit di atas kampung | Balon Kompor |

Di dalam rumah, tempat Kirana: ruang tamu, dapur, ruang tangga, loteng, gudang bawah, dan ruang yang sama dalam ukuran raksasa waktu ia mengecil. Rumahnya memang lebih besar di dalam daripada di luar.

Waktunya sore menjelang malam, sehari sebelum pesta kampung (di rancangan namanya Pesta Panen). Gamelan yang terdengar sayup berasal dari balai, dan itu juga alasan jalanannya sepi.

**Aturan tempat.** Tiap tempat harus dimainkan, bercerita, dan dipakai lagi nanti. Tempat baru sudah pernah terlihat sebelum dibuka, dan terbukanya punya sebab. Tabelnya di `rencana-6-bab.md` bagian 3.

**Aturan benda.** Sebelum menaruh benda, jawab dulu: siapa yang menaruhnya, dan kenapa di situ. Papan "HARI 1 / 700 / 1000" di dasar sumur dibuang karena tidak ada yang bisa menjawabnya.
