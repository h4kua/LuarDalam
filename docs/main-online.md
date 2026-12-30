# Main dari rumah masing-masing

Game ini dibuat untuk dua orang di satu layar. Belum ada kode jaringan. Tapi sudah bisa dimainkan jarak jauh, karena layarnya bisa dikirim ke teman.

## Sekarang: Parsec

Satu orang (tuan rumah) menjalankan game, temannya melihat layarnya dan mengirim tombol. Teman tidak perlu punya gamenya atau komputer kencang.

### Tuan rumah, sekali saja

1. Pasang [Parsec](https://parsec.app), buat akun, dan jadikan temanmu *friend* di sana. Temanmu juga. Gratis untuk pribadi.
2. Buka gamenya seperti biasa, **jangan** lewat "Run as administrator". Parsec bisa gagal mengirim tombol ke program administrator.
3. Undang temanmu. Begitu ia masuk, klik foto profilnya di bawah jendela Parsec, lalu nyalakan **Keyboard** dan **Mouse**. Bawaannya tamu cuma boleh memakai stik, dan ini sebab paling sering keyboardnya "tidak jalan".
4. Kalau "Approved apps" dinyalakan, masukkan game ini ke daftarnya. Selama jendela lain yang di depan, gambar dan tombol temanmu berhenti.

### Tiap mau main

1. Buka gamenya, pilih Main Baru sampai muncul "Siapa pegang apa?".
2. **Suruh temanmu menekan W satu kali.** Gamenya mengenali keyboardnya, dan di bawah salah satu nama muncul "keyboard teman di Parsec".
3. Kalau tokohnya kebalik, pilih Tukar.

### Tombolnya

Sesudah dikenali, keyboard kalian dipisah. Dua-duanya memakai susunan yang sama dan tidak saling mengganggu, walaupun menekan W bersamaan:

| | Damar | Kirana |
|---|---|---|
| Jalan | WASD | WASD |
| Lompat | Spasi | Spasi |
| Pakai | E | E |
| Khusus | Shift kiri: miringkan rumah | Shift kiri: pegangan |
| Kamera | mouse | mouse |

Tombol persisnya selalu tertulis di layar "Siapa pegang apa?", dan ikut berubah kalau kalian menggantinya. Tombol Esc, H, dan F milik bersama.

| Masalah | Penyebab dan jalan keluarnya |
|---|---|
| Tombol teman tidak masuk sama sekali | Izin Keyboard belum dinyalakan, atau jendela game sedang tidak di depan |
| Tombol teman menggerakkan tokoh yang salah | Pilih Tukar, atau Pengaturan, Tombol, "Teman online jadi" |
| Tulisan "keyboard teman di Parsec" tidak muncul | Isi "Teman online jadi" dengan Damar atau Kirana, jangan otomatis, lalu suruh teman menekan W lagi. Kalau tetap tidak muncul, pakai cara lama: Kirana WASD, Damar panah |
| Kamera teman ikut bergerak waktu kamu memakai bantalan sentuh | Windows mencatat sebagian bantalan sentuh sama seperti kiriman Parsec. Pakai mouse biasa |
| Kursor teman keluar dari layar | Nyalakan *Immersive mode* di Parsec temanmu |

Teman yang memakai stik tidak perlu semua ini. Stiknya langsung dikenali.

### Tidak bisa tersambung (`-6023`)

Parsec harus menyambung langsung antar dua komputer. Yang harus terbuka cukup sisi tuan rumah.

1. Matikan VPN di komputer tuan rumah, lalu buka ulang Parsec. Tamu boleh tetap memakai VPN, malah kadang jalurnya lebih cepat.
2. Jangan jadi tuan rumah lewat hotspot HP atau jaringan asrama dan kantor. Routernya tidak bisa membukakan jalan.
3. Nyalakan UPnP di router tuan rumah dan di Parsec (Settings, Network).
4. Masih gagal: tukar tuan rumahnya. Yang jadi tuan rumah harus punya gamenya.

### Beda negara

Jeda bolak-balik di bawah 100 milidetik masih enak. Di atas 200, lompatan dan bos terasa berat. Ukur dulu dengan `ping`, dengan dan tanpa VPN, lalu pilih yang lebih kecil. Bedanya bisa jauh: satu pengukuran antarnegara memberi 229 milidetik tanpa VPN dan 93 lewat VPN.

Biar lancar: tuan rumah memakai kabel LAN, dan sebaiknya yang jadi tuan rumah adalah yang internetnya paling kencang untuk mengirim. Yang perlu dijajal: jeda tombolnya di bagian yang butuh waktu pas, yaitu tangga, angkot, lereng, dan bos.

Cara kerjanya ada di `RdtTeman.*`. Pemisahannya sudah diuji dengan tombol buatan di satu komputer, belum dengan dua orang lewat Parsec sungguhan.

## Selain Parsec

| Cara | Biaya | Kelebihan | Kekurangan |
|---|---|---|---|
| Parsec | Gratis untuk pribadi | Paling gampang dipasang | Dua-duanya butuh akun |
| [Sunshine](https://github.com/LizardByte/Sunshine) di tuan rumah, [Moonlight](https://moonlight-stream.org) di teman | Gratis, kodenya terbuka | Tanpa akun | Lewat internet butuh VPN seperti Tailscale. Penyetelannya lebih repot |
| Steam Remote Play Together | Pemain gratis, pembuat bayar 100 dolar | Tinggal undang dari daftar teman | Gamenya harus sudah ada di Steam |
| Unreal Pixel Streaming | Server sendiri | Teman cukup buka tautan | Harus memasang dan membayar server |

Yang dianjurkan untuk uji coba tetap Parsec. Tidak satu pun sudah dicoba dengan game ini lewat internet.

## Mencari penguji

1. **Tonton langsung tiga sampai lima pasangan dulu.** Satu ruangan atau lewat panggilan video. Jangan membantu. Catat di mana mereka diam, salah paham, atau berhenti mengobrol. Betulkan yang ditemui lebih dari satu pasangan.
2. **Baru bagikan ke 10 sampai 20 pasangan** lewat itch.io dengan halaman terbatas (*restricted*) dan kata sandi. Gratis, dan halamannya tidak muncul di pencarian.
3. Kirim [panduan-beta.md](panduan-beta.md) bersama gamenya. Pertanyaannya sudah di situ, dan bisa disalin ke Google Forms.

Yang diukur dulu: berapa yang tamat, lama tiap bagian (`bagian.csv`), di mana mereka bertanya "ngapain?", dan kapan salah satu cuma menunggu.

## Nanti: Steam

Pemain dan penguji tidak membayar apa-apa. Pembuatnya membayar 100 dolar AS per game, tidak bisa diminta kembali, tetapi diganti sesudah penjualannya mencapai 1.000 dolar. Sesudah itu Remote Play Together tinggal dinyalakan dari pengaturan toko, dan [Steam Playtest](https://partner.steamgames.com/doc/features/playtest) memberi halaman uji coba tanpa biaya tambahan.

Waktu yang pas: sesudah beberapa pasangan menamatkan ceritanya tanpa dibantu.

## Jauh nanti: daring sungguhan

Tiap orang menjalankan gamenya sendiri dan hanya melihat layarnya sendiri. Unreal menyediakan dasarnya, dan Epic Online Services gratis untuk mempertemukan pemain. Yang berat adalah gamenya:

- Keadaan game dipegang `UHouseStateSubsystem` dan `ARdtGameMode`. Game mode hanya ada di komputer tuan rumah, sedangkan HUD, cerita, dan kedua tokoh membacanya langsung.
- Rumah di tangan Damar dan ruangan Kirana harus sama persis setiap saat. Miring, benda yang meluncur, dan air dihitung fisika, jadi harus dikirim terus atau dihitung di satu tempat saja.
- Semua bagian harus diubah dan diuji ulang satu per satu.

Jangan dikerjakan sebelum terbukti ada yang mau main. Kalau jadi, kerjakan sebelum konten besar berikutnya, karena setiap lokasi dan mekanik baru menambah sistem yang harus diselaraskan.

## Membagikan gamenya

Repo ini isinya proyek, bukan game jadi. Untuk pemain, unggah hasil paketnya (`.zip`) ke halaman **Releases** di GitHub, paling besar 2 GB per berkas. itch.io juga cocok untuk game yang masih dibuat.

Jangan menyuruh pemain menekan "Download ZIP" di halaman repo. Isinya tidak bisa langsung dimainkan, dan ikut memakan jatah Git LFS (gratis 10 GB per bulan).

## Sumber

- [Parsec: Configure Approved Apps](https://support.parsec.app/hc/en-us/articles/32381776666388-Configure-Approved-Apps)
- [Parsec: Mouse and Keyboard Isn't Working Correctly](https://support.parsec.app/hc/en-us/articles/32381827815188-Mouse-and-Keyboard-Isn-t-Working-Correctly-When-Connected)
- [Parsec: Error 6023 and 6024](https://support.parsec.app/hc/en-us/articles/115002601011-Error-Codes-6023-and-6024-Peer-to-Peer-Connection-Failed)
- [Parsec: Hosting and Permissions](https://support.parsec.app/hc/en-us/articles/32381747079572-Hosting-and-Permissions)
- [Steamworks: Remote Play](https://partner.steamgames.com/doc/features/remoteplay)
- [Steamworks: Steam Direct Fee](https://partner.steamgames.com/doc/gettingstarted/appfee)
- [Epic Online Services: Multiplayer](https://onlineservices.epicgames.com/multiplayer)
- [GitHub: Git LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)
- [itch.io: Access control](https://itch.io/docs/creators/access-control)
- [Epic: Hosting and Networking Guide for Pixel Streaming](https://dev.epicgames.com/documentation/unreal-engine/hosting-and-networking-guide-for-pixel-streaming-in-unreal-engine)
