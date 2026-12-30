# Luar Dalam

Game teka-teki untuk **dua pemain**, dibuat dengan Unreal Engine 5.9.

Damar menggendong rumah Nenek yang menciut jadi sebesar koper. Kirana, adiknya, terkunci di dalamnya. Kalau Damar memiringkan rumahnya, lemari di ruangan Kirana ikut meluncur. Kalau Kirana membuka keran, airnya mengucur ke kincir di dunia Damar.

![Damar menggendong rumah, Kirana di dalamnya](docs/gambar/layar-belah.jpg)

## Status build v0.2.0

| Bab | Judul | Keadaan |
|---|---|---|
| 1 | Kaleng Biskuit | Bisa dimainkan sampai tamat |
| 2 | Kapal Selam Selokan | Bersambung |
| 3 | Pasar Malam Kertas | Bersambung |
| 4 | Angkot Keroncong | Bersambung |
| 5 | Layangan Badai | Bersambung |
| 6 | Rumah Boneka | Bersambung |

Versi game saat ini masih berisi pembuka dan Bab 1. Rancangan cerita utuh dan peta traversal sudah ditulis, tetapi belum diterapkan ke game; pemain akan menjalaninya sebagai satu perjalanan tanpa bab yang terlihat. Baca [docs/cerita-lengkap.md](docs/cerita-lengkap.md) dan [docs/rencana-6-bab.md](docs/rencana-6-bab.md). Isi tabel album di atas menggambarkan menu build lama, bukan struktur cerita baru.

Permainannya baru dites pemain otomatis. Kalau kamu main dan ketemu yang aneh, tulis di Issues: di bagian mana, dan lagi ngapain.

## Langsung main

1. Unduh `LuarDalam-Windows.zip` dari [halaman Releases](https://github.com/h4kua/LuarDalam/releases).
2. Ekstrak semuanya, lalu buka `LuarDalam.exe`.

Tombol "Download ZIP" di halaman ini isinya proyek mentah, bukan gamenya. Windows mungkin memperingatkan karena berkasnya belum bertanda tangan penerbit.

## Yang dibutuhkan

- Windows 10 atau 11, 64 bit
- Kartu grafis yang mendukung DirectX 12. Diuji di RTX 4060 Laptop
- Dua orang di satu layar. Boleh satu keyboard berdua, dua stik (Xbox atau PlayStation), atau campuran

Mau main dari rumah masing-masing? Baca [docs/main-online.md](docs/main-online.md).

## Tombol bawaan

| | Damar | Kirana |
|---|---|---|
| Jalan | Panah | W A S D |
| Lompat | Enter | Spasi |
| Pakai | P | E |
| Miringkan rumah / pegangan | Shift kanan (tahan) | Shift kiri (tahan) |
| Putar kamera | , dan . | Z dan C |
| Lewati obrolan | Backspace | Q |

`H` bertanya ke Pak Jago, `F` foto berdua, `F11` layar penuh, `Esc` jeda. Semua tombol bisa diganti di menu Pengaturan.

## Membuka proyeknya

1. Pasang [Git LFS](https://git-lfs.com), lalu clone repo ini. Tanpa LFS, aset cuma jadi berkas teks kecil.
2. Pasang Unreal Engine 5.9 dan Visual Studio dengan "Game development with C++".
3. Jalankan `siapkan.ps1` sekali. Skrip ini menyalin karakter contoh Epic dari folder Unreal, karena lisensinya tidak membolehkan disebar di sini.

   ```powershell
   .\siapkan.ps1 -Engine 'E:\UE_5.9'
   ```

4. Buka `RumahDiTangan/RumahDiTangan.uproject`.

Model, tekstur, huruf, dan suara dibuat oleh skrip di `RumahDiTangan/Tools`. Cara menjalankannya dan cara membuat paketnya ada di [docs/cara-bangun-dan-uji.md](docs/cara-bangun-dan-uji.md).

Awas bocoran cerita: hampir semua berkas di `docs` menceritakan kejutannya, terutama `cerita-lengkap.md` dan `naskah-bab-1.md`. Yang aman cuma `main-online.md`.

## Kredit

- Suara tokohnya suara buatan komputer, dibuat dengan [VoxCPM2](https://huggingface.co/openbmb/VoxCPM2).
- Kerangka dan gerak dasar tokoh memakai Mannequin dari Epic Games.
- Dibuat dengan bantuan Claude Code.

## Lisensi

Hak cipta 2026 h4kua, semua hak dilindungi. Kamu boleh main gratis, membaca kodenya untuk belajar, dan membuat video tentang game ini. Menjual, menyebarkan ulang, atau memakai isinya di karya lain harus minta izin dulu. Lengkapnya di [LICENSE](LICENSE).
