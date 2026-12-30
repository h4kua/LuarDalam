# Main dari rumah masing-masing

Game ini dibuat untuk dua orang di satu layar. Belum ada kode jaringan. Tapi sudah bisa dimainkan jarak jauh, karena layarnya bisa dikirim ke teman.

## Sekarang: Parsec

Satu orang menjalankan game, temannya melihat layarnya dan mengirim tombol. Teman tidak perlu punya gamenya atau komputer kencang.

1. Dua-duanya pasang [Parsec](https://parsec.app) dan buat akun. Gratis untuk pribadi.
2. Tuan rumah membuka game, lalu mengundang temannya dari Parsec.
3. Teman pakai stik. Bawaannya, tamu Parsec cuma diberi izin stik. Kalau mau keyboard, tuan rumah harus mengizinkannya dulu.
4. Di layar "Siapa pegang apa?", cek siapa pegang stik mana. Kalau tertukar, tukar di situ.

Biar lancar: tuan rumah memakai kabel LAN, dan jadi tuan rumah sebaiknya yang internetnya paling bagus untuk mengirim. Izinkan game ini saja lewat "Approved apps", supaya teman tidak bisa menyentuh yang lain di komputermu.

Yang perlu dijajal: jeda tombolnya di bagian yang butuh waktu pas, yaitu tangga, angkot, dan bos.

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

- [Parsec: Hosting and Permissions](https://support.parsec.app/hc/en-us/articles/32381747079572-Hosting-and-Permissions)
- [Steamworks: Remote Play](https://partner.steamgames.com/doc/features/remoteplay)
- [Steamworks: Steam Direct Fee](https://partner.steamgames.com/doc/gettingstarted/appfee)
- [Epic Online Services: Multiplayer](https://onlineservices.epicgames.com/multiplayer)
- [GitHub: Git LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)
- [itch.io: Access control](https://itch.io/docs/creators/access-control)
- [Epic: Hosting and Networking Guide for Pixel Streaming](https://dev.epicgames.com/documentation/unreal-engine/hosting-and-networking-guide-for-pixel-streaming-in-unreal-engine)
