# Prompt Claude: world building dan traversal Gendong Rumah

Jalankan Claude Code dari folder proyek. Pilih **Claude Opus 5.6**; ID API modelnya `claude-opus-5-6`. Jika pengaturan effort tersedia, pilih tingkat tertinggi yang tersedia (`Extra`/`XHigh` bila begitu namanya di antarmuka). `Ultra` adalah paket Claude, bukan nama model atau tingkat effort. Nama opsi bisa berbeda antara Claude Code, Claude.ai, dan API.

Lalu salin seluruh prompt di bawah ini ke Claude Code. Prompt ini meminta riset, audit dokumen, dan pembaruan dokumen desain; ia melarang perubahan kode/game.

---

## Prompt

Kamu bertindak sebagai **narrative designer, level designer, dan environment storyteller** untuk game co-op Indonesia *Gendong Rumah*. Aku butuh rancangan ulang world building dan rangkaian traversal/parkour yang jauh lebih kuat. Jangan mulai mengubah kode atau aset. Kerjakan dulu rancangan yang lengkap, konsisten, dan bisa ditinjau.

### Konteks proyek

- Game Unreal Engine 5.9 untuk tepat dua pemain, satu layar terbagi.
- Damar berada di dunia luar dan menggendong rumah Nenek yang mengecil seperti koper. Kirana menjelajah di dalam rumah.
- Efek dua dunia saling terhubung: Damar memiringkan rumah dan isi rumah bergeser; Kirana mengubah air, cahaya, berat, dan benda sehingga dunia luar berubah.
- Cerita mengikuti Damar dan Kirana, kakak-adik yang tiga tahun tidak saling bicara dengan baik. Nenek sudah meninggal. Rumah mengecil ketika mereka saling melukai dan pulih saat mereka membangun kepercayaan lewat tindakan.
- Tujuan mereka adalah mencapai pohon baikan, menemukan kunci cadangan, kembali ke rumah, dan memutuskan bersama apa yang dilakukan terhadap rumah sebelum Pak Surya datang pukul delapan pagi.
- Arah baru: **satu perjalanan berkelanjutan tanpa bab yang terlihat pemain**. Sasaran alur utama 3½–4 jam, batas rancangan 5 jam.
- Rute yang sudah diusulkan: rumah/halaman → lembah dan kincir → kampung → gua mata air dan selokan → balai/pasar pesta → angkot/terminal → lereng badai → pohon baikan → kembali ke rumah.
- Kronologi cerita yang dipakai: mulai sekitar pukul 03.15 pada hari pesta, berakhir sebelum Pak Surya datang pukul delapan pagi. Bang Togar, warga, dan acara harus masuk akal pada jam tersebut; jangan menulis seolah perjalanan mulai sore lalu secara ajaib memakan waktu hanya empat jam.
- Naskah inti sudah memiliki rincian adegan, contoh dialog, solusi kooperatif, tanda petunjuk, dan pemulihan kegagalan. Tinjau konsistensinya sebelum mengusulkan area/puzzle baru; jangan mengganti hal yang sudah punya sebab tanpa menjelaskan sebab-akibat baru.
- Tema visualnya kampung pegunungan Indonesia yang hangat, ramai dan spesifik, bukan fantasi generik. Ada warga dengan rutinitas, pesta kampung, warung, pos ronda, sawah, rumah, saluran air, bengkel Kakek, dan jejak keluarga.
- Fondasi karakter dan misteri yang ingin dipertahankan: Damar memikul beban sendirian; Kirana terlambat pulang; warga ternyata membantu Nenek; Oyen mencari Nenek; Pak Jago adalah suara rumah tetapi takut ditinggal; ada rahasia soal rumah sakit dan uang Kirana; keputusan akhir dibuat bersama.

### Masalah yang harus kamu pecahkan

Rancangan sebelumnya terasa seperti semua tempat saling berdekatan. Damar seolah cuma berjalan di sekitar halaman rumah; perjalanan keluar tidak terasa jauh atau penting. Parkour/traversal terlalu pendek, mudah, dan memakai pola yang sama. Dunia terasa seperti beberapa arena kecil yang ditempelkan, bukan tempat nyata yang punya geografi, sejarah, jarak, dan rutinitas.

Aku ingin pemain merasa Damar **benar-benar menempuh perjalanan melintasi dunia**, dengan pemandangan tujuan dari jauh, perubahan ketinggian dan medan, rute yang berlapis, dan landmark yang membantu orientasi. Jarak harus terasa besar lewat perubahan ruang dan waktu, tetapi jangan diisi jalan kaki kosong. Tiap perjalanan harus punya hambatan, keputusan, penemuan, dan payoff cerita.

Traversal harus **lebih panjang, menantang, dan unik**, tetapi bukan kumpulan lompatan generik. Hindari pola berulang seperti lompat platform → pegang tuas → lompat lagi. Setiap lokasi perlu punya bahasa gerak sendiri yang lahir dari tempat dan mekanik dua dunia. Contoh arah mekanik yang boleh dikembangkan atau diganti: arus air, akar dan tali, lereng, jemuran, angin, layangan, lori, benda rumah yang menjadi jembatan, rumah sebagai pemberat/perahu/layar, cahaya dan bayangan, gerak warga atau mesin kampung. Jangan memakai semua contoh secara mekanis; pilih yang paling kuat dan buat perpaduannya segar.

### Riset wajib

Sebelum merancang, lakukan riset web tambahan tentang:

1. desain traversal dan ritme level;
2. cara landmark, siluet, gerakan, cahaya, dan framing membantu pemain memahami ruang besar;
3. cara mengenalkan mekanik lalu mengombinasikannya kembali menjadi tantangan yang lebih sulit;
4. co-op asimetris: cara menjaga kedua pemain tetap aktif dan membuat aksi satu pemain terbaca oleh pasangannya;
5. environmental storytelling dan rutinitas NPC yang membuat tempat terasa dihuni.

Mulai dari sumber ahli/primer: wawancara atau presentasi GDC, dokumentasi/ artikel Unreal Engine, wawancara pembuat game, atau tulisan level designer yang menjelaskan praktiknya. Pakai sumber lain hanya bila diperlukan. Cantumkan tautan langsung dan ringkasan singkat tentang **prinsip yang benar-benar kamu ambil**. Pisahkan fakta sumber dari interpretasimu. Jangan meniru adegan, teka-teki, dialog, karakter, level, atau identitas visual game lain. *It Takes Two* hanya referensi ritme variasi dan kerja sama; hasilnya harus tetap terasa khas *Gendong Rumah*.

Rujukan awal untuk dibuka, lalu cari tambahan yang relevan:

- [Unreal Engine — Creating a stylized world](https://www.unrealengine.com/tech-blog/creating-a-stylized-world-with-unreal-engine-4?lang=en-US): landmark, framing, visual clue, dan navigasi tanpa terus memberi instruksi.
- [GDC 2018 Level Design Workshop Q&A](https://www.gamedeveloper.com/design/gdc-2018-level-design-workshop-an-expert-roundtable-q-a): menarik perhatian ke tujuan dan menyusun landmark sebagai urutan petunjuk visual.
- [GDC 2017 Level Design Workshop](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop): pengenalan mekanik, eskalasi, dan ritme di level maupun keseluruhan game.
- [Traversal Level Design Principles](https://www.gamedeveloper.com/design/traversal-level-design-principles): prinsip jalur traversal linear dan bercabang dari pengalaman level designer.
- [Level Design: Tricks of the Trade](https://www.gamedeveloper.com/design/level-design-tricks-of-the-trade): cause-and-effect serta petunjuk diegetik untuk mengarahkan pemain.
- [Unreal Engine — It Takes Two lovingly marries story and gameplay](https://www.unrealengine.com/developer-interviews/it-takes-two-lovingly-marries-story-and-gameplay-together): contoh bagaimana kejadian cerita menjadi aksi pemain dan variasi mekanik tetap punya alasan naratif.
- [The Four Atoms of Cooperative Video Games](https://www.gamedeveloper.com/design/the-four-atoms-of-cooperative-video-games): kerangka level designer untuk memeriksa apakah co-op meminta koordinasi bermakna atau hanya menahan pemain di gerbang.
- [Overcooked — building truly cooperative play](https://www.gamedeveloper.com/design/game-design-deep-dive-building-truly-cooperative-play-in-i-overcooked-i-): iterasi level dan playtest untuk mencari tantangan yang menantang tanpa membuat pasangan frustrasi.

### Baca proyek dan tentukan mana yang berlaku

Baca `CLAUDE.md` dan **semua file `.md` di repo**. Mulai dengan `rg --files -g "*.md"`, lalu baca setiap file; kalau jumlahnya terlalu besar untuk satu konteks, kelompokkan, catat hasil tiap kelompok, dan lanjutkan sampai semuanya tercakup. Jangan menganggap dokumen lama otomatis benar. Tandai mana rancangan aktif, catatan build v0.2.0, dan arsip. Bandingkan dan jelaskan konflik antara:

- `docs/cerita-lengkap.md` — arah cerita utuh terbaru;
- `docs/rencana-6-bab.md` — peta produksi traversal yang terbaru;
- `docs/tokoh-dan-dunia.md` — tokoh, geografi, dan cara bicara;
- `docs/keputusan.md` — keputusan pemilik;
- `docs/cara-main.md` — mekanik yang sudah benar-benar ada;
- `docs/status.md` — batas antara rancangan dan game yang sudah dibuat;
- `docs/rancangan-rumah-di-tangan.md` dan `docs/naskah-bab-1.md` — bahan lama; cek statusnya sebelum memakai.

Dokumen lain di repo tetap harus dibaca dan diberi status relevansi. Jangan mengubah berkas kode, aset, suara, project Unreal, atau data level. Setelah diagnosis dan rancangan selesai, terapkan hasilnya ke dokumen narasi yang sesuai. Pertahankan riwayat lama sebagai arsip/konteks, jangan diam-diam menulis ulang fakta build lama. Perbarui tautan silang dan status bila berubah. Laporkan file yang dibaca, file yang diubah, asumsi, serta konflik yang belum selesai.

Versi game saat ini masih punya alur Bab 1 lama. Jangan menulis seolah seluruh cerita baru sudah ada di game. Kalau menemukan fakta cerita yang tak konsisten atau pertanyaan yang benar-benar mengubah hasil, catat sebagai keputusan terbuka. Jangan berhenti bekerja hanya karena ada beberapa detail yang bisa diasumsikan; tandai asumsi dan lanjutkan.

### Prinsip rancangan yang wajib dipatuhi

1. **Peta besar dulu.** Buat geografi makro Kampung Lereng Jingga: rumah, kampung, lembah, jalur air, selokan, balai/pasar, terminal, lereng, pohon baikan. Tunjukkan hubungan topografi dan alasan rute bisa ditempuh. Tentukan apa yang terlihat dari kejauhan, apa yang belum dapat dicapai, dan bagaimana pemandangan berubah saat pemain maju.
2. **Jangan rapatkan semuanya.** Beri transisi ruang yang terasa: jalan turun ke lembah, batas kampung, perjalanan di air/bawah tanah, keluarnya ke tempat ramai, rute kendaraan, pendakian. Gunakan jarak, elevasi, cuaca, suara, cahaya, dan landmark untuk menyampaikan skala. Jangan mengukur “besar” hanya dengan luas kosong.
3. **Jangan isi perjalanan dengan koridor kosong.** Setiap segmen perjalanan punya tindakan atau penemuan ringan: mencari rute, melintasi medan, membantu warga, melihat petunjuk cerita, mengelola rumah, atau memilih jalur. Beri ruang napas setelah set piece intens.
4. **Tiap lokasi punya identitas gameplay.** Jelaskan kata kerja gerak yang dominan, material/medan, sumber bahaya, ritme, warna/suara, rutinitas warga, cerita lingkungan, dan payoff emosional. Jika dua lokasi terasa bisa saling ditukar, bedakan lagi.
5. **Parkour itu rangkaian traversal, bukan beberapa lompatan.** Setiap rangkaian utama harus cukup panjang untuk terasa sebagai perjalanan, dengan beberapa perubahan ketinggian, skala, permukaan, tempo, dan kondisi. Rancang minimal 5–7 beat per rangkaian: pengenalan ruang → latihan aman → eksplorasi/route choice → eskalasi mekanik → kombinasi mekanik → puncak traversal → landing/payoff. Jangan mengulang rintangan yang sama hanya untuk menambah durasi.
6. **Buat tantangan sulit dengan alasan.** Pemain harus mengamati, membaca ruang, mengatur waktu, dan berkomunikasi. Kasih tanda visual/audio yang adil, checkpoint dekat setelah rangkaian sulit, dan kegagalan cepat dipulihkan. Jangan membuat kesulitan dari lompatan buta, kamera buruk, hitbox tak terlihat, atau input berulang yang panjang.
7. **Kedua pemain terus aktif.** Di setiap beat jelaskan aksi Damar, aksi Kirana, informasi yang mereka lihat berbeda, bagaimana mereka berkomunikasi, dan siapa yang mengambil keputusan. Hindari satu pemain menunggu lama sementara pasangannya menyelesaikan parkour.
8. **Mekanik tumbuh dan berubah.** Kenalkan satu aturan dengan aman, biarkan pemain menguasainya, lalu putar aturannya atau kombinasikan dengan mekanik lama. Setiap rangkaian butuh setidaknya satu interaksi traversal yang belum pernah ada sebelumnya. Batasi mekanik baru agar pemain tidak harus belajar terlalu banyak sekaligus.
9. **Perpindahan tempat harus natural.** Tujuan berikutnya sudah terlihat/terdengar lebih awal. Tokoh menyimpulkan rute karena ada masalah nyata, mencoba rute wajar, lalu menemukan hambatan dan solusi dari benda/aturan yang sudah dikenalkan. Dilarang berpindah tempat hanya karena “sekarang bagian berikutnya”.
10. **World building harus spesifik dan aktif.** Untuk setiap daerah jawab: siapa tinggal/bekerja di situ, apa sumber penghidupannya, apa yang berubah karena hujan/pesta/peralihan subuh ke pagi, siapa memakai setiap landmark, dan detail apa yang menunjukkan sejarah Nenek/Kakek. NPC punya tujuan dan loop aktivitas yang terlihat; mereka bereaksi kepada pemain, lalu kembali ke aktivitasnya.
11. **Lively bukan berarti ramai terus.** Campur keramaian, kesunyian, kejutan lucu, pemandangan besar, dan jeda intim. Jangan menjejalkan dialog atau NPC di setiap layar.
12. **Jaga inti emosional dan keunikan lokal.** Pertahankan kisah kakak-adik, rumah yang menghubungkan dunia luar-dalam, hubungan mereka dengan Nenek dan warga, bahasa Indonesia sehari-hari, serta nuansa kampung pegunungan. Jangan mengganti semuanya menjadi fantasi generik.
13. **Jaga batas produksi.** Ini proyek kecil dengan Unreal/C++, aset dari skrip, dan game yang sudah ada. Bedakan ide “cocok untuk prototipe berikutnya” dari ide yang butuh sistem baru besar. Jangan menyarankan fitur mahal hanya agar terdengar megah.

### Hasil yang harus kamu berikan

Tulis hasil dalam bahasa Indonesia sehari-hari, detail dan tegas. Jangan menulis dialog panjang dulu. Susun dokumen dengan urutan ini:

#### A. Diagnosis rancangan sekarang

- Tunjukkan bagian cerita/peta yang membuat tempat terasa dekat, Damar seperti stuck di halaman, atau parkour terasa pendek/berulang.
- Pakai contoh spesifik dari dokumen proyek.
- Bedakan mana masalah skala geografis, masalah alur, masalah traversal, dan masalah presentasi.

#### B. Riset dan prinsip desain

- Sumber, tautan, prinsip spesifik, dan cara prinsip itu diterapkan ke *Gendong Rumah*.
- Jangan menumpuk kutipan. Ringkas dengan kata-kata sendiri.

#### C. World bible dan geografi

- Jelaskan bentuk kampung dan hubungan tiap wilayah.
- Buat peta teks sederhana dengan arah, elevasi, rute utama, cabang opsional, penghalang, dan landmark jarak jauh.
- Buat daftar “terlihat lebih awal / dicapai kemudian / payoff saat sampai”.
- Jelaskan pola permukiman, bahan bangunan, pekerjaan warga, persiapan pesta pagi, cuaca, tata air, suara, dan bukti sejarah Kakek-Nenek.
- Sertakan 3–5 interaksi opsional per wilayah yang membuatnya hidup tapi tidak wajib untuk progres.

#### D. Alur perjalanan makro

Buat satu jalur kronologis tanpa bab yang terlihat pemain. Untuk setiap perpindahan tulis:

- pemain berada di mana dan melihat tujuan apa;
- masalah konkret yang membuat rute saat ini buntu;
- alasan tokoh memilih rute berikutnya;
- kejadian yang mengubah lingkungan;
- perasaan/konflik yang ikut berubah;
- bagaimana tempat itu dipakai lagi atau dibayar payoff-nya.

Jangan menganggap daftar lokasi lama harus dipertahankan kalau geografinya tak masuk akal. Usulkan perubahan dan jelaskan konsekuensi ke cerita serta mekanik.

#### E. Rancangan traversal per rangkaian

Untuk setiap set piece utama, buat tabel dengan kolom:

1. beat/segmen;
2. ruang dan arah gerak (horizontal, vertikal, turun, naik, melingkar, berlapis);
3. aksi Damar;
4. aksi Kirana;
5. cara mereka saling membantu;
6. mekanik dan bagaimana ia diajarkan/dikembangkan;
7. pilihan rute atau keputusan pemain;
8. kegagalan yang mungkin dan pemulihan;
9. petunjuk visual/audio;
10. tujuan dramatis/emosional;
11. durasi perkiraan.

Pastikan tiap set piece punya awal, tengah, eskalasi, puncak, dan penutup. Jelaskan kenapa itu bukan sekadar “lompat-lompat”. Tunjukkan bagaimana susunannya berbeda dari set piece lain. Untuk parkour, ukur panjangnya lewat jumlah beat bermakna, variasi medan dan perubahan aturan—bukan dengan jarak kosong.

#### F. Alur tokoh dan rahasia

- Buat perkembangan Damar, Kirana, Pak Jago, Oyen, warga, dan Pak Surya.
- Buat tabel petunjuk → dugaan pemain → pengungkapan → dampak.
- Pastikan twist tidak muncul tanpa persiapan dan NPC bukan mesin pemberi quest.
- Album Nenek bukan rangkaian enam collectible atau syarat progres. Jelaskan penutup foto/tulisan yang tumbuh wajar dari hubungan mereka.

#### G. Anggaran durasi dan ritme

- Bagi waktu ke set piece dan jeda; target 3½–4 jam, batas 5 jam.
- Tunjukkan variasi intensitas: traversal panjang, teka-teki, keramaian, momen lucu, jeda emosional, set piece klimaks.
- Tandai bagian opsional yang tidak menghentikan alur utama.
- Cek jumlah semua durasi; jangan cuma mengklaim totalnya 4 jam.

#### H. Pemeriksaan mutu rancangan

Buat checklist dan nilai rancangan dengan bukti:

- Apakah Damar meninggalkan halaman dan terus punya tujuan dunia luar?
- Apakah area terasa saling berjauhan tetapi tidak kosong?
- Apakah pemain tahu sedang di mana dan ke mana tujuan berikutnya?
- Apakah tiap lokasi punya identitas yang berbeda?
- Apakah parkournya panjang, bertahap, menantang, aman, dan unik?
- Apakah kedua pemain sama-sama aktif dan punya agency?
- Apakah semua transisi punya sebab yang tampak?
- Apakah ada arena, prop, atau NPC yang hanya jadi pajangan?
- Apakah ada mekanik yang terlalu sering dipakai dengan bentuk sama?
- Apakah alur realistis-natural dan durasinya di bawah 5 jam?

Kalau ada jawaban “tidak”, revisi sebelum menyerahkan hasil.

### Hal yang jangan dilakukan

- Jangan langsung membuat daftar ide random atau menambah lokasi tanpa fungsi.
- Jangan memperpanjang game dengan jalan kaki kosong, dialog wajib, koleksi tanpa konteks, atau puzzle satu tombol berulang.
- Jangan membuat semua tantangan berupa platforming generik.
- Jangan membuat Damar sekadar kurir rumah sementara Kirana melakukan semua interaksi menarik.
- Jangan membuat warga hanya berdiri dan menunggu pemain.
- Jangan memindah cerita ke tempat baru karena hujan/badai muncul mendadak tanpa foreshadowing dan perubahan cuaca bertahap.
- Jangan menulis seolah rancangan baru sudah ada di build sekarang.
- Jangan mengubah kode, file suara, skrip aset, atau data level. Tahap ini hanya untuk rancangan dan dokumen.

Mulai dengan inventaris semua Markdown, membaca proyek, lalu melakukan riset. Buat diagnosis dulu, susun rancangan lengkap, periksa konsistensi antardokumen, lalu simpan rancangan hasilnya ke Markdown yang tepat. Jangan berhenti setelah memberi jawaban di chat. Jangan mengubah kode atau aset. Cantumkan asumsi penting dan bagian yang belum diuji manusia di bagian akhir.

---

### Rujukan yang menjadi dasar prompt

- [Unreal Engine — Creating a stylized world](https://www.unrealengine.com/tech-blog/creating-a-stylized-world-with-unreal-engine-4?lang=en-US)
- [GDC 2018 Level Design Workshop Q&A](https://www.gamedeveloper.com/design/gdc-2018-level-design-workshop-an-expert-roundtable-q-a)
- [GDC 2017 Level Design Workshop](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop)
- [Traversal Level Design Principles](https://www.gamedeveloper.com/design/traversal-level-design-principles)
- [Level Design: Tricks of the Trade](https://www.gamedeveloper.com/design/level-design-tricks-of-the-trade)
- [Anthropic — Claude Opus 5.6](https://www.anthropic.com/claude/opus) — nama model dan ID API `claude-opus-5-6`.
- [Anthropic — Introducing Claude Opus 5.6 and Sonnet 5.6](https://www.anthropic.com/claude-opus-5-6-and-sonnet-5-6) — kemampuan dan evaluasi resmi; klaim benchmark bukan jaminan hasil untuk proyek ini.

