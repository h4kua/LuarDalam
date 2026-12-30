# Rancangan dunia dan traversal

Dibuat dari `prompt-claude-worldbuilding.md`. **Disetujui pemilik 29 Desember 2026.** Yang sudah ada di game baru beat 1.6 sampai 1.8. Rilis v0.2.1 masih Bab 1 lama. `cerita-lengkap.md`, `rencana-6-bab.md`, `tokoh-dan-dunia.md`, dan `keputusan.md` sudah disamakan dengan dokumen ini.

**Revisi cerita, 29 Desember 2026.** Beberapa beat berubah sebabnya, bukan mekanik intinya: 1.3, 1.5, 3.6, 4.3, 5.1, 5.6, 5.7, 6.1 sampai 6.7, 7.1, 7.4, 8.1 sampai 8.3, dan 8.5 sampai 8.8. Alasannya di `cerita-lengkap.md` bagian terakhir. Beat 1.6 sampai 1.8 sudah ada di game.

Tiga gagasan utamanya:

1. **Dekat di mata, jauh di kaki.** Pohon baikan cuma 240 meter dari rumah, di seberang jurang. Jembatannya putus, jadi Damar harus memutar sekitar 2,8 kilometer. Rumah dan pohon selalu saling terlihat, sehingga pemain tahu sudah sejauh apa mereka berjalan.
2. **Gelap dulu, terang kemudian.** Separuh pertama berlangsung sebelum matahari terbit, dan dunia cuma dikenali dari lampu dan bunyinya. Begitu mereka keluar dari bawah tanah, matahari terbit dan seluruh peta terlihat sekaligus.
3. **Satu masuk, satu keluar.** Selama pintunya macet, rumah selalu menahan satu orang. Mereka bisa bertukar tempat, tapi tidak bisa bebas berdua. Itu sebabnya kuncinya tetap dibutuhkan sampai akhir.

## A. Diagnosis rancangan sebelumnya

Ini keadaan sebelum disamakan, disimpan sebagai alasan perubahannya.

### Skala geografis

| Temuan | Bukti |
|---|---|
| Dunia di build sekarang memang kecil | Di `Tools/denah.py`, pohon baikan 84 m dari rumah, balai 55 m, kentongan 17 m, warung Bu Minah 16 m, sungai lembah 24 m. Damar berjalan 3,5 m per detik, jadi dari rumah ke pohon sekitar 24 detik kalau jalannya lurus |
| Rancangan baru belum memberi ukuran | Peta di `rencana-6-bab.md` hanya panah antar tempat. Tidak ada jarak, beda tinggi, atau apa yang terlihat dari mana. Kalau langsung dibangun, ukurannya akan kembali sekecil peta lama |
| Arah tempatnya tidak nyambung | Di `tokoh-dan-dunia.md`, lembah di selatan rumah, sawah di utara, balai di barat, pohon di timur. Kanal dari lembah ke sawah berarti melewati halaman rumah lagi |
| Pulang terlalu cepat | Perjalanan pergi makan waktu hampir empat jam. Pulangnya "rute yang sama" dan harus selesai antara 07.50 dan 08.00 |

### Alur

| Temuan | Bukti |
|---|---|
| Kenapa tidak lewat jalan biasa? | Kirana baru saja berjalan dari bus ke rumah. Warga lalu-lalang, dan Pak Surya akan datang pukul delapan. Berarti ada jalan yang bisa dilewati, jadi turun ke lembah terasa dipaksakan |
| Kirana terkunci, tapi di balai ia menggendong rumah dari luar | `cerita-lengkap.md` cuma bilang "rumah berubah sedikit saat menerima Kirana". Kalau ia bisa keluar begitu saja, kuncinya tidak perlu dicari |
| Peran di lereng tidak konsisten | Tabel sebab-akibat menulis lereng didaki "dengan peran tertukar". Rangkaian 7 menulis Damar di luar dan Kirana di dalam. Tidak ada adegan mereka bertukar balik |
| Kuncinya sudah di tangan, tapi pintunya baru dibuka di rumah | Rumah dan pintunya ikut dibawa ke pohon. Tidak ada alasan kenapa tidak dibuka di sana |
| Tempat bertemu Oyen beda | `cerita-lengkap.md`: "di dekat rumah". `rencana-6-bab.md`: "saat menuruni jalur" |

### Traversal

- Dari 55 beat di `rencana-6-bab.md`, 18 berisi menggeser beban, menyeimbangkan, atau menahan sesuatu, dan ketujuh rangkaian punya paling sedikit dua. Nama tempatnya ganti, kerja tangannya tetap.
- Kincir meminta tiga bilah. Caranya memang berbeda, tapi tujuannya tiga kali sama: ambil bilah.
- Beberapa tantangan bergantung pada "Kirana melihat yang tidak dilihat Damar". Di layar belah, keduanya melihat layar masing-masing. Rahasia seperti itu bocor dalam satu lirikan.
- Arah geraknya jarang ditulis. Pemain tidak merasakan beda antara turun, naik, berputar, dan terseret.

### Presentasi

- Cerita mulai pukul 03.15, jadi dunianya gelap. Tapi petunjuknya masih mengandalkan pemandangan siang: pohon di punggung bukit, jembatan yang ambruk, bilah di lembah.
- Kaca pembesar dan teratai butuh cahaya pada pukul 04.00, padahal belum ada matahari. Sebaliknya, kilat dipakai menerangi pijakan pada pukul 07.00, waktu sudah terang.
- Di Jawa, matahari terbit antara 05.21 dan 05.59 tergantung bulannya. Tabel kronologi baru menulis matahari naik pada pukul 06.25.
- Mbok Jum menunggu jagung sebelum subuh. Ayam kampung masih tidur pada jam itu.

## B. Riset dan prinsip desain

**Batas risetnya.** Delapan halaman rujukan awal di prompt menolak dibaca otomatis (HTTP 403), dan penolakan itu tidak kuakali. Isinya kudapat dari ringkasan mesin pencari, jadi yang bertanda (r) belum kubaca langsung. Pembicara dan kalimat persisnya perlu dicek di halamannya sebelum dikutip ke orang lain.

| Topik | Yang dikatakan sumber | Tafsir dan penerapan di *Gendong Rumah* |
|---|---|---|
| Traversal | [Travis Hoffstetter](https://www.gamedeveloper.com/design/traversal-level-design-principles) (r) membagi traversal menjadi linear, terbuka, dan bercampur musuh. Permukaan yang bisa dipanjat harus terbaca jelas, karena pemain mencoba semua yang kelihatan bisa. Hindari belokan 180 derajat pada pijakan berikutnya | Tiap daerah punya satu "bahan panjat" yang selalu sama: akar di Tempuran, bambu di kampung, besi bercat merah di bawah tanah, tali di lereng. Benda lain yang mirip tidak ditaruh di situ |
| Jalur cabang | Tulisan tentang [jalur level](https://www.gamedeveloper.com/design/trinity-part-8-paths) (r): cabang kecil di jalur linear biasanya cepat kembali ke jalur utama | Cabang opsional paling jauh satu menit dan keluarnya selalu lebih maju daripada masuknya |
| Landmark | [Tanya jawab GDC 2018](https://www.gamedeveloper.com/design/gdc-2018-level-design-workshop-an-expert-roundtable-q-a) (r): kontras menarik mata pemain. Bahan [prinsip blockmesh](https://www.slideshare.net/slideshow/dshaverinvisibleintuitiondirectorscutpptx/258716962) (r): landmark disembunyikan lalu dibuka lagi dari sudut lain | Pohon baikan hilang dari pandangan di dalam lembah dan bawah tanah, lalu muncul lagi dari sisi berbeda di lima titik |
| Landmark dalam penelitian | [Buckley dkk. 2024](https://consensus.app/papers/details/w:d8036007-5cbf-4034-9b1b-401ae09403ba/?utm_source=claude_code): landmark jauh membantu orang menyambung ruas yang dipelajari terpisah. Kalau rutenya dilalui tanpa putus, manfaatnya tidak terbukti. [Yesiltepe dkk. 2019](https://consensus.app/papers/details/w:719fa8d8-3ccd-4d4b-997a-0f079640ed6e/?utm_source=claude_code), dengan 1,3 juta peserta: landmark jauh saja tidak tampak berpengaruh pada mencari jalan | Perjalanan ini terputus oleh bawah tanah dan angkot, jadi pohon dan rumah dipakai untuk menyambungnya di kepala pemain. Untuk "belok ke mana", tiap persimpangan tetap butuh tanda dekat |
| Bentuk landmark | [Feichtinger dkk. 2026](https://consensus.app/papers/details/w:22d36fbd-e61a-442c-a788-accb1bdbf538/?utm_source=claude_code), 20 peserta: landmark yang tidak simetris dan punya beda terang-gelap kuat jauh menurunkan salah arah | Pohon condong ke satu sisi dan lampionnya cuma di dahan kanan. Jadi pemain bisa membaca dari sisi mana ia melihatnya |
| Mengenalkan mekanik | [Hayashida, Nintendo](https://kotaku.com/what-made-super-mario-3d-world-so-great-1691916400) (r, lewat ulasan): kenalkan, kembangkan, putar, tutup | Tiap rangkaian punya satu kata kerja, dan satu beat di antaranya membalik aturannya |
| Cerita dan mekanik | [Wawancara Hazelight](https://www.unrealengine.com/developer-interviews/it-takes-two-lovingly-marries-story-and-gameplay-together) (r) dan [GodIsAGeek](https://godisageek.com/2021/03/in-games-you-have-to-create-everything-interview-with-josef-fares-founder-of-hazelight-studios/) (r): kejadian cerita tercermin di gameplay. Sebagian mekanik dibuang karena tidak cocok | Kita proyek kecil, jadi tidak bisa membuang mekanik tiap level. Mekanik lama dipakai lagi dengan aturan terbalik atau tokoh tertukar |
| Co-op | [Thierry Lauret, Ubisoft](https://www.gamedeveloper.com/design/the-four-atoms-of-cooperative-video-games) (r): ada tugas yang bisa diselesaikan siapa saja, ada yang tidak mungkin dikerjakan satu orang sekaligus | Beat puncak selalu jenis kedua. Beat jeda boleh jenis pertama supaya pemain yang lebih lambat bisa bernapas |
| Informasi asimetris | [Total Mayhem Games](https://www.escapistmagazine.com/?p=43661) (r): mereka tidak memakai layar belah, karena melihat layar teman menghilangkan inti teka-tekinya | **Ini mengubah rancangan kita.** Game ini layar belah, jadi teka-teki "cuma aku yang lihat" tidak dipakai. Yang dibuat berbeda adalah kemampuan dan waktu bertindak |
| Kerja sama | [Overcooked](https://www.gamedeveloper.com/design/game-design-deep-dive-building-truly-cooperative-play-in-i-overcooked-i-) (r, lewat ulasan): kerja sama jadi pusat sejak awal, dan tata ruang dapurnya sendiri yang memecah peran. Disertasi [Harris 2019](https://consensus.app/papers/details/w:d2bc8f73-db7e-4ca4-be5e-0ee6353cbe27/?utm_source=claude_code): makin erat ketergantungan mekaniknya, makin terasa dekat pemainnya | Ketergantungan naik bertahap: di halaman pasangan boleh meleset dua detik, di keranjang gantung harus pas |
| Tempat bercerita | [Smith dan Worch, GDC 2010](https://www.gdcvault.com/play/1012647) (r): pemain menafsirkan sendiri apa yang pernah terjadi di sebuah ruang, dan reaksi sistem juga bisa bercerita | Buku ronda, rantang, dan bekas ban di tanjakan dibiarkan tanpa penjelasan tokoh |
| Dunia kecil terasa luas | [Adam Robinson-Yu, A Short Hike](https://blog.playstation.com/2021/08/05/crafting-a-tiny-open-world-a-look-behind-the-scenes-at-the-creation-of-a-short-hike/) (r): dunia sengaja kecil. Menjelajah berbeda dengan sekadar bepergian | Tidak ada ruas lebih dari 20 detik tanpa sesuatu untuk dilakukan atau dilihat |
| Rutinitas warga | [Iwata Asks, Majora's Mask 3D](https://iwataasks.nintendo.com/interviews/3ds/majoras-mask-3d/0/0) (r): jadwal warga dipendekkan karena pemain tidak sanggup mengingat jadwal seminggu | Tiap warga cukup punya tiga tempat selama satu pagi, dan pemain bertemu mereka lagi di tempat yang masuk akal |

Kenyataan yang dipakai supaya dunianya masuk akal:

- [Angin lembah](https://www.meteoswiss.admin.ch/weather/weather-and-climate-from-a-to-z/valley-and-mountain-winds.html): sesudah matahari terbit, lereng lebih cepat hangat dan udara bergerak naik. Jadi angin yang mendorong ke atas pada pukul tujuh pagi tidak butuh badai. Biasanya angin ini muncul saat cuaca tenang, jadi hujannya harus sudah berhenti.
- [Bayangan raksasa di kabut](https://www.meteoswiss.admin.ch/weather/weather-and-climate-from-a-to-z/fog/glory-and-brocken-spectre-optical-phenomena-at-fog-margins.html): dengan matahari rendah di belakang, bayangan orang jatuh di kabut dan tampak membesar.
- [Kincir pengangkat air](https://news.republika.co.id/berita/puei18415/kincir-air-yang-selamatkan-sawah-petani) dipakai petani Tasikmalaya: arus memutar roda, timbanya menuang air ke talang.
- [Kereta gantung gravitasi di Nepal](https://weforum.org/agenda/2019/04/gravity-lightens-the-load-for-nepals-hard-working-rural-women): keranjang berisi yang turun menarik keranjang kosong naik, tanpa mesin. Contoh serupa milik petani Indonesia sudah kucari dan tidak ketemu, jadi alat ini kutulis sebagai buatan Kakek sendiri.
- [Kode kentongan](https://ejournal.perpusnas.go.id/jm/article/download/00100220102/106/211): di salah satu catatan, empat ketukan berarti banjir. Kodenya beda-beda di tiap daerah.
- [Layar tancap](https://news.detik.com/foto-news/d-5809490/tak-lekang-layar-terkembang-digilas-zaman): diputar di lapangan sesudah isya dan ditonton segala umur, termasuk anak-anak. Sumbernya tidak memastikan pemutaran sampai subuh. Bagian itu asumsiku.

## C. World bible dan geografi

### Bentuk besarnya

Kampung Lereng Jingga berbentuk tapal kuda yang memeluk jurang. Rumah Nenek ada di **tanjung**, lidah tanah di antara dua kali: Kali Besar di timur dan anak kali di barat. Keduanya bertemu di ujung selatan, di tempat yang disebut warga **Tempuran**.

Dari tanjung cuma ada satu jalan keluar, yaitu jembatan gantung di atas anak kali. Kirana baru saja melewatinya waktu datang. Jembatan itu yang putus. Pohon baikan berdiri di seberang Kali Besar, tepat di depan rumah.

```text
                          UTARA (tebing dan hutan, buntu)
                                     |
   [Mata air + rumah pompa] +44      |        jurang Kali Besar
              |                      |              ||
   KAMPUNG ATAS +40           RUMAH NENEK +45       ||      POHON BAIKAN +120
   warung, pos ronda            (tanjung)           ||      bangku, stasiun atas
        |     \..jembatan gantung..../ |  keranjang ||      keranjang gantung
        |        PUTUS             |   \............||............../  |
        |   anak kali ||           | talang & akar  ||                 | punggungan
   TERAS SAWAH        ||           |                ||                 |
   Tangga Air +12     ||       TEMPURAN 0           ||             gubuk kebun +95
   sampai +38 --- jembatan --- kincir, kolam        ||                 | lereng kebun
        :          timbang         |                ||                 |
        : bawah tanah              |  Kali Besar mengalir ke selatan   |
        : +40 turun ke +10         |                ||             LONGSOR +70
        :                          |                ||                 | jalan atas
   BALAI + PASAR +10 ------ TERMINAL +5 ===== JEMBATAN BESAR ===== warung tanjakan +48
                          (jalan aspal ke kota, ke barat daya)

   garis utuh = jalur utama    titik dua = jalur bawah tanah    titik-titik = kabel/tali
   angka = meter di atas Tempuran
```

| Ruas | Panjang jalur | Naik/turun | Cara menempuh |
|---|---:|---:|---|
| Halaman ke Tempuran | 180 m | turun 45 m | Menyusuri talang dan akar tebing |
| Di Tempuran | 250 m | berputar, lalu naik 12 m | Memanjat, menumpang roda |
| Teras ke kampung atas | 350 m | naik 28 m | Naik rakit lewat bak bertingkat |
| Bawah tanah ke balai | 450 m | naik 4 m, lalu turun 34 m | Lori, rakit, menggulingkan rumah |
| Balai ke terminal | 250 m | turun 5 m | Berjalan, memanjat panggung |
| Terminal ke longsoran | 900 m | naik 65 m | Di atap angkot |
| Longsoran ke pohon | 400 m | naik 50 m | Memakai angin |
| Pohon ke rumah | 250 m | turun 75 m | Keranjang gantung |
| **Jumlah** | **3.030 m** | | Garis lurusnya 240 m |

Panjang ini ukuran jalur, bukan luas lahan kosong. Di luar angkot dan keranjang, yang ditempuh sendiri sekitar 1,9 km. Lebar jalurnya kebanyakan 3 sampai 8 meter.

### Lampu dan bunyi tiap landmark

| Landmark | Waktu gelap | Bunyi | Waktu terang |
|---|---|---|---|
| Pohon baikan | Tujuh lampion jingga, semuanya di dahan kanan | Kentongan bambu kecil tertiup angin | Daun jingga, batang condong ke jurang |
| Rumah Nenek | Lampu loteng. Sesudah rumahnya dibawa, lampu tiang di bibir tebing | Pipa menetes | Petak tanah kosong di ujung tanjung |
| Kincir | Satu lampu badai putih di tiang | Diam. Sesudah diperbaiki: ketukan kayu yang teratur | Roda besar yang berputar |
| Balai | Kuning ramai, plus kedip proyektor | Musik pesta | Terpal biru dan bendera kertas |
| Pos ronda | Satu bohlam merah | Kentongan | Atap seng merah |
| Angkot Bang Togar | Dua lampu depan yang naik turun jalan atas | Klakson tiga nada | Hijau terang |

Lampu angkot sudah terlihat bergerak di lereng seberang sejak dari halaman. Pemain tahu ada jalan mobil ke dekat pohon jauh sebelum membutuhkannya.

### Terlihat lebih awal, dicapai kemudian

| Tempat | Pertama terlihat atau terdengar | Dicapai | Payoff saat sampai |
|---|---|---|---|
| Pohon baikan | Menit pertama, dari atap rumah | Rangkaian 8 | Dari pohon, yang terlihat justru petak kosong rumah mereka |
| Keranjang gantung | Menit pertama. Mbok Jum tidur di keranjang bawah | Rangkaian 8 | Jalan pulang, dan Mbok Jum terangkat naik |
| Kincir | Lampu putihnya, dari loteng | Rangkaian 2 | Bunyinya terdengar terus di belakang mereka sampai pagi |
| Balai | Kedip proyektor, dari loteng | Rangkaian 5 | Kedipnya ternyata layar tancap yang belum selesai |
| Angkot | Lampu di lereng, dari halaman | Rangkaian 6 | Kirana naik di atapnya |
| Rumah pompa | Atapnya, dari Tangga Air | Rangkaian 4 | Pintu masuk bawah tanah |
| Gubuk kebun | Kain jemurannya, dari angkot | Rangkaian 7 | Tempat berhenti dan bertukar |
| Pak Surya dan ibunya | Pesan di map, lalu seorang nenek di bangku balai | Akhir | Nenek yang bersenandung itu ternyata ibunya |

### Cuaca dan cahaya

| Jam | Langit | Akibatnya |
|---|---|---|
| 03.15 | Gerimis terakhir, gelap | Genteng bocor, Damar tidak bisa tidur |
| 03.50 | Reda, sebentar ada bulan | Air di Tempuran masih deras |
| 04.30 | Hujan datang lagi bergelombang. Suara dari surau, langit belum terang | Parit kampung mulai penuh |
| 05.05 | Di bawah tanah. Bunyi hujan di atas pelan-pelan hilang | Pemain tahu hujannya berhenti tanpa melihatnya |
| 05.50 | Matahari terbit | Keluar dari gelap ke pesta |
| 06.25 | Kabut naik dari jurang | Angkot berjalan menembus kabut |
| 07.00 | Lereng menghangat, angin naik, kabut robek | Rumah bisa ditarik angin |
| 07.30 | Cerah | Seluruh lintasan terlihat dari pohon |

Tidak ada badai. Hujannya menipis sejak awal, dan anginnya datang dari matahari pagi. Jam terbit 05.50 cocok untuk Jawa sekitar Februari sampai Maret, waktu masih musim hujan.

### Kenapa warga sudah bangun

Malam sebelum pesta ada layar tancap dan dapur umum. Hujan menghentikan filmnya di tengah jalan. Anak-anak tertidur di bawah tratag, ibu-ibu tetap memasak untuk makan pagi, dan bapak-bapak menyelamatkan terpal. Jadi pukul tiga pagi kampung memang belum tidur.

| Warga | 04.30 | 05.50 | 08.00 | Kalau diganggu pemain |
|---|---|---|---|---|
| Bu Minah | Menanak nasi di warung | Mengantar termos ke balai | Membawa sarapan ke halaman | Latah, menyuruh makan, lalu kembali mengaduk |
| Pak Darto | Memindahkan buku ronda dari lantai basah | Menghitung anak-anak di balai | Ikut ke halaman dengan buku catatannya | Mencatat kejadiannya, lalu meneruskan |
| Ucup | Mengejar layangan hias | Tidur di balai dengan mata setengah terbuka | Menerbangkan layangan | Menagih janji, lalu pergi lagi |
| Bang Togar | Lampunya naik turun lereng | Mengikat muatan di terminal | Membunyikan klakson dari seberang | Bercanda, tangannya tetap mengikat |
| Bapak-bapak tratag | Terdengar berteriak soal terpal | Menahan tiang | Selesai menambal jembatan gantung dengan bambu sisa tratag | Menyuruh minggir, lalu berterima kasih |
| Bu Ratmi, ibu Pak Surya | Belum terlihat | Duduk di bangku bambu, bersenandung | Datang ke halaman | Tersenyum, terus bersenandung |

### Delapan wilayah

**1. Tanjung: rumah dan halaman.** Hanya keluarga ini yang tinggal di sini. Atap genteng, talang seng, pipa yang menempel di tebing. Bekas Kakek ada di mana-mana dan semuanya punya fungsi: talang air, keranjang gantung, dudukan rumah.
Opsional: mencoba menarik keranjang gantung; membangunkan Mbok Jum; mengintip isi kulkas; mencoret tinggi badan di kusen; meniup debu dari radio Kakek.

**2. Tempuran.** Tidak ada yang tinggal di sini. Warga turun untuk mencuci karpet surau dan memancing. Batu licin, akar beringin, bambu lapuk. Hujan semalam menghanyutkan bilah kincir.
Opsional: lomba lompat batu; menyorot ikan dengan lampu loteng; membunyikan lonceng pancing; menemukan ukiran nama Kakek dan Nenek di batu cuci.

**3. Teras sawah.** Padi baru ditanam, bebek, orang-orangan sawah. Kakek membuat lima bak batu bertingkat supaya karung padi bisa naik dengan rakit. Sekarang orang memakai motor, jadi baknya berlumut.
Opsional: balapan dengan bebek; memakaikan topi ke orang-orangan sawah; membunyikan kaleng pengusir burung; membantu Ucup melepas layangan.

**4. Kampung atas.** Rumah papan bercat, gang sempit, jemuran yang lupa diangkat. Tiap rumah punya kesibukan pesta: menggoreng, menyetrika kostum, mencari sandal.
Opsional: mengembalikan rantang; mengangkat jemuran; mengintip latihan pidato Pak RT; menukar bohlam gapura; ikut mencicipi.

**5. Bawah tanah.** Dibuat Kakek dan warga untuk mengalirkan limpasan. Besi bercat merah berarti bisa dipegang. Coretan para penggali memuat nama, tanggal, dan skor main gaple.
Opsional: menyambung lagu dari gema pipa; memberi makan ikan buta; mencari nama ayah Pak Darto di dinding; naik lori sekali lagi hanya untuk iseng.

**6. Balai, pasar, terminal.** Tratag bambu, layar tancap, meja panitia, pedagang yang mengeringkan dagangan. Ini tempat paling ramai dan paling lucu.
Opsional: lempar gelang; mencoba kostum; menghitung ulang kembalian bersama tukang balon; foto berdua di lukisan pemandangan; membunyikan mikrofon.

**7. Jalan atas dan kebun.** Aspal pecah, kebun kol dan teh, pagar bambu penahan tanah. Bang Togar satu-satunya yang masih rutin lewat. Longsornya sudah retak sejak lama, terlihat dari tumpukan karung pasir.
Opsional: melambai ke orang kebun; mengumpulkan pita penunjuk angin; mendorong labu menggelinding; duduk di warung tanjakan.

**8. Pohon baikan.** Bangku untuk dua orang, lampion yang digantung warga tiap pesta, dan stasiun atas keranjang gantung. Kakek membuat bangku itu untuk berbaikan dengan Nenek.
Opsional: duduk berdua; menunjuk tempat yang sudah dilewati, lalu tokohnya mengomentarinya; membaca ukiran di sandaran; memantulkan cahaya ke kampung dan melihat siapa yang membalas.

## D. Alur perjalanan makro

### Tiga aturan rumah

Semuanya diperlihatkan sebelum dibutuhkan.

1. **Barang tetap, orang berubah.** Orang yang terjebak di dalam ikut mengecil. Barang selalu seukuran aslinya begitu lewat jendela, ke arah mana pun: karcis di tangan Damar menjadi selembar papan bagi Kirana, dan rantang, air keran, amplop, atau selimut dari dalam kembali besar begitu keluar. Yang lebih besar dari jendela tidak bisa masuk.
2. **Satu masuk, satu keluar.** Kalau tangan mereka bertemu di jendela, ukurannya ikut bocor. Tangan Kirana di luar membesar, jari Damar di dalam mengecil. Kalau keduanya terus menarik, mereka bertukar tempat. Tidak ada yang bebas, karena rumah tidak mau kosong. Yang di dalam boleh menyelinap keluar lewat jendela tanpa bertukar, tapi ia tetap sekecil jari dan harus kembali. Kalau rumahnya menciut lagi sampai jendelanya terlalu kecil untuk tangan, mereka tidak bisa bertukar sama sekali. Itu terjadi dari 6.6 sampai 7.4.
3. **Pintu melepas semuanya.** Pintu satu-satunya jalan keluar yang tidak meminta pengganti. Begitu dibuka, rumah kembali sebesar semula di tempat itu juga.

Aturan kedua menjawab kenapa kunci tetap dicari walaupun mereka bisa bertukar. Aturan ketiga menjawab kenapa pintunya tidak dibuka di bawah pohon.

### Dari halaman sampai kembali

| Pindah | Yang terlihat | Kenapa buntu | Kenapa memilih jalan ini | Yang berubah di dunia | Yang berubah di antara mereka | Dipakai lagi |
|---|---|---|---|---|---|---|
| Halaman ke Tempuran | Lampion pohon di seberang jurang. Keranjang gantung di halaman | Batang hanyut menghantam jembatan gantung waktu rumah mengecil. Keranjang tidak mau naik karena butuh beban dari atas | Pipa Kakek turun ke Tempuran, dan di seberangnya ada kampung | Jembatan gantung hilang | Dari marah menjadi terpaksa: "Tolong pegang sebentar" | Warga menambalnya, dan Pak Surya datang lewat situ |
| Tempuran ke teras | Lampu putih kincir, lalu Tangga Air | Jembatan timbang turun karena embernya kosong | Kincir mengisi ember, ember mengangkat jembatan | Kincir berbunyi lagi | Damar belajar mengikuti arahan Kirana | Bunyi kincir jadi penunjuk arah sampai akhir |
| Teras ke kampung atas | Atap rumah pompa dan bohlam merah pos ronda | Jalan tanah menjadi lumpur dan tidak kuat dipijak dengan beban | Rakit bisa naik lewat bak batu | Pintu bak yang mereka tutup menahan air hujan di parit | Mereka mulai bercanda | Parit yang penuh jadi masalah berikutnya |
| Kampung ke bawah tanah | Kedip proyektor balai di bawah | Parit meluap, jalan turun ke balai jadi sungai kecil. Sebagian gara-gara mereka | Mereka mau membereskan sumbat yang mereka perparah, dan salurannya memang keluar di balai | Air kampung surut | Damar membaca buku ronda dan tahu ia tidak sendirian | Pak Darto mencatat jasa mereka |
| Bawah tanah ke balai | Titik cahaya di ujung gorong-gorong | Sumbat akar dan sampah | Hanya ada satu arah: ikut air turun | Matahari sudah terbit | Mereka percaya tanpa melihat | Air bersih mengalir di belakang balai |
| Balai ke terminal | Gapura, dan angkot hijau di baliknya | Tratag miring menutup gapura. Anak-anak masih di bawahnya | Membantu dan lewat adalah pekerjaan yang sama | Tratag berdiri, pesta bisa jalan | Tangan Damar gemetar. Mereka bertukar tempat | Anak-anak mengenali bayangan Kirana di kabut |
| Terminal ke jalan atas | Jalan berkelok ke arah pohon | Jaraknya jauh dan jalurnya menanjak. Kirana belum kuat berjalan sejauh itu | Bang Togar memang mau mengantar layangan hias ke atas | Kabut naik. Di warung tanjakan rumah menciut lagi | Kirana membaca kuitansi dari tas Damar. Mereka bertengkar untuk kedua kalinya | Klaksonnya terdengar lagi waktu mereka pulang |
| Jalan atas ke pohon | Pohon tepat di atas mereka | Tanah longsor menutup jalan | Kebun masih bisa didaki, dan anginnya mulai naik | Kabut robek | Mereka berangkat tanpa bicara. Damar menemukan uang Kirana, mereka saling mengaku, rumah kembali sebesar koper, lalu mereka bertukar lagi | Layar layangan jadi rem keranjang |
| Pohon ke rumah | Petak kosong di seberang, Pak Surya di jalan | Pintu tidak bisa dibuka di sini: baru diputar sedikit, rumah membengkak dan bangku Kakek retak | Keranjang gantung sekarang punya beban dari atas | Rumah kembali ke tanahnya | Memutuskan bersama | Semua yang dilewati terlihat dari udara |

### Rahasia terbuka karena bertukar tempat

Selama Damar di luar dan Kirana di dalam, masing-masing cuma tahu dunianya sendiri. Begitu bertukar, masing-masing menemukan rahasia yang lain di tempat yang biasa ditinggali orang itu.

- Damar melepas tasnya sebelum bertukar karena bahunya gemetar, jadi Kirana yang membawanya. Di warung tanjakan, kuitansi rumah sakit jatuh dari dalamnya.
- Tas kecil Kirana tertinggal di dalam bersama Damar. Tiket pulangnya untuk sore itu juga.
- Damar mencari jarum untuk menambal layar. Ia membuka kaleng biskuit, karena semua orang tahu isi kaleng biskuit itu alat jahit. Dasarnya terlalu tebal. Di bawahnya ada dua puluh empat amplop kiriman Kirana sebelum Nenek meninggal, dengan catatan Nenek.

Damar yang menemukannya, jadi orang yang selama ini merasa ditinggal tahu sendiri bahwa adiknya dulu membantu tiap bulan. Pertanyaannya sudah terbuka sejak warung tanjakan ("Kiriman apa?"), jadi kaleng itu menjawab sesuatu yang sedang ditunggu pemain.

### Tentang akhir

Keputusan rumah tetap seperti di `cerita-lengkap.md`: belum dijual, belum dibatalkan, Pak Surya memberi waktu seminggu. Yang ditambahkan cuma ibunya. Ia sudah terlihat di balai, bersenandung lagu yang sama dengan Nenek, karena dulu mereka menyanyikannya bersama tiap pesta. Lagunya untuk dua suara. Kirana mengira ia lupa sambungannya, padahal Nenek memang berhenti di situ untuk memberi giliran temannya. Oyen baru tenang kalau Kirana dan Damar menyanyikan dua bagian itu.

## E. Rancangan traversal per rangkaian

Tiap rangkaian punya satu kata kerja yang tidak dipinjam rangkaian lain. Dua beat di tiap tabel ditandai: **balik** untuk beat yang membalik aturannya, dan **puncak**.

| # | Tempat | Kata kerja | Arah gerak | Yang membedakan |
|---|---|---|---|---|
| 1 | Rumah dan talang | Memiringkan | Naik di dalam, turun di luar | Pelajaran dasar, ruang akrab |
| 2 | Tempuran | Menyorot | Turun, berputar, menumpang roda | Rumah menjadi satu-satunya lampu |
| 3 | Tangga Air dan kampung | Mengapung | Naik bertingkat, pelan | Rumah menjadi perahu, Kirana menjadi pemberatnya |
| 4 | Bawah tanah | Menggulingkan | Turun, terseret | Dinding menjadi lantai |
| 5 | Balai | Menyelipkan | Berlapis, sempit | Barang kecil menjadi bangunan, orang kecil menjadi raksasa |
| 6 | Angkot | Mengikat | Mendatar, lantainya yang bergerak | Peran tertukar untuk pertama kali |
| 7 | Lereng | Menumpang angin | Naik, melayang | Aturan yang sama, tubuh yang berbeda |
| 8 | Pohon dan keranjang | Melepas | Meluncur turun melintasi seluruh peta | Semua kata kerja kembali sebentar |

Singkatan di tabel: D = Damar, K = Kirana. Durasi dalam menit dan semuanya perkiraan.

### Rangkaian 1. Rumah dan talang (31 menit)

Bahan yang sudah ada di build: memiringkan rumah, lemari jembatan, ruang tangga ambruk, loteng. Yang baru: talang tebing dan adegan jari di jendela.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 1.1 Genteng bocor | Atap, mendatar | Menambal, lalu memasang papan DIJUAL sebelum ada tetangga yang bangun | Berjalan dari bus menyeberangi jembatan gantung yang berderit | Belum ada. Dua orang di dua tempat | Gerak dasar | D: genteng mana dulu. K: berhenti melihat atau terus | Terpeleset ke tumpukan jerami | Air menetes, lampion pohon menyala | Semua tujuan terlihat dalam satu putaran kamera | 3 |
| 1.2 Ribut | Halaman | Menutupi papan, membereskan ember | Mendekati papan, mengambil mapnya | Keduanya bebas bergerak selama bertengkar | Benda ikut bergetar mengikuti nada suara | Boleh saling mendekat atau menjauh. Reaksi rumahnya beda | Tidak bisa gagal | Jendela bergetar sebelum rumah mengecil | Keduanya benar tentang fakta, salah tentang niat | 4 |
| 1.3 Rumah mengecil | Halaman dan ruang tamu | Menahan pintu, lalu mengangkat rumah | Mencoba kunci sampai patah, menarik serpihannya | D mencongkel pintu dan plafon di atas K retak, jadi cara itu berhenti. D mengangkat, K merasakan lantai naik | Mengangkat rumah | K: melompat atau berpegangan waktu pertama diangkat | K terlempar ke sofa | Jembatan gantung putus terdengar, lalu terlihat | Panik yang lucu | 3 |
| 1.4 Lubang di lantai | Ruang tamu, mendatar | Memiringkan pelan sampai lemari bergeser | Berpegangan, lalu menyeberang di atas lemari | Miring terlalu cepat membuat K ikut merosot | Miring (latihan aman) | K: sisi mana untuk berpegangan | Lemari balik ke dinding | Bekas gesekan di lantai | Pertama kali harus bicara | 3 |
| 1.5 Tangga ambruk | Ruang tangga, naik 11 m ukuran K | Melompat dan memantul di kasur | Melompat bersamaan supaya terlempar ke pijakan atas | Lompatan harus bareng | Lempar bareng | Dua urutan pijakan: jemuran atau rak koper | Jatuh ke bordes terakhir | Debu turun waktu D mendarat | Tertawa pertama, langsung ditahan. K menemukan catatan kunci, kaleng biskuit, dan kamar Nenek yang dikunci | 6 |
| 1.6 Loteng | Loteng, berputar | Memutar badan supaya jendela loteng menghadap lampu yang dicari | Mengintip lewat jendela bundar dan mencocokkan lampu dengan gambar Kakek | D mengarahkan, K menamai: kincir, balai, pohon | Mengenali lampu | Lampu mana dicari dulu | Tidak bisa gagal. Yang salah dikomentari | Warna dan kedip tiap lampu | Peta dunia dikenali sebagai titik cahaya | 4 |
| 1.7 Jari di jendela | Tepi tebing | Mencoba memanjat sendiri dengan satu tangan, tergelincir, empat jarinya masuk jendela | Menangkap jari-jari itu | Kalau dua-duanya menarik, ukuran mereka bocor sesaat | **Balik**: yang di dalam dan luar ternyata bisa tertukar | Siapa yang melepas duluan | Dilepas sendiri sesudah tiga detik | Tangan K membesar di layar D | "Tolong pegang sebentar." D menolak bertukar | 2 |
| 1.8 Talang tebing | Tebing, turun 45 m | Meluncur di talang, berpindah pipa, menaruh rumah di dudukan | Berlari ke sisi yang berlawanan supaya rumah tidak tersangkut | **Puncak**: miring untuk melewati celah, lurus lagi sebelum sambungan | Miring sambil bergerak | Talang pendek yang curam atau pipa panjang yang landai | Mendarat di semak, mulai dari dudukan terakhir | Tetesan air menunjukkan sambungan yang longgar | Halaman menjauh, lampu rumah tetangga hilang | 6 |

Bukan sekadar lompatan, karena jalurnya ditentukan oleh kemiringan yang dirasakan dua orang. Penutupnya sunyi: dasar lembah gelap, dan satu-satunya cahaya adalah jendela rumah.

### Rangkaian 2. Tempuran (34 menit)

Bahan yang sudah ada: kaca pembesar, sulur, jamur, ketapel, batang hanyut, gagak, teratai, tiga bilah. Yang baru: suasana malam, rumah sebagai lampu sorot, menumpang roda.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 2.1 Akar beringin | Turun, berkelok | Menuruni akar dengan rumah di punggung | Menggantung lampu loteng di jendela yang diminta | D cuma melihat sejauh sinarnya | Menyorot (latihan aman) | Akar lebar atau celah batu | Merosot ke lumut | Batu basah berkilat kalau disorot | Takut gelap, tidak ada yang mau mengaku | 4 |
| 2.2 Mercusuar | Pulau batu, berputar | Menaruh rumah di dudukan, lalu lari tanpa beban | Memutar kaca pembesar dari loteng | Untuk pertama kali D meninggalkan rumah | Sorot jarak jauh | D: arah mana dijelajahi dulu | Gelap total membuat D berhenti di tempat | Mata ikan, lonceng pancing, bilah basah memantul | K sendirian di dalam, dan ia mengatakannya | 3 |
| 2.3 Bilah di arus | Sungai, mendatar | Menumpang batang hanyut dan mengait bilah | Membuka keran supaya air rumah mendorong batang | Air dan sorot harus bergantian, karena tangan K cuma dua | Arus dan sorot | Menyergap di pusaran pertama atau kedua | Terbawa ke tepi landai | Buih berputar searah pusaran | Bilah pertama, tos lewat jendela | 6 |
| 2.4 Bilah di tebing | Naik 12 m | Menembak tali, memanjat di antara gagak | Mengusir gagak dengan sorot, tapi pijakan D jadi gelap | **Balik**: cahaya yang menolong satu tempat menggelapkan tempat lain | Memilih yang disorot | Memanjat dalam gelap atau menunggu giliran terang | Turun ke pasak terakhir | Gagak bersuara sebelum menyambar | D harus percaya pada hitungan K | 7 |
| 2.5 Gerobak di teratai | Kolam, melingkar | Berjalan di daun, mengungkit gerobak | Menjaga tiga bunga tetap terbuka dengan satu sinar yang berpindah | K mengatur urutan, D mengikuti | Bunga menutup perlahan | Rute dalam atau rute luar | Tercebur, dilempar ikan mas ke tepi | Daun gemetar sebelum menutup | Lucu sesudah tegang | 5 |
| 2.6 Menumpang roda | Naik dan berputar 12 m | Memasang bilah sambil menumpang roda yang mulai bergerak | Mengatur bukaan air: terlalu besar melempar D, terlalu kecil berhenti | **Puncak**: lantai D bergerak menurut tangan K | Arus, sorot, dan tempo | Memasang dari atas atau dari bawah | Roda membawa D turun ke kolam | Bunyi kayu makin rapat kalau terlalu cepat | Kincir hidup, bunyinya terdengar sampai kampung | 5 |
| 2.7 Jembatan timbang | Menyeberang, naik | Menyeberang di atas papan yang naik dengan ember penuh | Membuang atau menambah air ember lewat talang rumah | Rumah ikut menambah berat di sisi mana pun D berdiri | Penutup: berat dan air | Cepat sebelum penuh atau pelan sesudah seimbang | Papan turun lagi pelan-pelan | Tinggi ember terlihat dari kedua sisi | Mereka sampai di tanah yang bukan milik rumah | 4 |

Tiga bilahnya tetap ada, tapi tiap bilah menguji hal lain: membagi tangan, membagi cahaya, mengatur urutan. Kalau waktu produksinya kurang, bilah kedua dan ketiga digabung, bukan dipendekkan semuanya.

### Rangkaian 3. Tangga Air dan kampung (27 menit)

Bahan yang sudah ada: air di dalam rumah, keran, pintu air, pematang, warga. Yang baru: rumah mengapung dan bak bertingkat.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 3.1 Bak pertama | Naik 1 tingkat | Menaruh rumah di rakit gedebok, membuka pintu bambu | Menyumbat pintu kucing supaya air tidak masuk | Pintu dibuka sebelum disumbat berarti rumah kemasukan air | Mengapung (latihan aman) | Urutan menyumbat | Air dibuang, coba lagi | Garis lumut menunjukkan tinggi air | Rumah ternyata enak dipakai jadi perahu | 3 |
| 3.2 Tangga Air | Naik 4 tingkat, zigzag | Berlari di pematang, membuka pintu atas, menutup pintu bawah, mendorong dengan galah | Menimba air masuk atau keluar supaya rakit tidak miring | Tiap tingkat butuh dua pintu dan satu rumah yang seimbang | Mengapung dan memberi tahu waktu | Jalur bak utama atau bak samping yang lebih cepat tapi beriak | Rakit turun satu tingkat, tidak lebih | Suara bak hampir penuh | Pemandangan melebar setiap naik satu tingkat | 6 |
| 3.3 Jembatan rendah | Mendatar | Menahan rakit melawan arus | Sengaja memasukkan air supaya rumah tenggelam separuh dan lolos di bawah jembatan | **Balik**: air yang tadi dibuang sekarang diundang masuk | Pemberat | Seberapa dalam berani tenggelam | Atap tersangkut, air dibuang, ulangi | Antena menyentuh papan jembatan | K berenang di ruang tamu dan tertawa | 4 |
| 3.4 Gang jemuran | Kampung, berkelok | Membawa rumah di antara kain basah yang berkibar | Menarik kain dari jendela dengan penjepit | Kain yang ditarik K membuka jalan D dua langkah berikutnya | Waktu dan angin | Lewat kolong rumah atau lewat pagar | Terbungkus sprei, dibuka pemiliknya | Bayangan orang di balik kain | Warga kaget, mengintip, lalu kembali bekerja | 3 |
| 3.5 Warung | Jeda | Duduk, menerima teh | Menurunkan rantang, atau tidak | Tidak ada tantangan | Jeda | Mampir atau lewat | Tidak ada | Bau masakan digambarkan lewat uap dan suara | Bu Minah pernah mengantar makanan | 3 |
| 3.6 Pos ronda | Naik ke pos dan talangnya, berlapis | Menahan pintu melawan air, memindahkan rak, memanjat talang | Menjepit tali buku dari ambang jendela supaya tidak hanyut, menyambung talang bocor dengan sendok dan selang | **Puncak**: air naik terus, dan buku cuma aman kalau dua-duanya bergerak | Mengapung, pemberat, dan waktu | Buku dulu atau kentongan dulu | Rak hanyut ke teras, bukunya tetap selamat | Empat ketukan kentongan berarti banjir | D membaca "Jaga rumah Nenek. Sampai Kirana pulang." Baris terakhirnya mencatat K berhenti di jembatan, sesuai ulah pemain di 1.1 | 5 |
| 3.7 Kisi rumah pompa | Turun sedikit | Mengikuti arus, mengangkat daun dari kisi | Menjatuhkan kertas dari jendela untuk melihat arahnya | Dua-duanya melihat air tidak turun secepat datangnya | Penutup | Mengaku ke Pak Darto soal pintu bak, atau diam | Tidak ada | Kertas berputar di depan kisi lalu tersedot | Mereka turun karena merasa ikut salah | 3 |

Pintu bak yang mereka tutup di Tangga Air ikut membuat parit penuh. Hujan tetap sebab utamanya, dan Pak Darto mengatakannya. Mereka tidak dihukum, cuma tidak bisa pura-pura tidak tahu.

### Rangkaian 4. Bawah tanah (33 menit)

Bahan yang sudah ada: lori, lampu, akar, rakit sumur, pintu air. Yang baru: menggulingkan rumah.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 4.1 Lori | Turun landai | Melepas rem dan memilih wesel | Menjalankan lori dengan berat badannya | D di wesel, K di laju | Lori (latihan aman) | Jalur kiri atau kanan, bertemu lagi | Lori mundur ke stasiun | Besi merah bisa dipegang | Suara hujan menjauh | 3 |
| 4.2 Kelelawar | Lorong, mendatar | Berjalan dalam gelap, meraba besi merah | Memadamkan lampu, menyalakannya cuma sekejap | **Balik**: lampu yang menolong di Tempuran sekarang mengundang masalah | Menahan diri | Berani jalan jauh dalam gelap atau sering berkedip | Diusir balik satu ceruk | Sayap berdesir sebelum terbang | K takut gelap, D memandu lewat suara | 5 |
| 4.3 Akar dan pipa | Naik turun di sela pipa | Memotong akar waktu tegangannya turun | Membuka keran pelepas tekanan di sisi dalam | Bergantian, tidak bisa bersamaan | Tekanan | Akar mana dulu | Semburan mendorong ke ceruk | Pipa bergetar, jarum pengukur naik | Coretan Kakek, nama ayah Pak Darto, dan "Kopi: Ratmi" | 4 |
| 4.4 Rakit sumur | Turun berputar | Pindah sisi di rakit | Pindah sisi di dalam rumah | Sisi yang sama untuk turun, sisi berlawanan untuk memutar | Berat dua lapis | Berhenti di ceruk harta atau terus | Rakit balik ke ceruk atas | Bekas aus di dinding | Tempat paling dalam di dunia ini | 5 |
| 4.5 Gorong-gorong | Turun, rumah berguling | Merangkak sambil menggulingkan rumah seperempat putaran | Berlari dari lantai ke dinding ke langit-langit supaya pintu dalam terbuka pada waktunya | Tiap putaran mengubah peta K dan menentukan ruas D berikutnya | Menggulingkan. Diajarkan satu putaran di tempat datar dulu | Berguling ke kiri atau kanan, dua-duanya bisa selesai | K jatuh ke kasur, putaran terakhir diulang | Lampu gantung selalu menunjuk ke bawah yang sebenarnya | Rumah yang paling dikenal menjadi tempat asing | 8 |
| 4.6 Sumbat | Ruang bulat, berlapis | Memutar sumbat bersama rumah yang sudah terjepit di dalamnya | Menarik simpul akar dari jendela pada posisi yang benar | **Puncak**: tekanan, putaran, dan gelap jadi satu | Gabungan 4.2 sampai 4.5 | Simpul mana dilepas lebih dulu | Sumbat balik setengah putaran | Air merembes di sisi yang mulai longgar | Damar bilang, "Ikut kamu aja" | 6 |
| 4.7 Terseret keluar | Meluncur | Berpegangan ke rumah yang hanyut | Membuka jendela belakang supaya rumah tidak tenggelam | Refleks bersama | Penutup, singkat | Tidak ada | Tidak bisa gagal | Titik cahaya membesar | Dari gelap langsung ke matahari terbit | 2 |

### Rangkaian 5. Balai (30 menit)

Bahan yang sudah ada: warga, tali, memanjat, dan permainan foto yang sudah menampilkan Kirana kecil di luar rumah. Yang baru: barang lewat jendela, bayangan, dan bertukar tempat.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 5.1 Dikeringkan | Jeda | Dikerubungi handuk. Bibirnya ikut bergerak waktu lagunya terdengar | Mengisi bagian lagu yang dikosongkan Bu Ratmi | Menjawab pertanyaan warga bergantian | Jeda | Jawab jujur atau bercanda | Tidak ada | Senandung ibu di bangku bambu | Tempat paling ramai sesudah tempat paling sunyi | 2 |
| 5.2 Kolong panggung | Merayap, berlapis | Mendorong rumah di sela kotak kostum | Melepas kancing dan resleting yang menyangkut | K membuka, D mendorong | Menyelip | Lewat kostum barongan atau kotak alat musik | Kotak kostum jatuh, bunyinya lucu | Kain bergerak di celah yang benar | Barongan ternyata berisi bapak-bapak tidur | 3 |
| 5.3 Barang lewat jendela | Dalam rumah, naik | Memilih barang dari meja panitia | Memasang tusuk sate, karcis, dan jepit jemuran sebagai jembatan ke atap | D tidak bisa membangun, K tidak bisa mengambil | Menyelipkan. Diajarkan dengan satu karcis | Bentuk jembatannya bebas selama kuat | Jembatan patah, barang masih ada | Barang terlihat kecil di layar kiri, besar di layar kanan | K jadi tukang, D jadi kurir. Mereka menertawakannya | 5 |
| 5.4 Roda lampion | Panggung, naik berputar | Memutar roda hias untuk menaikkan rumah | Pindah dari atap ke kotak katrol, menarik pasak yang macet | Kotak katrol cuma cukup untuk orang kecil | Waktu putaran | Turun lewat tali atau lewat lampion | K mendarat di jaring dekorasi | Lampion yang mati menandai sisi macet | K keluar rumah tapi tetap kecil. Ia melihat betapa besar kakaknya | 4 |
| 5.5 Raksasa di layar | Bawah tratag, berlapis | Menahan tiang, menggeser ganjal selangkah demi selangkah | Berdiri di depan proyektor. Bayangannya raksasa dan memanggil anak-anak keluar | **Balik dan puncak**: yang paling kecil jadi paling besar. Anak-anak cuma bergerak waktu tiang diam | Bayangan dan tahanan | Gaya bayangan mana untuk kelompok mana | Tiang turun ke ganjal terakhir, anak-anak kembali duduk | Terpal berderit sebelum turun | K dibutuhkan, dan terlihat. Sekejap ada bayangan kucing raksasa di belakangnya | 7 |
| 5.6 Tratag berdiri | Tarik ke atas | Menarik tali bersama warga | Memberi aba-aba dengan bayangan | Seluruh balai ikut irama | Penutup | Irama cepat atau pelan | Tidak bisa gagal | Musik menyusul irama tarikan | Kampung bekerja bersama mereka. Bapak-bapak menawarkan menambal jembatan, D menolak | 3 |
| 5.7 Bertukar | Belakang balai, sunyi | Tangannya gemetar. Ia melepas tasnya, rumah hampir jatuh, lalu ia mengulurkan tangan | Menangkapnya, dan tidak melepas | Dua-duanya harus menahan tombol | Bertukar tempat, sudah dikenal sejak 1.7 | D boleh menarik tangannya. K menunggu sampai ia siap | Tidak bisa gagal | Tangan mereka berubah ukuran di dua layar | "Gantian." | 3 |
| 5.8 Belajar lagi | Lapangan balai | Di dalam: belajar berlari di lantai miring | Di luar: mengangkat, menaruh, menjaga keseimbangan | Masing-masing mengajari yang biasa ia kerjakan | Kontrol tertukar di tempat aman | Boleh main bola plastik dengan rumah di tangan | Tidak ada hukuman | Anak-anak menirukan cara K berjalan | K tahu beratnya. D tahu rasanya diayun orang. K menerima tawaran menambal jembatan | 3 |

### Rangkaian 6. Angkot (25 menit)

Bahan yang sudah ada: tidak banyak. Kabut dan jalan menanjak bisa memakai cara gambar latar yang dipakai jendela sekarang. Yang baru: lantai yang bergerak dan tali.

| Beat | Ruang dan arah | Aksi D (di dalam) | Aksi K (di luar) | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 6.1 Terminal | Berkelok, naik ke atap | Merapatkan barang yang bergeser | Membawa rumah di antara karung, ayam, dan penumpang | K belajar jalan pelan demi D | Menggendong (latihan aman) | Lewat bangku atau lewat kolong terpal | Ditangkap tukang parkir | Orang menepi sebelum K lewat | Orang memanggil K "adiknya Damar" | 4 |
| 6.2 Mengikat | Atap angkot | Memberi tahu sisi yang longgar dengan mengetuk dinding | Memilih tiga titik ikat dan urutannya | Ikatan diuji Bang Togar dengan digoyang | Mengikat | Ikatan pendek dan kaku, atau panjang dan lentur | Tali kendur, ikat ulang | Kait yang sudah aus mengilap | Bang Togar bertanya soal amplop. K bilang nanti. Satu karung bergerak sendiri | 4 |
| 6.3 Kabel dan dahan | Mendatar, lantai bergerak | Membuka kamar Nenek, satu-satunya jendela yang menghadap depan, lalu menyorot menembus kabut | Rebah, berdiri, melompati lampion yang lepas | Peran di Tempuran sekarang tertukar | Sorot dan gerak | Sisi jurang yang lapang atau sisi tebing yang rendah | Terguling ke tumpukan terpal | Klakson tiga nada sebelum belokan | D membuka pintu yang tiga tahun ia kunci, karena K butuh lampunya | 5 |
| 6.4 Di atas kabut | Jeda | Bersandar di jendela | Duduk di atap | Tidak ada tantangan | Jeda | Mau bicara atau diam saja | Tidak ada | Seluruh tapal kuda muncul dari kabut | Rumah mereka ternyata cuma sebuah tanjung kecil. D melihat tiket pulang K dan tidak bilang | 2 |
| 6.5 Tanjakan mundur | Naik, lalu merosot mundur | Menyorot batu dan bekas ban di belakang, berpegangan pada rumah yang miring | Melepas ikatan ganjal satu per satu dan melemparnya ke bawah roda | **Balik dan puncak**: ikatan yang tadi dikencangkan sekarang harus dilepas dengan urutan benar | Melepas ikatan | Ganjal kayu yang jauh atau karung pasir yang dekat | Angkot merosot ke ganjal sebelumnya | Mesin batuk dua kali sebelum merosot | Seluruh penumpang ikut berteriak dan membantu | 5 |
| 6.6 Warung tanjakan | Jeda | Mendengar tasnya jatuh | Memungut kuitansi dan membacanya | D tidak bisa mengambilnya dari dalam | Jeda | K: langsung bertanya atau menunggu | Tidak ada | Tas yang selalu ia jaga, terbuka | "Kiriman apa?" Dua-duanya jujur dan mengira yang lain bohong. **Rumah menciut lagi** sebesar kotak sepatu | 3 |
| 6.7 Longsor | Berhenti | Melihat dari jendela | Melepas ikatan terakhir | Bang Togar menitipkan layangan hias dan talinya | Penutup | Tidak ada | Tidak ada | Karung pasir yang sudah terlihat dari bawah | Sisanya ditempuh sendiri | 2 |

### Rangkaian 7. Lereng (27 menit)

Bahan yang sudah ada: menerbangkan layangan, jembatan pematang, rumah yang berayun. Yang baru: lompatan yang ditopang angin.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 7.1 Membaca angin | Teras kebun, naik | Di dalam: membuka dan menutup jendela | Di luar: melompat dari teras ke teras | Jendela terbuka berarti lompatan K lebih jauh | Angin (latihan aman) | Menunggu embusan atau lompat pendek sendiri | Turun satu teras ke tumpukan daun | Pita, rumput, dan kabut bergerak lebih dulu | Mereka tidak bicara. Tanda cuma lewat ketukan. Rumah yang lebih kecil lebih gampang ditarik angin | 3 |
| 7.2 Lompat layang | Naik 25 m, melayang | Memasang dan melipat layar layangan | Berlari, melompat, mendarat | Layar dibuka terlalu cepat menarik K ke samping | Layar dan lompatan | Jalur teras yang lebar atau punggung batu yang tinggi | Melayang turun ke teras yang sudah dilewati | Layar mengepak sebelum embusan besar | Dua-duanya kelepasan tertawa, lalu ingat sedang marah | 5 |
| 7.3 Jembatan bambu | Mendatar, angin samping | Melipat layar dan membuka jendela seberang | Merunduk, berjalan di antara embusan | Embusan menghantam rumah, bukan orangnya | Angin samping | Lewat atas jembatan atau bergantung di bawahnya | Terayun ke tiang aman | Bambu bersiul sebelum embusan | Layar robek. Harus ditambal | 4 |
| 7.4 Gubuk dan kaleng | Jeda | Mencari jarum, menemukan uang kiriman K di dasar kaleng | Menunggu di luar, tahu dari diamnya D | Tidak ada tantangan | Jeda dan percakapan | Siapa bicara lebih dulu | Tidak ada | Kaleng yang sejak awal terlalu berat | Dua orang mengakui bagiannya. Rumah kembali sebesar koper, layarnya ditambal selimut perca jadi lebih lebar | 5 |
| 7.5 Gantian | Depan gubuk | Mengulurkan tangan dari dalam | Menarik | Sekarang dua-duanya langsung menahan | Bertukar tempat | Tidak ada | Tidak ada | Gerakan yang sama dengan 5.7, dua kali lebih cepat | Berbagi beban sudah jadi kebiasaan | 1 |
| 7.6 Kabut dan cermin | Punggung batu, naik | Di luar: menunggu, lalu bergerak mengikuti bayangan | Di dalam: memantulkan matahari dengan cermin Kakek | Pijakan terlihat sebagai bayangan di kabut, dan bergeser kalau cerminnya bergeser | Cahaya, kali ini matahari | Memantulkan ke jalur dekat atau mencari jalur jauh | Turun ke batu terakhir | Bayangan mereka berdua membesar di kabut | Anak-anak di bawah melihat raksasa itu lagi dan bersorak | 5 |
| 7.7 Rumah layang-layang | Punggungan, naik curam | Memanjat dengan rumah melayang di ujung tali di atasnya | Mengemudikan rumah dengan layar dan jendela, memberi tarikan ke atas | **Balik dan puncak**: D yang berat menjadi jangkar. Rumah yang selalu ia pikul sekarang mengangkatnya | Semua aturan angin | Tali panjang untuk tarikan kuat atau pendek untuk kendali | Rumah turun, D merosot ke pasak terakhir | Tali bernada tinggi kalau terlalu tegang | Beban itu berubah jadi pertolongan | 4 |

### Rangkaian 8. Pohon, Oyen, keranjang (30 menit)

Bahan yang sudah ada: Oyen dengan tiga babaknya, meluncur di tali, balon yang melintasi udara. Yang baru: perjalanan keranjang gantung.

| Beat | Ruang dan arah | Aksi D | Aksi K | Saling membantu | Mekanik | Pilihan | Gagal dan pulih | Petunjuk | Tujuan dramatis | Mnt |
|---|---|---|---|---|---|---|---|---|---|---:|
| 8.1 Kunci dicoba | Pohon, naik pendek | Mencari di antara tujuh lampion, enam kertas dan satu kaleng, lalu memutar kunci dari luar | Mendorong palang dari dalam | Kunci dan palang harus digerakkan bersama | Pintu | Lampion mana dibuka dulu | Lampion kosong berisi doa pesta tahun lalu | Satu lampion menggantung lebih rendah | Rumah membengkak, bangku Kakek retak, mereka cepat menutupnya | 4 |
| 8.2 Pak Jago | Jeda | Menaruh tangan di dinding rumah | Mengetuk, dan ayam kaleng ikut bergetar | Mereka menyimpulkannya berdua | Jeda | Siapa yang mengetuk | Tidak ada | Pak Jago selalu tahu yang di dalam, tapi salah tentang yang di luar | Ia mengaku suara rumah, tahu soal amplop dan ikut diam, dan takut dijual | 2 |
| 8.3 Oyen | Pelataran stasiun, melingkar | Lari di tepi jurang, memanjat dahan dan mengikatnya, lalu menyanyikan bagian Nenek sambil mendekat pelan | Melepas cakar dari jendela, berlari menyeimbangkan rumah yang digigit, lalu menyanyikan bagian Bu Ratmi | **Balik**: melawan membuatnya membesar, mendekat pelan membuatnya mengecil | Tiga babak: merebut, menggondol, lagu dua suara | Memancing dengan baju Nenek atau menunggu | Rumah tergores, mulai dari awal babaknya | Telinga dan ekor sebelum menerkam | Ia tidak mau kehilangan lagi, dan menyimpannya sendirian seperti D | 8 |
| 8.4 Beban yang cukup | Stasiun atas | Menaruh rumah dan mendorong keranjang | Menggeser barang ke depan | Keranjang bergerak begitu Oyen ikut naik | Berat. Alat yang gagal pada menit pertama | Tempat duduk Oyen | Tidak ada | Keranjang bawah bergoyang di seberang | Yang tadi menghalangi ternyata yang kurang | 2 |
| 8.5 Melintasi jurang | Turun 75 m, 250 m | Mengerem, memiringkan badan, mendorong keranjang lepas dari sambungan tengah | Membuka layar sebagai rem, menimba air untuk meringankan, memantulkan cahaya ke halaman | **Puncak**: miring, air, angin, dan cahaya masing-masing sekali | Semua kata kerja | Cepat dan berayun atau pelan dan lama | Berhenti di sambungan tengah, lanjut dari situ | Semua tempat terlihat di bawah, berurutan | Mbok Jum lewat di keranjang naik, tidak peduli. Di bawah, warga menambal jembatan gantung | 6 |
| 8.6 Pintu | Halaman, diam | Menaruh rumah di tanahnya, memutar kunci | Mendorong palang | Gerakan yang sama dengan 8.1, kali ini tidak dihentikan | Pintu | Siapa menghitung | Tidak bisa gagal | Lantai tidak bergetar lagi | Rumah kembali besar, K keluar, garis tengah layar hilang | 3 |
| 8.7 Pak Surya | Halaman | Menjawab bersama | Menjawab bersama | Papan cuma turun kalau diangkat dua orang | Percakapan | Urutan yang disampaikan, bukan hasilnya | Tidak ada | Bu Ratmi yang bersenandung, tulisan miring di papan | Papan itu tulisan Nenek. Jadi "BELUM DIJUAL", dan minggu depan punya jam | 3 |
| 8.8 Sarapan | Halaman | Menggelar tikar, lalu naik ke atap | Menempel foto di album, lalu mengoper genteng | Bebas | Penutup | Duduk di mana, dengan siapa | Tidak ada | Air menetes ke teh | Gambar terakhir membalas 1.1: menambal genteng, kali ini berdua | 2 |

Rangkaian ini tidak menambah aturan. Kesulitannya datang dari pergantian cepat antara hal yang sudah dikuasai, jadi terasa sebagai pembuktian.

## F. Alur tokoh dan rahasia

| Tokoh | Awal | Titik ubah | Akhir |
|---|---|---|---|
| Damar | Memasang papan diam-diam supaya tidak ditanya. Menolak bertukar tempat | Mengulurkan tangan di balai. Menemukan uang Kirana di gubuk | Membiarkan orang lain ikut memikul |
| Kirana | Datang tanpa kabar, dengan tiket pulang sore itu juga | Menjadi raksasa di layar tancap. Merasakan berat rumah, lalu bertengkar soal kuitansi | Ikut memutuskan tanpa berjanji pindah pulang. Ia memberi hari dan jam |
| Pak Jago | Sok tahu tentang dunia luar dan sering salah | Ditanya soal amplop dan mengelak | Mengaku ikut diam dan takut, lalu tetap cerewet |
| Oyen | Mengikuti bau baju Nenek dari jauh | Rumah membengkak di bawah pohon dan membuatnya panik | Pulang sebagai penumpang |
| Bu Minah | Mengantar makanan tanpa bilang | Ditanya Damar | Sarapan diantar terang-terangan |
| Pak Darto | Mengira Damar sudah tahu soal ronda | Bukunya diselamatkan | Menulis dua nama baru di jadwal |
| Ucup | Menagih janji | Layangannya dibetulkan, atau tidak | Menerbangkannya sendiri |
| Bang Togar | Cuma terlihat sebagai lampu di seberang | Mengangkut mereka, dan menyebut amplop yang dulu ia antar | Membunyikan klakson waktu keranjang lewat |
| Pak Surya dan ibunya | Nama di pesan, lalu seorang nenek di bangku | Ibunya mengenali senandung Kirana | Memberi waktu seminggu |

### Petunjuk sampai pengungkapan

| Petunjuk | Dugaan pemain | Terungkap | Dampak |
|---|---|---|---|
| Rantang di dapur, jemuran Damar pernah dilipat orang | Ada yang suka membersihkan rumah | Warung (3.5) atau buku ronda (3.6) | Damar tahu ia tidak sendirian |
| Damar tidak pernah melepas tasnya | Isinya surat jual rumah | Kuitansi di warung tanjakan (6.6) | Kirana marah pada diamnya, dan rumah menciut lagi |
| Kaleng biskuit terlalu berat. Kirana membukanya di awal: isinya alat jahit, dan mereka tertawa | Cuma lelucon | Dasar palsu di gubuk (7.4) | Damar tahu Kirana dulu mengirim tiap bulan, dan Kirana tahu Damar tidak pernah diberi tahu |
| Pak Jago tahu isi rumah, tapi menebak dunia luar dengan salah | Ia memang sok tahu | Getaran di pohon (8.2) | Pemain menoleh ke semua ucapannya |
| Jari yang mengecil di jendela (1.7) | Kejadian lucu sekali lewat | Bertukar tempat (5.7) | Paruh kedua permainan terbalik |
| Keranjang gantung tidak mau naik | Rusak | Butuh beban dari atas (8.4) | Jalan pulang |
| Bunyi kaleng kecil dan jejak kaki di empat tempat | Ada yang membuntuti | Oyen (8.3) | Ia sebenarnya ikut sepanjang malam |
| Tulisan papan mirip tulisan resep dan catatan di kaleng | Kebetulan | Papan diturunkan berdua (8.7) | Nenek sendiri pernah siap melepas rumah itu |
| Foto "Aku sama Ratmi", coretan "Kopi: Ratmi", dan ibu di bangku bambu yang menyanyikan lagu Nenek | Lagu daerah | Pagi hari (8.7) | Pembelinya bukan orang asing |

Album cuma muncul tiga kali: Kirana melihatnya di loteng, dengan foto Ratmi, foto keranjang gantung, dan halaman terakhir yang kosong, foto berdua boleh diambil kapan saja, dan satu foto ditempel waktu sarapan. Kalau pemain tidak pernah berfoto, Pak Darto yang memotret mereka di meja.

## G. Anggaran durasi dan ritme

| Rangkaian | Main | Jeda dan cerita | Jumlah |
|---|---:|---:|---:|
| 1. Rumah dan talang | 22 | 9 | 31 |
| 2. Tempuran | 34 | 0 | 34 |
| 3. Tangga Air dan kampung | 24 | 3 | 27 |
| 4. Bawah tanah | 33 | 0 | 33 |
| 5. Balai | 25 | 5 | 30 |
| 6. Angkot | 18 | 7 | 25 |
| 7. Lereng | 21 | 6 | 27 |
| 8. Pohon, Oyen, keranjang | 20 | 10 | 30 |
| **Jumlah** | **197** | **40** | **237** |

237 menit sama dengan 3 jam 57 menit. Pasangan yang 25 persen lebih lambat butuh 4 jam 56 menit, masih di bawah lima jam tapi tipis. Kalau uji pertama melewati angka itu, yang dipotong lebih dulu: satu tingkat di 3.2, beat 5.2, lalu penggabungan 2.4 dan 2.5.

Semua angka ini perkiraan. Isi opsional tidak dihitung dan bisa menambah 20 sampai 40 menit.

Intensitas tiap beat, dari 1 (tenang) sampai 5 (puncak):

| Rangkaian | Beat 1 sampai terakhir |
|---|---|
| 1 | 1, 3, 4, 2, 3, 1, 2, 4 |
| 2 | 2, 2, 3, 4, 3, 5, 2 |
| 3 | 1, 3, 3, 2, 1, 5, 2 |
| 4 | 2, 4, 3, 3, 4, 5, 3 |
| 5 | 1, 2, 2, 3, 5, 3, 1, 2 |
| 6 | 2, 2, 3, 1, 5, 1, 1 |
| 7 | 2, 3, 4, 1, 1, 3, 5 |
| 8 | 3, 1, 5, 2, 4, 2, 2, 1 |

Sesudah puncak selalu ada tempat bernapas: 2.7 dan 3.1 sesudah kincir, 3.7 sesudah pos ronda, 5.1 sesudah bawah tanah, 5.7 sesudah layar tancap, 6.6 sesudah tanjakan, 8.2 sesudah punggungan. Yang lucu ditaruh tepat sebelum atau sesudah yang berat.

Jam cerita 03.15 sampai 08.00 berisi 285 menit. Selisih 48 menitnya habis di perpindahan yang tidak dimainkan penuh. Tidak ada penghitung waktu. Kalau pemain lambat, Pak Surya yang menunggu.

### Titik simpan

Awal tiap beat, ditambah satu di tengah untuk beat yang panjangnya enam menit atau lebih: 1.5, 1.8, 2.3, 2.4, 3.2, 4.5, 4.6, 5.5, 8.3, 8.5.

## H. Pemeriksaan mutu rancangan

| Pertanyaan | Jawab | Bukti | Yang belum pasti |
|---|---|---|---|
| Damar meninggalkan halaman dan terus punya tujuan? | Ya | Ia pergi pada menit ke-25 dan baru kembali pada beat 8.6 | |
| Tempatnya berjauhan tapi tidak kosong? | Ya di kertas | 3.030 m jalur, dengan 59 beat | Rasa jauhnya baru terbukti di prototipe ukuran |
| Pemain tahu sedang di mana? | Ya | Pohon terlihat lagi dari Tangga Air, terminal, atap angkot, gubuk, dan punggungan | Penelitiannya tidak sepakat soal landmark jauh, jadi tiap persimpangan tetap diberi tanda dekat |
| Tiap lokasi beda? | Ya | Delapan kata kerja, tidak ada yang dobel | Rangkaian 2 dan 7 sama-sama memakai cahaya. Yang pertama menyorot, yang kedua membaca bayangan |
| Parkournya panjang, bertahap, adil? | Ya di kertas | Tiap rangkaian 7 atau 8 beat, dengan latihan aman, beat balik, dan puncak | Sulitnya belum pernah diuji orang |
| Dua pemain sama aktif? | Sebagian besar | Tiap beat punya dua kolom aksi dan pilihan | 2.2, 6.6, dan 7.4 berat sebelah, tapi semuanya jeda atau pendek |
| Tiap perpindahan punya sebab? | Ya | Tabel di bagian D | |
| Ada tempat yang cuma pajangan? | Tidak | Tiap wilayah punya beat wajib dan isi opsional | Jumlah prop belum dirinci |
| Mekanik diulang dengan bentuk sama? | Tidak | Yang berisi beban atau menahan turun dari 18 di antara 55 beat menjadi 14 di antara 59 | |
| Di bawah lima jam? | Ya di kertas | 237 menit, dan 296 menit untuk pasangan lambat | Cuma pasangan manusia yang bisa membuktikan |

Yang direvisi sesudah pemeriksaan pertama:

- Teka-teki "cuma Kirana yang lihat" dibuang, karena ini layar belah.
- Badai dan kilat diganti matahari, kabut, dan angin pagi.
- Mbok Jum dipindah ke keranjang tempat ia tidur.

## Batas produksi

| Isi | Golongan |
|---|---|
| Lemari, tangga ambruk, bilah kincir, lori, rakit sumur, akar, babak Oyen, meluncur di tali | Sudah ada, disusun ulang |
| Suasana malam, rumah sebagai lampu sorot, talang tebing, menumpang roda, menyelipkan barang | Perluasan dari yang ada |
| Tangga Air, bayangan di layar, lompat layang, keranjang gantung | Prototipe dulu |
| Bertukar tempat, menggulingkan rumah, angkot yang bergerak | Sistem baru yang besar |
| Kamar Nenek | Satu ruangan kecil baru, dipakai di 6.3 dan 8.6 |
| Lagu dua suara, rumah digondol Oyen | Perluasan dari babak Oyen dan gambang yang ada. Digondol perlu prototipe |
| Dunia 3 km | Perlu dipecah menjadi beberapa level yang dimuat bergantian. Bawah tanah dan angkot dipakai untuk menutupi pergantiannya |

Kalau bertukar tempat ternyata terlalu mahal, cadangannya begini: Kirana cuma membawa rumah dari 5.7 sampai 7.5 dengan gerak yang lebih sedikit, dan Damar di dalam memakai satu ruangan saja. Ceritanya tetap utuh.

### Urutan prototipe

1. **Ukuran dan lampu.** Tanjung, Tempuran, dan pohon dari kotak polos, malam hari, 240 meter. Lulus kalau dua orang bisa menunjuk arah rumah dan pohon tanpa ditanya dua kali, dan fps tidak turun di bawah versi sekarang. Paling murah, dan menjawab keluhan utama.
2. **Bertukar tempat.** Satu lapangan, satu ruangan. Lulus kalau kedua tokoh bisa berjalan, melompat, dan menaruh rumah di peran yang tertukar. Setengah permainan bergantung pada ini.
3. **Satu rangkaian penuh: Tangga Air.** Lulus kalau pasangan manusia bisa menjelaskan aturannya sesudah selesai, dan tidak ada yang menganggur lebih dari 20 detik.
4. **Menggulingkan rumah.** Satu ruas gorong-gorong. Lulus kalau Kirana tidak tersangkut di empat posisi dan pemainnya tidak pusing.

#### Hasil prototipe 1

Dibuat 29 Desember 2026, dibuka dengan `bash prototipe.sh` dari `RumahDiTangan/Tools`. Kodenya `RdtProto.*`, terpisah dari permainannya.

| Yang diukur | Hasil |
|---|---|
| Halaman ke Tempuran | 205 m, 78 detik termasuk berhenti menjawab. Rancangannya 180 m |
| Pohon baikan | Terlihat dari halaman, tengah tebing, dan Tempuran |
| fps | 149, dan 1 persen paling lambat 128. Dari kotak polos, jadi ini batas atas, bukan janji |
| Dua orang menunjuk arah | **Belum diuji.** Yang menunjuk baru pemain otomatis, dan ia memang tahu arahnya |

Yang ketahuan salah di rancangan:

- **Rumah Nenek tidak punya penanda.** Lampu lotengnya ikut dibawa Damar, dan petak kosongnya rata dengan tanah. Dari tengah tebing sampai Tempuran tidak ada satu titik pun yang terlihat. Penggantinya lampu tiang setinggi 7,5 meter di bibir tebing. Lebih rendah dari sekitar 3 meter, ia tertutup teras di bawahnya.
- **Rumah di kepala Damar menutupi pohon** kalau kameranya tepat di belakang. Kameranya perlu bergeser sekitar satu meter ke samping.
- **Akar tebing** baru terasa sebagai lompatan kalau celahnya sekitar 170 cm dan turunnya 100 cm. Dengan celah 100 cm pemain melampaui pijakan berikutnya dan jatuh.

## Asumsi

- Kampungnya karangan, dengan unsur Jawa dan penduduk campuran. Musimnya Februari atau Maret.
- Layar tancap dan dapur umum berlangsung sampai dini hari.
- Keranjang gantung cukup kuat untuk satu orang, rumah seukuran koper, dan kucing yang sudah mengecil lagi.
- Ukuran rumah 1:20, sama dengan build sekarang. Dari 6.6 sampai 7.4 model luarnya sekitar sepertiga lebih kecil. Ruangan di dalam tidak diubah, cuma plafonnya turun dan jendelanya menyempit.
- Pemain duduk bersebelahan atau berbicara lewat suara.

## Keputusan pemilik

Keenamnya disetujui. Kolom terakhir mencatat akibatnya kalau suatu saat ada yang diubah.

| # | Yang diputuskan | Kalau diubah |
|---|---|---|
| 1 | Jembatan yang putus adalah satu-satunya jalan keluar dari tanjung, bukan jalan pintas ke bukit | Harus dicari alasan lain kenapa tidak lewat jalan kampung |
| 2 | Bertukar tempat lewat jendela: satu masuk, satu keluar | Harus dijelaskan bagaimana Kirana keluar dari rumah yang terkunci |
| 3 | Damar yang menemukan uang di kaleng biskuit | Kaleng dipindah ke waktu Kirana di dalam, dan rahasianya jadi satu arah |
| 4 | Pulang lewat keranjang gantung, bukan mengulang jalan | Jam 08.00 harus dimundurkan |
| 5 | Pintu dicoba di pohon, lalu ditutup lagi karena rumahnya membengkak | Harus ada alasan lain kenapa pintu baru dibuka di rumah |
| 6 | Pesta memakai layar tancap | Teka-teki bayangan memakai lampu kerja dan tirai biasa |
