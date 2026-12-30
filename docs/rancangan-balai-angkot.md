# Rancangan balai dan angkot

Disusun 30 Desember 2026, sesudah pemilik menjawab "boleh deh lanjut balai angkot dan mekanik baru". Dasarnya `cerita-lengkap.md` bagian 5 dan 6 serta tabel rintangan di `rencana-6-bab.md`. Ini yang dibangun, beserta penyederhanaannya.

## Letaknya di cerita malam

Bawah tanah → **balai** → **angkot** → halaman sendiri → balon → kebun → Oyen → pulang.

- Saluran Kakek keluar di belakang balai, tepat waktu matahari terbit. Adegan matahari terbit yang sekarang ada di halaman pindah ke sini.
- Angkot berhenti di longsoran, dan longsoran itu tepat di depan rumah mereka sendiri. "Muter semalaman, baliknya ke sini lagi" tetap dipakai.
- Pertengkaran soal kuitansi tetap di kebun (babak Kecil), jadi di angkot mereka cuma tertawa. Tas Damar sempat terbuka dan kertasnya kelihatan sekilas, tetapi tidak dibaca.

## Balai: raksasa di layar tancap

**Sebab.** Tratag bambu ambruk miring dan menutup gapura ke terminal. Anak-anak yang semalam menonton masih tidur di bawahnya.

**Tempat.** Halaman balai pagi hari: layar tancap yang masih menyala, proyektor di meja, tratag bambu dengan terpal biru, bangku tempat Bu Ratmi bersenandung, bendera kertas, tikar, dan meja panitia. Damar menaruh rumahnya di meja, di depan proyektor.

**Kirana** berdiri di jendela, di depan lampu proyektor, dan bayangannya jadi raksasa di layar.
- Kiri dan kanan menggeser bayangannya. Maju ke lampu membuatnya besar, mundur membuatnya kecil.
- Anak-anak mengikuti bayangan yang ada di dekat mereka. Terlalu besar membuat mereka takut dan mundur. Terlalu kecil tidak kelihatan.

**Damar** mengangkat tiang tratag. Tiangnya tiga, dan tiap tiang membuka satu bagian terpal.
- Anak-anak hanya bisa lewat di bawah bagian yang sedang diangkat.
- Tiangnya oleng ditarik terpal dan angin. Damar menegakkannya dengan tombol miring; makin oleng, makin cepat lengannya capek.
- Lengannya cepat gemetar, jadi ia tidak bisa menahan terus. Ia harus berpindah tiang mengikuti anak-anaknya.

**Bertahap.** Rombongan pertama satu anak, untuk belajar. Rombongan kedua tiga anak yang jalannya tidak sama cepat. Rombongan ketiga: bayangan kucing sebesar rumah lewat di layar, anak-anak tertawa dan berhenti, dan Kirana harus memanggil mereka lagi. Terakhir semua tiang ditegakkan bersama bapak-bapak.

**Gagal.** Terpal turun pelan dan anak-anak mundur ke tikar terakhir. Tidak ada anak yang tertimpa. Sejak 30 Desember malam, tiang yang dibiarkan oleng menimpa Damar dan ia pingsan.

**Penutup.** Tangan Damar gemetar dan rumahnya hampir jatuh. "...Gantian." Tangan mereka bertemu di jendela, dan mereka bertukar tempat.

## Angkot: Kirana di luar, Damar di dalam

**Sebab.** Kirana belum kuat memikul rumah sejauh itu, dan Bang Togar memang mau ke atas.

**Bertukar tempat hanya berlaku di bagian ini.** Rumahnya terikat di atap angkot, tidak digendong. Kirana berdiri di atap seukuran orang, Damar berdiri di ruang dalam. Layar kiri tetap milik Damar dan layar kanan tetap milik Kirana.

**Tiga tahap, dan informasinya selalu ada di layar yang lain.**
1. **Tali.** Di tikungan, salah satu dari tiga tali melonggar. Yang kelihatan dari dalam: perabot dan lampu bergeser ke sisi itu. Kirana mengencangkan tali yang disebut Damar.
2. **Kabut.** Damar mengarahkan lampu dari jendela depan. Kabel rendah, dahan kiri, dan dahan kanan baru terlihat kalau kena sorot. Kirana merebah atau condong ke sisi sebaliknya.
3. **Tanjakan.** Angkotnya mundur. Dari jendela belakang Damar melihat roda mana yang selip. Kirana melempar ganjal ke sisi itu, tiga kali, makin cepat.

**Gagal.** Kena dahan: Kirana terjengkang dan pingsan, angkot mengerem dan menunggunya, lalu mulai lagi dari belokan terakhir. Ganjal meleset: angkot berhenti di ganjal sebelumnya.

**Penutup.** Longsor. Mereka turun dan bertukar lagi lewat jendela.

## Aturan teknis

- Mengikuti pola Tempuran: aturan murni di `RdtBalaiRules.*` dan `RdtAngkotRules.*` dengan uji hitungan, tempatnya turunan `ARdtPlace`, modelnya dari `Tools/buat_balai.py` dan `Tools/buat_angkot.py`, ceritanya `RdtStoryBalai.cpp` dan `RdtStoryAngkot.cpp`.
- Titik simpan: balai di awal tiap rombongan, angkot di awal tiap tahap.
- Skenario uji: `balai`, `balai_adegan`, `balai_diam`, `angkot`, `angkot_adegan`, `angkot_diam`, dan `utuh` wajib lulus.
- Sasaran 60 fps ke atas di laptop pemilik.

## Yang tetap belum dibuat

Membangun jalan dari karcis dan tusuk sate, kamar Nenek yang terkunci, pembicaraan tiket bus, dan menyanyi bergantian dengan Bu Ratmi sebagai permainan. Menggulingkan rumah sudah ada di gorong-gorong.
