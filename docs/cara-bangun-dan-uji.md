# Luar Dalam: Cara Membangun dan Menguji

Semua perintah dijalankan dari `RumahDiTangan/Tools` memakai Git Bash, kecuali disebut lain.

## Memainkan

Dari folder utama proyek. Ganti `E:\UE_5.9` dengan letak Unreal Engine-mu. Skrip di Git Bash membacanya dari `UE`, misalnya `export UE=E:/UE_5.9`.

```powershell
& 'E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' "$PWD\RumahDiTangan\RumahDiTangan.uproject" -game
```

Jendela yang lebih besar daripada layar diperkecil sendiri saat game mulai, dan `F11` atau menu Gambar mengubahnya ke layar penuh.

Pilihan tambahan di belakang perintah itu:

| Pilihan | Guna |
|---|---|
| `-RdtLewati` | Langsung masuk permainan tanpa album |
| `-RdtMulai=jembatan`, `tangga`, `kincir`, `sumber`, `air`, `titipan`, `sup`, `balon`, `kecil`, atau `bos` | Mulai dari bagian itu |
| `-RdtStik=ps` atau `-RdtStik=xbox` | Menampilkan ikon tombol stik itu tanpa stiknya |
| `-RdtJeda=5` | Membuka menu jeda di detik kelima bagian mana pun, memotretnya sebagai `<skenario>_jeda.png`, lalu menutupnya |
| `-RdtTombolLain` | Memakai susunan tombol acak, untuk menguji bahwa semua petunjuk ikut berubah |
| `-RdtMutu=0` sampai `3` | Mengunci tingkat mutu gambar (0 paling bagus) |
| `-RdtAnggaran=8` | Mengubah batas waktu GPU dalam milidetik, untuk menguji penurunan mutu |

Strip foto berdua tersimpan di `RumahDiTangan/Saved/Foto`.

## Membuat game jadi yang bisa dibagikan

```powershell
.\RumahDiTangan\Tools\paket.ps1 -Engine 'E:\UE_5.9'
```

Hasilnya `Paket/LuarDalam-Windows.zip`, bisa dijalankan tanpa Unreal. Alat pemaket hanya membawa aset yang tertaut dari level. Game ini mencari asetnya lewat nama, jadi folder aset baru harus ditulis di `DirectoriesToAlwaysCook` di `Config/DefaultGame.ini`. Kalau lupa, game di editor baik-baik saja, tetapi versi jadinya kehilangan suara atau benda.

## Urutan membangun

Semua berkas Blender dijalankan dengan `E:/Blender/blender.exe --background --python <berkas> -- <bagian>`. Bagian yang berbeda boleh dijalankan bersamaan.

| Langkah | Berkas | Kapan |
|---|---|---|
| Ukuran bersama | `denah.py` (letak halaman dan kebun), `rangka.py` (kerangka tokoh) | Dibaca oleh skrip lain. Jangan menyalin angkanya |
| Tekstur | `buat_tekstur.py`, `buat_gambar.py`, `buat_motif.py` | Permukaan, gambar dinding, atau motif baju tokoh berubah |
| Huruf | `buat_huruf.py` | Bentuk huruf "Perca" berubah |
| Suara | `buat_suara.py` | Suara sintesis berubah. Berkas yang isinya sama tidak ditulis ulang |
| Suara tokoh | `buat_bicara.py`, `buat_bibir.py`, kompilasi, lalu `unreal/_1.py` | **Setiap kali ada kalimat dialog yang berubah.** Mengucapkan semua kalimat, sekitar setengah menit. Rekaman asli di `Tools/rekaman` selalu menang |
| Pengisi suara | `buat_suara_tokoh.py`, lalu `buat_suara_tokoh.py masukkan` | Lihat "Merekam suara tokoh" |
| Bangunan | `buat_model.py` : `rumah`, `dalam`, `benda` | Rumah, bufet, dapur, dan benda halaman |
| Halaman | `buat_halaman.py` : `tanah`, `tanaman`, `barang` | Tanah, pohon, dan barang halaman |
| Isi rumah | `buat_isi.py` : `diam`, `lepas` | Perabot Nenek, benda gantung, mainan |
| Kebun dan loteng | `buat_jelajah.py` : `kebun`, `loteng` | Ayunan, sumur, sepeda, kandang, dan loteng bengkel Kakek |
| Lembah | `buat_lembah.py` : `semua` atau nama fungsinya | Sungai, tebing, gagak, teratai, kincir, dan jalur panjat loteng |
| Gudang, sup, dan balon | `buat_gudang.py` : `semua` atau nama fungsinya | Gudang bawah, jamur, payung, kentongan, pohon jeruk, tungku, balon perca |
| Ruang raksasa | `buat_raksasa.py` : `diam`, `gerak` | Benda yang hanya dipakai saat Kirana mungil |
| Ruang tangga | `buat_tangga.py` | Bagian Tangga Ambruk |
| Kampung | `buat_kampung.py` : `semua` atau nama fungsinya | Gapura, pos ronda, warung, rumah, sawah |
| Titipan | `buat_papan_titip.py` (tulisan), lalu `buat_titip.py` : `semua` atau nama fungsinya | Rantang, kentongan, layangan, surat, dan catatan kunci Nenek |
| Gua mata air | `buat_sumber.py` | Gua, lori, rakit, akar, pintu air |
| Puncak bukit | `buat_puncak.py` | Pohon baikan dan lampion |
| Pak Jago | `buat_jago.py` : `semua`, `model`, atau `potret` | Bentuk dan gambar muka Pak Jago |
| Periksa model | `periksa_model.py -- i/6` (i dari 0 sampai 5, boleh bersamaan) | Mencari permukaan yang terbalik atau bolong |
| Tokoh | `buat_tokoh.py` : `damar`, `kirana`, `oyen`, `kucing` | Bentuk tokoh. `potret.py` ikut membuat gambar muka |
| Tampilan layar | `buat_ui.py`, sesudah tokoh | Kotak dialog, label, kancing |
| Kode | `powershell -File kompilasi.ps1` | Kode C++ berubah. Editor harus tertutup |
| Buka editor | `bash mcp/buka_editor.sh` | Sebelum langkah berikut |
| Masuk ke Unreal | `python mcp/py.py unreal/_0.py`, lalu `_1.py` (tekstur, suara, huruf), `_2.py` (bahan), `model.py`, `tokoh.py`, `_3.py` (bahan Damar raksasa dan daun tipis), `level.py` | Jalankan yang berubah saja, tetapi urutannya tetap |
| Potret level | `python mcp/potret.py dalam dapur` | Melihat hasil tanpa menjalankan game |

Editor yang dibuka skrip memakai port 8010, jadi setel `UE_MCP=http://127.0.0.1:8010/mcp`. `level.py` menyusun ulang seluruh level, sehingga perubahan tangan di level itu akan hilang. Kalau hanya angka lentera gua yang berubah, `_lampu_gua.py` menerapkannya tanpa menyusun ulang.

## Merekam suara tokoh

1. `python buat_suara_tokoh.py` menulis naskah tiap tokoh ke `Tools/rekaman`. Setiap kalimat punya id delapan huruf.
2. Simpan rekaman sebagai `Tools/rekaman/<id>.wav` (mp3, m4a, dan ogg juga boleh).
3. `python buat_suara_tokoh.py masukkan`, lalu jalankan `unreal/_1.py` di editor.

Game memutar rekaman kalau ada, dan tulisannya mengikuti panjang rekaman itu. Kalimat yang belum direkam memakai suara dari `buat_bicara.py`, dan gumaman per huruf kalau itu pun belum ada, jadi merekam boleh dicicil. Id berubah kalau kalimatnya diubah.

### Membuat suara yang belum direkam

Suaranya dibuat VoxCPM2 di komputer ini, tanpa internet. Alatnya ada di `alat-suara` (sekitar 8 GB) dan butuh sekitar 5,5 GB memori kartu grafis, jadi tutup dulu game dan editor.

1. `../../alat-suara/venv/Scripts/python buat_bicara.py` membuat kalimat yang suaranya belum ada. Suara tiap tokoh dicontoh dari `rekaman/acuan/<Tokoh>.wav`, jadi semua kalimatnya terdengar dari orang yang sama.
2. `... buat_bicara.py periksa` mendengarkan ulang semuanya dengan Whisper dan menghapus yang katanya meleset. Ulangi langkah 1 dan 2 sampai tidak ada yang dihapus.
3. `... buat_bicara.py seru` membuat seruan loncat, kaget, dan bergumam.
4. `... pilih_bicara.py ukur` menilai rasa tiap kalimat: jelas, naik turun nadanya, temponya, dan cocok dengan suasananya. `... pilih_bicara.py ulang 0.6 3` merekam ulang yang nilainya jelek tiga kali, lalu `... pilih_bicara.py pilih` mengambil yang terbaik. Ulangi sampai daftarnya pendek.
5. `... rapikan_jeda.py` merapikan diamnya: berhenti di tanda baca, tidak berhenti di tengah frasa. Yang sudah dirapikan ditandai di `bicara.json`, jadi aman dijalankan berulang.
6. `python buat_bibir.py`, kompilasi, lalu jalankan `unreal/_1.py` di editor.

Iramanya ditiru dari `rekaman/acuan/suasana_<Tokoh>_<suasana>.wav`. Jangan memakai petunjuk berupa kata ("cheerful, bouncy") di depan kalimat: suaranya jadi patah-patah, 2,6 potongan per kalimat dibanding 1,3. Contoh yang isinya kata lepas ("Panci. Panci.") juga jangan dipakai.

Mengganti suara dasar seorang tokoh: ubah gambarannya di `CAST`, `buat_bicara.py acuan <Tokoh>`, `pilih_bicara.py ukur`, lalu `pilih_bicara.py ulang 0.6 1 <Tokoh>` dan `pilih`. Semua kalimatnya ikut direkam ulang.

Semua 980 kalimat memakan waktu sekitar satu setengah jam di RTX 4060 Laptop. Mengganti satu kalimat hanya beberapa detik.

### Kalau ada kata yang dibaca salah

Tulisan Indonesia tidak membedakan e pada "enak" dan e pada "senang". `buat_bicara.py` membaca e sebagai pepet kecuali kata dasarnya ada di kamus `READ` (dengan é) atau `FOREIGN` untuk kata asing. Kata dasar cukup ditulis sekali, imbuhannya dikenali sendiri. Sesudah suaranya berubah, `buat_bibir.py` harus dijalankan lagi, karena ia mengukur buka tutup mulut dari berkas suaranya ke `RdtLips.inl`.

## Membangun saat game sedang dibuka

Game yang terbuka mengunci DLL dan aset proyek. Buat folder kedua yang berisi tautan ke `Config`, `Saved`, `Source`, dan `Tools`, salinan `Content`, serta `Binaries` dan `Intermediate` sendiri. Lalu uji dengan `PROYEK="<folder itu>" bash uji.sh ...`. Sesudah game ditutup, pasang keduanya ke proyek asli dalam satu kali kerja: salin `Content`, lalu jalankan `kompilasi.ps1`.

**Jangan memasang separuh.** Pada 25 Desember 2026 hanya `Content` yang tersalin. Game yang dimainkan pengguna jadi memakai level baru dengan kode lama, sehingga tombol tidak bisa diganti dan banyak hal rusak sejak awal. Bandingkan tanggal `Binaries/Win64/UnrealEditor-RumahDiTangan.dll` di kedua folder sebelum menyatakan selesai.

## Menguji

- `bash uji.sh unit` untuk 60 uji hitungan.
- `python periksa_dialog.py` memastikan semua kalimat muat di kotak dialog dan semua hurufnya ada.
- `bash uji.sh hanyut tabrak jatuh` untuk beberapa skenario sekaligus tanpa gambar. Paling banyak tiga, karena tiap game memakai 2 sampai 3 GB memori.
- `GAMBAR=1 bash uji.sh selesai` untuk satu skenario dengan tangkapan layar di `Saved/UjiMiring` dan fps yang sebenarnya.
- `GAMBAR=1 LAIN="-benchmark -fps=30" BATAS=450 bash uji.sh kecil` untuk gambar dari skenario panjang. Angka fps-nya tidak berarti, karena waktunya dibuat tetap.
- `LAIN='-LogCmds="LogRdt Verbose"'` menambah baris `RDT_LACAK`, yaitu keadaan pemain otomatis setiap dua detik.
- `LEBAR=1024 TINGGI=768 GAMBAR=1 bash uji.sh menu` untuk melihat tampilan di ukuran layar lain.
- `ukur_gpu.py` merangkum biaya GPU per tahap. Cara merekamnya tertulis di awal berkas itu.
- Cari `aset tidak ada` di log. Tulisan itu berarti ada nama aset yang salah.

| Skenario | Yang diperiksa |
|---|---|
| `selesai` | Pembuka sampai gerbang terbuka |
| `stik` | Seluruh Bab 1 sampai tamat lewat jalur stik |
| `kecil` | Kebun, ruang raksasa, empat kenangan, dan bos |
| `kincir` | Bagian Kincir: lembah dan loteng. Jalankan juga dengan `LAIN="-fps=30"`, karena lompatannya pernah gagal hanya di 30 fps |
| `kincir_tergelincir` | Damar sengaja jatuh dari tebing ke sungai dan terdampar di tepi selatan, lalu harus tetap bisa memasang kincir |
| `kincir_sinar` | Hanya untuk foto: Damar melihat jendela bundar sementara cahayanya diarahkan ke tiga tempat. Selalu berakhir tanpa hasil, itu wajar |
| `<bagian>_diam` | Kedua tokoh diam 150 detik supaya obrolan Pak Jago terdengar semua. Cari `RDT_OBROLAN` di log |
| tambahan `-RdtJeda=5` | Membuka menu jeda di detik kelima, memotretnya, lalu menutupnya |
| `kincir_tombol`, `kincir_stik`, `kecil_stik` | Bagian yang sama lewat tombol atau stik sungguhan. Pakai ini dulu sebelum `tombol` dan `stik` yang panjang |
| `tangga`, `sumber`, `titipan` | Tangga Ambruk, gua mata air, dan Titipan Tetangga. Semuanya punya versi `_tombol`, `_stik`, dan `_acak` |
| `*_jebakan` | Mendatangi titik rawan satu per satu dan memastikan pemain bisa keluar lagi |
| `*_putar`, `*_pojok_putar` | Memotret tempat itu dari 8 arah untuk mencari bolong. Lihat gambarnya |
| `ganti` | Mengganti, menukar, dan mengembalikan tombol |
| `bos_oleng` | Damar sengaja tidak menahan badan saat Oyen menempel |
| `sup`, `balon` | Bagian Sup Wangi dan Balon Kompor. `sup_tombol`, `sup_stik`, `balon_tombol`, dan `balon_stik` lewat tombol atau stik sungguhan |
| `sup_kabut` | Damar nekat menembus kabut dan harus kembali ke halaman |
| `tangga_adegan`, `kincir_adegan` | Bagiannya dengan semua adegannya diputar, supaya bisa difoto |
| `sumber_adegan`, `sumber_bablas` | Gua sampai keluar sumur, lalu berlari dan melompat sembarangan 45 detik. Gagal kalau ada yang keluar dari halaman. Yang pertama memutar adegannya, yang kedua melewatinya |
| `sumber_goyang` | Rakitnya digoyang keras sampai bibir sumur |
| `sup_adegan` | Sama dengan `sup`, tetapi adegan "wangi" diputar supaya bisa difoto |
| `balon_lanjut` | Dari balon sampai tamat, untuk memeriksa sambungan sesudah mendarat |
| `kecil_cebur` | Kirana sengaja tercebur dari perahu, lalu harus tetap bisa naik ke meja |
| `air` | Keran sampai gerbang terbuka, dari titik simpannya |
| `menu`, `adegan` | Menu awal, jeda, ulang bagian, dan adegan pembuka |
| `bos` | Bos Oyen saja |
| `bos_adegan` | Bos Oyen dengan adegan kemunculan dan penutupnya, supaya muka takut Damar bisa difoto |
| `foto` | Dua strip foto dan kembali ke tempat semula |
| `album` | Album bab dan fps |
| `gerak` | Kaki tidak tergelincir dan tangan tepat di rumah. Perlu gambar |
| `hanyut`, `jatuh`, `tabrak`, `jepit` | Empat cara gagal di jembatan dan air |
| `lompat` | Kirana berulang kali mencoba melompati lubang sebelum lemarinya digeser. Tidak boleh ada yang berhasil |
| `terobos` | Pemain curang: 29 percobaan melompati pagar, sungai, dan pintu yang belum waktunya. `lolos` harus 0 |
| `hiasan` | Setiap benda kecil meluncur di sudut yang benar |
| `ulang`, `tombol` | Mengulang dari awal dan semua tombol papan ketik |

Akhiran `_acak` membuat pemain otomatis menekan tombol sembarangan dulu, lalu bagiannya tetap harus bisa diselesaikan. `selesai`, `tombol`, dan `stik` menamatkan seluruh bab dan butuh `BATAS` paling sedikit 1100.

Setiap Kirana jatuh, baris `RDT_JATUH` mencatat jejak langkahnya.

Setiap skenario yang Damar-nya membawa rumah juga mencetak `RDT_TEMBUS|...|kepala ke rumah`: sedalam apa kulit kepala dan rambutnya masuk ke rumah. Di bawah 2,5 cm berarti hanya gelungan kainnya yang tertekan.

### Memeriksa gerak dan suara satu bab

Tambahkan pada baris perintah game bersama `-RdtAuto=<bagian>`:

- `-RdtJejak=<berkas.csv>` mencatat letak badan, tangan, kaki, dan kamera kedua tokoh tiap langkah. `python periksa_gerak.py <berkas.csv>` mencari kaki yang meluncur, badan yang melompat, dan kamera yang menyentak.
- `-RdtFilmTiap=<n>` menyimpan satu gambar tiap n langkah, dan `-RdtFilmLayar` ikut merekam tulisan di layar.
- `python periksa_suara.py <rekaman.wav> <catatan.log>` mencari ucapan yang terpotong, tenggelam, atau bertumpuk. Rekam suaranya pada `-fps=30`, karena pada 60 lajunya menjadi dua kali.

## Jebakan yang sudah pernah kena

- **Kegagalan satu pemain juga ditonton pemain lain.** Kain penutup layar hanya ada di layar yang jatuh. Di layar pasangannya jatuh, hanyut, dan bangkitnya harus terlihat utuh.
- **Tubuh Damar di sekitar rumah dilihat Kirana 20 kali lebih besar.** Rambut yang masuk 13 cm menjadi kepala raksasa yang menembus dinding.
- **Badan yang gepeng jangan diukur dengan `GetSocketTransform` di ruang dunia.** Skala yang tidak sama di tiap sumbu diterapkan di sumbu tulang, bukan sumbu badan. Ambil dengan `RTS_Component`, lalu kalikan dengan letak badannya.
- **Jangan memuat aset di konstruktor C++.** Mesin mengunci semua yang dimuat saat menyala. Bahan yang terkunci membuat editor mati saat `bahan.py` membangunnya ulang (`Assertion failed: !IsRooted()`). Muat di `BeginPlay` atau `PostInitializeComponents`.
- **Benda kecil tidak boleh bisa diinjak.** Mobil mainan pernah menjadi papan luncur yang membawa Kirana ke lubang. Benda kelas Ringan sekarang ditembus dan hanya tertendang.
- **Impor FBX membalik sumbu V.** Bahan memakai `1 - V` untuk lapisan UV kedua.
- **Matikan tabrakan lewat profil `NoCollision`.** `set_collision_enabled` kembali ke bawaan saat level dimuat.
- **Teks HUD butuh aset `UFont`.** Huruf bawaan Slate terukur tetapi tidak tergambar.
- **Titik tanpa bobot tulang tertinggal di tempat.** `tokoh.py` mengisinya dari titik terdekat.
- **Jaga jalur main di dalam rumah.** Perabot diam hanya di Y < -205. Jalur bufet |Y| < 60 dan tempat jatuhnya kaleng di (338, -190) harus kosong.
- **Pegang setiap objek mesin dengan `UPROPERTY`.** Bahan daun tipis pernah disimpan di struktur biasa. Pembersih memori membuangnya sesudah sekitar satu menit dan game mati.
- **Benda berukuran mungil di dalam tubuh tokoh lain harus tanpa tabrakan.** Kirana di telapak tangan pernah mendorong Damar keluar dari foto.
- **Radius "pakai" jangan pas-pasan.** Kandang, ayunan, dan sumbat pernah macet karena pemain berhenti kurang dari 1 cm di luar jangkauan.
- **Pemain otomatis tahu letak benda, manusia tidak.** Fase mengintip lulus uji padahal muka Oyen tidak pernah terlihat di layar Kirana. Untuk tiap petunjuk, buka gambarnya dan pastikan benda yang disebut ada di layar pemain itu.

- **Bantuan lompat jangan menarik kembali.** Pijakan yang baru ditinggalkan pernah menyeret Damar pulang ke batang hanyut. `Roam` di `RdtDamarFree.cpp` sekarang mengabaikannya.
- **Gambar layar tidak dipotong di garis tengah.** Kanvas HUD selebar dua pemain, jadi bentuk besar harus dijepit sendiri ke bagian tokohnya.
- **Layar belah jangan dianimasikan ukurannya.** Mengubah lebar `SplitscreenInfo` tiap bingkai pernah menggantung kartu grafis. Tirainya digambar saja.

- **Uji juga pemain yang tidak menurut.** Pemain otomatis selalu mengikuti alur, jadi ia tidak pernah menemukan bahwa lubang lantai bisa dilompati tanpa lemari. `lompat` dan `terobos` memeriksanya.
- **Jendela game dibesarkan Windows.** Di layar 150 persen, jendela 1920x1080 digambar 2880 piksel lebarnya dan terpotong. `bAllowHighDPIInGameMode=True` mematikan pembesaran itu.
- **Ukuran HUD dihitung dari lebar dan tinggi sekaligus.** Pakai `Tall` untuk letak dari bawah, bukan angka 1080.

- **Uji sambungan antarbagian, bukan hanya bagiannya.** Kincir dan air masing-masing lulus sendiri, tetapi sesudah Kincir Damar menghadap arah lain sehingga air tumpah ke sisi yang salah. Skenario `jatuh` melewati sambungan itu dalam 100 detik game. Balon juga pernah lulus sendiri, padahal sesudah mendarat Damar tetap dalam mode terbang dan tidak bisa berjalan. `balon_lanjut` memeriksanya.
- **Benda yang hidup di luar level jangan berinduk pada dunia.** Bahan kabut pernah dipegang cerita sambil berinduk pada dunia, sehingga "Ulang bagian ini" mematikan game (`Fatal World Leaks`). Induknya sekarang `GetTransientPackage()`. Skenario `ulang` memeriksanya.
- **Kecepatan yang dikunci tiap bingkai ikut fps.** Payung dulu turun 69 cm/detik di 60 fps dan lebih cepat lagi di 30 fps, karena gravitasi satu bingkai menumpuk di atas batasnya. Setengah tarikan itu sekarang dikembalikan.
- **Uji juga dengan waktu nyata.** `sup` lulus di waktu tetap, tetapi pernah macet di gudang saat dijalankan dengan `GAMBAR=1` tanpa `-benchmark`.
- **Jarak tombol jangan pas-pasan.** Pohon jeruk pernah menolak Damar yang berdiri 190,1 cm darinya karena batasnya 190. Beri kelonggaran paling sedikit 30 cm.

- **Impor ulang menambah badan tabrakan.** Model yang diimpor ulang mendapat kotak tabrakan tambahan, sehingga gapura kampung pernah tertutup dinding tak terlihat. `model.py` sekarang membuangnya dulu.
- **Batas daerah harus dua arah.** `Goal.Y < 200` tanpa `Abs` pernah melempar Damar dari sawah kembali ke gapura.
- **Benda raksasa jangan dipakai di dunia Damar tanpa skala.** Gembok loteng pernah tergeletak setinggi 2 meter di halaman.
- **V di Blender dihitung dari bawah gambar.** Petak atlas yang diukur dari atas harus dibalik (`rect()` di `buat_titip.py`). Pernah lupa: catatan kunci Nenek menampilkan tulisan layangan, dan uji otomatis tidak bisa melihatnya. Setiap tulisan di benda harus difoto dan dibaca.
- **Jangan mengompilasi saat uji sedang menyala.** UnrealBuildTool mengunci dirinya, sehingga game uji menggantung di `ValidatePlatforms` lalu dilaporkan "tidak ada hasil". Itu bukan kegagalan skenarionya; ulangi setelah kompilasi selesai.
- **Setengah detik pertama jangan diperlihatkan.** Daun pohon baru muncul setelah beberapa bingkai. Tirai cokelat (`GetVeil()` di `RdtGameMode`) menutupinya, dan cerita baru berjalan setelah tirainya terbuka.
- **Dunia hilang atau modelnya kasar di rekaman berarti memori kartu grafis penuh.** Model suara memegang sekitar 6 GB walau prosesnya ditunda. Rekam gambar hanya kalau pembuat suaranya sudah selesai.
- **Benda besar yang dilewati Damar harus bisa menipis.** Pintu kebun dan gapura pernah menutupi seluruh kameranya. Pasang bahan `MG_*` dari `thin_leaves()` lewat `ARdtGarden::BeginPlay`. Pagar, tiang ayunan, dan sumur memakai `MF_*`. Kalau `RDT_TIPIS` muncul di log, ada bahan yang belum punya kembaran.
- **Bangunan berongga perlu isi untuk kamera.** Pos ronda dan warung modelnya kosong di dalam, jadi kamera bisa masuk dan layarnya tertutup balok. Kotak tak terlihat bertanda `IsiBangunan` di `ARdtGarden::BeginPlay` menolak kamera saja, tokohnya tidak.
- **Kamera obrolan memilih sudut sendiri.** `ADamarCharacter::FaceTalker` menilai empat puluh sudut dan mengambil yang paling murah. Tembok pembatas tak terlihat harus dilewati waktu menghitung garis pandang, dan titik contohnya harus selebar kepala warga. Dulu Bu Minah tertutup pisang gantungnya karena dua hal itu.
- **Bunyi panjang yang terlanjur jalan juga menutupi dialog.** `FRdtMixer` hanya mengatur bunyi yang baru dimulai. Yang lebih dari 0,9 detik dicatat di `Tails` pada `RdtSound.cpp`, lalu dipelankan saat kalimat berikutnya mulai.
- **Kerasnya ucapan dinilai di 300 sampai 4000 Hz.** Detak jantung dan langkah Oyen keras di bawah 150 Hz, tetapi tidak menutupi kata-kata. `periksa_suara.py` dulu menghitung semuanya dan salah menunjuk penyebabnya.
- **Penggabungan berkas dimatikan (`bUseUnity = false`).** Unreal biasanya menggabung beberapa `.cpp`, dan pengelompokannya ikut status git. Nama yang sama di dua berkas lalu bentrok setelah commit, padahal sebelumnya lolos. Jangan dihidupkan lagi kecuali semua nama di ruang tanpa nama dibuat unik.
- **Lontaran otomatis harus mengunci arah mendatarnya.** `LaunchCharacter` masih bisa dibelokkan tombol. Damar yang ditarik dari lumpur pernah melayang balik ke lumpur yang sama tanpa akhir, dan itu cuma ketahuan lewat uji `_stik`. Lihat `Haul` di `ARdtTitip`.
- **Skenario `_acak` bisa gagal karena botnya, bukan gamenya.** Periksa `RDT_LACAK` dulu: kalau posisi kaki diam sementara tokohnya bebas, botnya menabrak perabot. `WalkRound()` memutarinya.
- **Cahaya di udara harus larut di tepinya.** Kerucut kaca pembesar pernah kelihatan seperti kaca cokelat yang memotong Damar di lembah. `M_Sinar` sekarang memudar di tepi, di dekat kamera, dan di dekat benda.
- **Sesudah menambah atau membuang komponen di aktor level, jalankan `level.py` lagi.** Nama komponennya memakai nomor urut.
- **Tepi miring memakai bahan yang salah.** `bmesh.ops.bevel` tanpa `material=-1` memberi semua tepi bahan pertama modelnya. Terlihat sebagai garis tipis yang tertinggal saat bendanya menipis. Kalau ada garis melayang di udara, periksa bahan tepinya dulu.
- **Mengubah `bentuk.py` tanpa mengubah cara main.** Setel `RDT_MODEL=<folder lain>` supaya model ditulis ke luar `Tools/model`, bandingkan tabrakannya dengan yang lama, baru timpa.
- **Uji cepat tidak menangkap semua kemacetan.** Uji cepat memakai fps tetap, jadi hasilnya selalu sama. Bunga di pulau macet pada sekitar separuh percobaan, tetapi hanya di waktu nyata dengan gambar. Sebelum memasang, ulangi bagian yang berubah beberapa kali dengan `GAMBAR=1`.
- **Tiruan dunia luar hanya terlihat oleh pemiliknya.** Komponen di `AOutsideView` memakai `SetOnlyOwnerSee`, jadi kamera adegan biasa melihat jendela kosong. Adegan memakai `AOutsideView::FindEye()` untuk layar Kirana. Kamera baru yang menghadap jendela rumah harus ikut rantai pemilik yang sama.
- **Warga yang dipinjam satu gambar adegan tetap di situ.** `Stage` baru kosong saat adegannya habis. Kalau gambar berikutnya butuh warga itu di tempat asalnya, panggil `Stage.Reset()` di `Begin`.
- **Urutan `Tick` menentukan pose siapa yang dibaca.** Rumah pernah ditempatkan memakai pose Damar satu bingkai sebelumnya, dan kepalanya masuk ke rumah. Itu hanya muncul saat `selesai` dijalankan utuh, bukan per bagian.
- **`Hands[Side]` punya dua arti.** Tanpa pegangan, itu letak pergelangan. Dengan `Grab` atau `Press`, itu titik di permukaan bendanya.

- **Impor `model.py` dulu, baru `tokoh.py`.** `tokoh.py` memakai bentuk yang dimasukkan `model.py`. Kalau terlewat, pesannya "titik tidak punya bobot".
- **Kulit di balik celana dibuat ramping.** Lutut Damar pernah menembus celananya saat berjalan. Bobot kain di sekitar lutut harus berpindah di tempat yang sama dengan kulitnya.
- **Badan yang tidak menapak ditarik turun oleh animasi bawaan.** `ABP_Unarmed` mencari lantai untuk telapaknya, dan menurunkan pinggul sampai 48 cm kalau tokohnya duduk atau bergantung. Akibatnya Damar pernah terbenam di sadel dan sikunya terangkat. Setiap gaya yang kakinya tidak menapak harus menyetel `Acting.bFloat = true`.
- **Plugin AndroidFileServer dimatikan di `.uproject`.** Kalau menyala, editor menulis `SecurityToken` baru ke `DefaultEngine.ini` setiap dibuka, lalu ikut terunggah ke repo publik.
- **Foto pegangan dari depan dan belakang.** Uji angka bilang tangan Damar tepat di gagang luncur, padahal gagangnya di belakang kepala. `-RdtTangan=1`, `2`, dan `3` memotret dari tiga sisi.

- **Bunyi yang berputar jangan dimainkan dengan `RdtAsset::Play`.** `S_geser` dan kawan-kawannya tidak pernah berhenti sendiri, dan pernah terdengar dari Titipan sampai bab selesai. Untuk sekali bunyi pakai aset yang tidak berputar.
- **`Interrupt` tidak memotong orang di tengah kata.** Kalimat yang sedang terucap diselesaikan dulu, antrean di belakangnya yang diganti. Hanya teriakan (suasana `!`, "AAAA", "Waaa") yang boleh memotong.
- **Laju animasi kaki harus diukur, bukan dikira-kira.** Kaki yang menapak harus diam terhadap lantai. Ukur dengan `periksa_gerak.py` sesudah mengubah kecepatan jalan atau ukuran badan.
- **Batas "sudah sampai" dan "sudah siap" di pemain otomatis tidak boleh bercelah.** Yang kedua harus lebih longgar, kalau tidak ia diam selamanya.
- **GPU macet (`DXGI_ERROR_DEVICE_HUNG`).** Tiga kali berhenti di `CullPerPageDrawCommandsCs`, bayangan virtual, selagi Lumen memakai antrean async compute. Karena itu `r.Lumen.AsyncCompute=0` di `DefaultEngine.ini`. Biayanya sekitar 3 fps. Kalau terjadi lagi, cari `Active GPU breadcrumbs` dan `Function =` di `Saved/Logs/RumahDiTangan.log`.

## Memegang benda

Setiap benda yang dipegang diberi tahu ke badan lewat dua perintah di `FRdtActing` (`RdtBody.h`):

- `Grab(sisi, titik, arah jari, arah telapak, jari-jari, arah batang)` untuk gagang, tali, dan pipa. Jari menekuk sampai menyentuh batangnya, jempol mengunci dari sisi lain.
- `Press(sisi, titik, arah jari, arah telapak, tekuk)` untuk permukaan rata: papan, lantai, sisi rantang.

Semua arah di ruang badan: X+ kiri tokoh, Y+ depan, Z+ atas. Benda yang menempel di tangan diletakkan di `GetGripSpot(sisi, jari-jari)`.
Mainan di halaman memakai `HoldGrips`. Tangan Kirana dibuat `paws()` di `Tools/buat_tokoh.py` dan bersembunyi di dalam lengan sweternya selama ia tidak memegang apa-apa.

Memeriksanya: tambahkan `-RdtTangan=1` (depan kiri), `2` (depan kanan), atau `3` (belakang) untuk kamera dekat ke tangan. `RDT_GENGGAM` di log menulis pegangan yang meleset lebih dari 2,5 cm.

## Menulis dialog

Kalimat ditulis sebagai `TEXT("K?Kok gelap?")`. Huruf pertama tokohnya (`D`, `K`, `J`, `N`), huruf kedua perasaannya: spasi biasa, `+` senang, `?` kaget, `!` marah, `~` sedih. Muka tokoh di dunia dan di kotak dialog mengikuti tanda itu. Tombol ditulis sebagai kata kunci, misalnya `{Enter}` untuk lompat Damar dan `{E}` untuk pakai Kirana, supaya ikut berubah kalau tombolnya diganti. Sesudah mengubah kalimat, jalankan `periksa_dialog.py` dan `buat_suara_tokoh.py`. Naskah urutnya di `naskah-bab-1.md`, dibuat ulang dengan `buat_naskah.py`.

## Letak kode bagian yang baru

| Berkas | Isi |
|---|---|
| `RdtStairs*`, `RdtStoryStairs.cpp` | Tangga Ambruk |
| `RdtSpring*`, `RdtDamarCave.cpp`, `RdtStorySpring.cpp` | Gua mata air |
| `RdtTitip*`, `RdtStoryTitip.cpp`, `RdtVillage.cpp` | Titipan Tetangga dan kampungnya |
| `RdtRiver.*` | Hanyut di sungai, ikan mas raksasa, dan lompatan kembali ke darat |
| `RdtLips.*`, `RdtLips.inl` | Buka tutup mulut menurut suara. `.inl` dibuat `buat_bibir.py` |
| `RdtStoryTalk.cpp` | Obrolan dengan Pak Jago di sela permainan |
| `RdtLessons.*` | Kartu tutorial. Satu baris per tombol: kapan muncul, apa gunanya, dan apa yang dihitung sudah dicoba |
| `RdtMixer.*` | Mengatur bunyi supaya tidak bertabrakan: paling banyak lima sekaligus, yang sering diulang mengecil, dan semuanya menepi saat ada yang bicara. `Tools/ukur_ramai.py` mengukurnya dari log |
| `RdtFolk.*` | Bu Minah, Ucup, dan Pak Darto: menoleh, menunjuk, mengintip ke jendela rumah |
| `RdtJago.*` | Pak Jago yang muncul di dekat kedua pemain |
| `RdtBind.*`, `RdtPad.*`, `RdtInput.h` | Susunan tombol dan stik |
| `RdtMenu.*`, `RdtHudMenu.cpp` | Menu, kartu "Siapa pegang apa?", dan halaman Ganti tombol |

## Letak kode bagian Kincir

| Berkas | Isi |
|---|---|
| `RdtMend` | Semua letak dan aturan, tanpa menyentuh dunia. Diuji di `Tests/RdtMendTests.cpp` |
| `RdtValley` | Benda yang bergerak di lembah dan loteng |
| `RdtDamarFree.cpp` | Damar tanpa rumah: lari, panjat, luncur, bidik |
| `RdtGameModeMend.cpp` | Tombol pakai, naik ke loteng, tercebur |
| `RdtStoryMend.cpp` | Dialog, petunjuk, dan perpindahan bagian |
| `RdtAutopilotMend.cpp` | Pemain otomatisnya |

## Letak kode bagian Sup dan Balon

| Berkas | Isi |
|---|---|
| `RdtSoup` | Semua letak dan aturan, tanpa menyentuh dunia. Diuji di `Tests/RdtSoupTests.cpp` |
| `RdtCellar` | Semua yang terlihat: gudang, jamur, payung, kentongan, pohon jeruk, panci, dan balon |
| `RdtGameModeSoup.cpp` | Tombol pakai kedua pemain dan naik turun gudang |
| `RdtStorySoup.cpp` | Dialog, petunjuk, suara, dan kabut |
| `RdtAutopilotSoup.cpp` | Pemain otomatisnya |

Kabutnya bahan pascaolah `M_Kabut` di `bahan.py`, bukan kabut tinggi bawaan. Kabut bawaan jauh lebih tebal di ruangan dalam karena ruangan itu terletak 100 meter di bawah tanah.

## Merekam video promosi

`bash rekam.sh bos 138` memainkan bagian itu otomatis dan menyimpan `Saved/Film/bos.mp4` (30 fps, tanpa tulisan di layar) beserta `bos.wav`. Waktunya dibuat tetap, jadi videonya tidak tersendat walau komputernya lambat. Belahan kiri dan kanan masing-masing 1080x960, sehingga bisa ditumpuk menjadi video tegak. Untuk adegan satu layar: `LEBAR=1920 TINGGI=1080 bash rekam.sh bos_adegan 200`. Waktu merekam, pengatur mutu otomatis (`RdtQuality`) tidak bekerja, jadi gambarnya selalu di tingkat tertinggi. Suara tanpa musik untuk video promosi direkam terpisah dengan `-RdtTanpaMusik -nullrhi`, lalu ditaruh di `Saved/Film/suara`.

## Kelancaran

Diukur ulang 26 Desember 2026 malam (album: 24 Desember) di RTX 4060 Laptop, 1920x1080, layar terbagi dua, waktu nyata tanpa `-benchmark`:

| Yang dijalankan | Rata-rata fps | 1% terburuk |
|---|---|---|
| Lembah dan loteng (`kincir`, 67 detik) | 77 | 62 |
| Gua mata air (`sumber`, 97 detik) | 79 | 64 |
| Kampung dan sawah (`titipan`, 89 detik) | 70 | 62 |
| Kabut, gudang, dan sup (`sup`, 138 detik) | 72 | 59 |
| Terbang dengan balon (`balon`, 69 detik) | 69 | 62 |
| Mulai dari Kirana mengecil (`kecil`, 352 detik) | 71 | 56 |
| Bos Oyen saja (`bos`, 138 detik) | 73 | 63 |
| Album (`album`, 3 detik) | 62 | 44 |

Belum diukur di komputer lain dan belum saat laptop memakai baterai.

Yang menjaga angka itu:
- Gambar dihitung pada 80% ukuran layar lalu dibesarkan oleh TSR.
- Riwayat TSR memakai ukuran layar, bukan lebih besar.
- Bayangan pohon tidak ikut bergoyang.
- `RdtQuality.cpp` menurunkan mutu bertahap kalau satu bingkai melewati anggaran waktunya, lalu menaikkannya lagi. Uji dengan `-RdtAnggaran=8`.

Saat mengukur, jalankan satu skenario saja. Dua permainan sekaligus membuat angkanya tidak berarti.
