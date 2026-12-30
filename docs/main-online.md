# Main dari rumah masing-masing

Game ini dibuat untuk dua orang di satu layar. Belum ada kode jaringan. Tapi sudah bisa dimainkan jarak jauh, karena layarnya bisa dikirim ke teman.

Panduan ini berlaku untuk build saat ini dan tidak berubah oleh rancangan cerita utuh baru. Cerita baru masih memerlukan implementasi dan uji co-op sendiri.

## Sekarang: Parsec

Satu orang menjalankan game, temannya melihat layarnya dan mengirim tombol. Teman tidak perlu punya gamenya atau komputer kencang.

1. Dua-duanya pasang [Parsec](https://parsec.app) dan buat akun. Gratis untuk pribadi.
2. Tuan rumah membuka game, lalu mengundang temannya dari Parsec.
3. Teman pakai stik. Bawaannya, tamu Parsec cuma diberi izin stik. Kalau mau keyboard, tuan rumah harus mengizinkannya dulu.
4. Di layar "Siapa pegang apa?", cek siapa pegang stik mana. Kalau tertukar, tukar di situ.

Biar lancar: tuan rumah memakai kabel LAN, dan jadi tuan rumah sebaiknya yang internetnya paling bagus untuk mengirim. Izinkan game ini saja lewat "Approved apps", supaya teman tidak bisa menyentuh yang lain di komputermu.

Yang perlu dijajal: jeda tombolnya di bagian yang butuh waktu pas, yaitu Lempar Bareng dan bos.

## Nanti: Steam

Steam punya Remote Play Together, yang cara kerjanya sama dengan Parsec tetapi menyatu dengan daftar teman. Cukup satu orang yang punya gamenya, dan fiturnya dinyalakan dari halaman pengaturan toko, tanpa menulis kode jaringan. Biayanya 100 dolar AS per game, dan dikembalikan sesudah penjualannya 1.000 dolar.

Waktu yang pas untuk build saat ini: sesudah beberapa pasangan menamatkan Bab 1 tanpa dibantu. Cerita utuh baru perlu direncanakan dan diuji terpisah sebelum rilis konten lanjutannya.

## Jauh nanti: daring sungguhan

Tiap orang menjalankan gamenya sendiri dan hanya melihat layarnya sendiri. Unreal menyediakan dasarnya, dan Epic Online Services gratis untuk mempertemukan pemain. Yang berat adalah gamenya:

- Keadaan game dipegang `UHouseStateSubsystem` dan `ARdtGameMode`. Game mode hanya ada di komputer tuan rumah, sedangkan HUD, cerita, dan kedua tokoh membacanya langsung.
- Rumah di tangan Damar dan ruangan Kirana harus sama persis setiap saat. Miring, benda yang meluncur, dan air dihitung fisika, jadi harus dikirim terus atau dihitung di satu tempat saja.
- Semua bagian Bab 1 harus diubah dan diuji ulang satu per satu.

Jangan dikerjakan sebelum terbukti ada yang mau main. Kalau jadi, kerjakan sebelum konten besar cerita utuh baru, karena setiap lokasi dan mekanik baru menambah sistem yang harus diselaraskan.

## Membagikan gamenya

Repo ini isinya proyek, bukan game jadi. Untuk pemain, unggah hasil paketnya (`.zip`) ke halaman **Releases** di GitHub, paling besar 2 GB per berkas. itch.io juga cocok untuk game yang masih dibuat.

Jangan menyuruh pemain menekan "Download ZIP" di halaman repo. Isinya tidak bisa langsung dimainkan, dan ikut memakan jatah Git LFS (gratis 10 GB per bulan).

## Sumber

- [Parsec: Hosting and Permissions](https://support.parsec.app/hc/en-us/articles/32381747079572-Hosting-and-Permissions)
- [Steamworks: Remote Play](https://partner.steamgames.com/doc/features/remoteplay)
- [Steamworks: Steam Direct Fee](https://partner.steamgames.com/doc/gettingstarted/appfee)
- [Epic Online Services: Multiplayer](https://onlineservices.epicgames.com/multiplayer)
- [GitHub: Git LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)
