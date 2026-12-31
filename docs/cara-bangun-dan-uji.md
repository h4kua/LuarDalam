# Gendong Rumah: Cara Membangun dan Menguji

Semua perintah dijalankan dari `RumahDiTangan/Tools` memakai Git Bash, kecuali disebut lain.

Panduan ini mendokumentasikan proyek dan skenario uji build saat ini. Label `bab`, `bagian`, serta kunci uji di bawah mengacu pada Bab 1 yang sudah dibuat; itu bukan pembagian atau spesifikasi cerita utuh baru. Untuk arah cerita dan traversal, lihat `docs/cerita-lengkap.md` dan `docs/rencana-6-bab.md`.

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
| `-RdtKeliling=8` | Delapan detik sesudah tiap bagian mulai, kedua tokoh menengok ke empat arah dan difoto (`<skenario>_keliling<babak>_<arah>.png`), untuk mencari pemandangan yang kosong |
| `-RdtSamping` | Kamera dari samping selama di talang, untuk memeriksa sikap duduknya |
| `-RdtMalam` | Memainkan bagian lama versi malam |
| `-RdtAnggaran=8` | Mengubah batas waktu GPU dalam milidetik, untuk menguji penurunan mutu |

Strip foto berdua tersimpan di `RumahDiTangan/Saved/Foto`.

## Membuat game jadi yang bisa dibagikan

```powershell
.\RumahDiTangan\Tools\paket.ps1 -Engine 'E:\UE_5.9'
```

Hasilnya `Paket/GendongRumah-Windows.zip`, bisa dijalankan tanpa Unreal. Alat pemaket hanya membawa aset yang tertaut dari level. Game ini mencari asetnya lewat nama, jadi folder aset baru harus ditulis di `DirectoriesToAlwaysCook` di `Config/DefaultGame.ini`. Kalau lupa, game di editor baik-baik saja, tetapi versi jadinya kehilangan suara atau benda.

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
| Periksa model | `periksa_model.py -- i/6` (i dari 0 sampai 5, boleh bersamaan) | Mencari permukaan yang terbalik atau bolong. `TERBALIK` dari arah bongkahnya, `PUNGGUNG` dari sinar yang ditembakkan dari luar. Jalankan tiap kali membuat model baru |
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
6. `python ratakan_ucapan.py` menyamakan keras semua ucapan, supaya Damar yang bersuara rendah sama jelasnya dengan Kirana. `... ukur` hanya mengukur.
7. `python buat_bibir.py`, kompilasi, lalu jalankan `unreal/_1.py` di editor.

Iramanya ditiru dari `rekaman/acuan/suasana_<Tokoh>_<suasana>.wav`. Jangan memakai petunjuk berupa kata ("cheerful, bouncy") di depan kalimat: suaranya jadi patah-patah, 2,6 potongan per kalimat dibanding 1,3. Contoh yang isinya kata lepas ("Panci. Panci.") juga jangan dipakai.

Mengganti suara dasar seorang tokoh: ubah gambarannya di `CAST`, `buat_bicara.py acuan <Tokoh>`, `pilih_bicara.py ukur`, lalu `pilih_bicara.py ulang 0.6 1 <Tokoh>` dan `pilih`. Semua kalimatnya ikut direkam ulang.

Semua 980 kalimat memakan waktu sekitar satu setengah jam di RTX 4060 Laptop. Mengganti satu kalimat hanya beberapa detik.

### Bahasa Inggris

Sumbernya tetap kalimat Indonesia di dalam kode. Inggrisnya dibaca dari tabel waktu ditampilkan (`RdtWords`), jadi pemain bisa berganti bahasa di tengah permainan. Suara Inggris bernama `S_en_<id>`, dengan id dari kalimat Indonesianya.

Sesudah menambah atau mengubah kalimat atau tulisan layar:

1. Kalimat dialog: `python buat_inggris.py kurang` menambahkan yang belum ada ke `inggris/dialog.txt`. Isi baris `= ` di bawahnya. Tulisan layar ditambahkan sendiri di `inggris/layar.txt`.
2. `python buat_inggris.py` menulis `RdtEnglish.inl` dan menolak yang belum diterjemahkan, tanda tombol yang berbeda, dan terjemahan yang bertabrakan. `python periksa_dialog.py inggris` memeriksa kalimatnya muat di kotak.
3. Suaranya sama seperti langkah di atas dengan kata `inggris` di belakang: `buat_bicara.py inggris`, `buat_bicara.py periksa inggris` (berulang sampai bersih), `buat_bicara.py bandel inggris` untuk kalimat yang nadanya tetap melompat, `rapikan_jeda.py inggris`, `ratakan_ucapan.py`, `python buat_bibir.py inggris`, kompilasi, `unreal/_1.py`. Mengubah terjemahannya saja juga merekam ulang suaranya.
4. Mainkan dengan `LAIN='-RdtInggris -LogCmds="LogRdt Verbose"' GAMBAR=1 bash uji.sh <bagian>`. `RDT_BELUM` di log adalah tulisan yang belum punya terjemahan, `RDT_BISU` kalimat tanpa suara.

Untuk suara Inggris, petunjuk suasana berupa kata di depan kalimat tidak membuatnya patah-patah (0,3 potongan per kalimat), jadi `pilih_bicara.py` tidak dipakai. Nama Indonesia ditulis menurut bunyinya di `NAMES` pada `buat_bicara.py`.

### Kalau ada kata yang dibaca salah

Tulisan Indonesia tidak membedakan e pada "enak" dan e pada "senang". `buat_bicara.py` membaca e sebagai pepet kecuali kata dasarnya ada di kamus `READ` (dengan é) atau `FOREIGN` untuk kata asing. Kata dasar cukup ditulis sekali, imbuhannya dikenali sendiri. Sesudah suaranya berubah, `buat_bibir.py` harus dijalankan lagi, karena ia mengukur buka tutup mulut dari berkas suaranya ke `RdtLips.inl`.

## Mengimpor aset tanpa membuka editor

`bash impor.sh model.py` menjalankan skrip di `unreal/` tanpa jendela. Dengan `PROYEK=...` impornya masuk ke salinan proyek, lalu `Content`-nya disalin. Cari `HILANG` di `Saved/Logs/Impor.log`.

## Membangun saat game sedang dibuka

Game yang terbuka mengunci DLL dan aset proyek. Buat folder kedua yang berisi tautan ke `Config`, `Saved`, `Source`, dan `Tools`, salinan `Content`, serta `Binaries` dan `Intermediate` sendiri. Lalu uji dengan `PROYEK="<folder itu>" bash uji.sh ...`. Sesudah game ditutup, pasang keduanya ke proyek asli dalam satu kali kerja: salin `Content`, lalu jalankan `kompilasi.ps1`.

**Jangan memasang separuh.** Pada 25 Desember 2026 hanya `Content` yang tersalin. Game yang dimainkan pengguna jadi memakai level baru dengan kode lama, sehingga tombol tidak bisa diganti dan banyak hal rusak sejak awal. Bandingkan tanggal `Binaries/Win64/UnrealEditor-RumahDiTangan.dll` di kedua folder sebelum menyatakan selesai.

## Menguji

- `bash uji.sh unit` untuk 87 uji hitungan.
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
| `bos_pagar` | Damar mencoba memanjat keluar kebun dari 15 tempat |
| `bos_oleng` | Damar sengaja tidak menahan badan saat Oyen menempel |
| `sup`, `balon` | Bagian Sup Wangi dan Balon Kompor. `sup_tombol`, `sup_stik`, `balon_tombol`, dan `balon_stik` lewat tombol atau stik sungguhan |
| `sup_kabut` | Damar nekat menembus kabut dan harus kembali ke halaman |
| `sup_turun` | Kirana sengaja turun ke lantai gudang, lalu naik lagi lewat tangga tali di rak garam |
| `tangga_belakang` | Damar sengaja jatuh ke belakang papan, lalu harus memutari meja untuk naik lagi |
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
| `lereng`, `lereng_iseng`, `lereng_pingsan` | Lereng longsor, dengan `LAIN="-RdtMalam"` |
| `tamat_lereng` | Dari longsoran sampai tamat, tanpa `LAIN`, sekitar tujuh menit. Lebih cepat daripada `utuh` untuk memeriksa sambungannya |
| `lereng_sendiri` | Kirana diam. Damar mencoba melompati celah lebar dari berbagai bibir. Gagal kalau ia sampai seberang |
| `talang` | Perjalanan malam: loteng, jari di jendela, dan talang tebing lewat cabang yang curam, tanpa adegan |
| `talang_landai` | Sama, lewat cabang yang landai |
| `talang_adegan` | Sama, dengan semua adegannya diputar supaya bisa difoto |
| `talang_loteng` | Damar diam di loteng. Lampunya tidak boleh ketemu |
| `talang_sendiri`, `talang_lamun` | Kirana tidak membantu sama sekali, atau hanya membantu di dudukan. Rumahnya tidak boleh sampai ke lembah |
| `malam`, `malam_adegan`, `malam_iseng`, `malam_terperosok`, `malam_diam` | Genteng bocor sampai tepi tebing |
| `tamat`, `utuh` | Cerita malam sampai "Tamat". `tamat` mulai dari kampung (`BATAS=900`), `utuh` dari menit pertama (`BATAS=2900`). Jalankan `utuh` sesudah mengubah sambungan antarbagian: uji per bagian selalu mulai langsung di bagiannya, jadi bug sambungan tidak kelihatan. `LAIN="-RdtMalam"` memainkan `titipan`, `sumber`, `balon`, `kecil`, atau `bos` versi malam |
| `tempuran`, `tempuran_adegan`, `tempuran_iseng`, `tempuran_diam` | Tempuran dari beringin sampai jembatan timbang. `LAIN="-RdtDudukan=4"` mulai dari tahap ke-4 (0 akar, 1 mercusuar, 2 batang, 3 gagak, 4 teratai, 5 roda, 6 timbangan) |
| `tangga_lantai`, `tangga_lantai_sendiri`, `tangga_lantai_pingsan` | Lantai atas yang lapuk, dengan `LAIN="-RdtMalam"`. Yang `_sendiri` harus berhenti di lantai pertama |
| `gorong` dengan `LAIN="-RdtMalam -RdtDudukan=6"` | Langsung dikejar air |
| `gorong`, `balai`, `angkot` | Tiga bagian malam sesudah gua. Semuanya punya `_adegan`, `_iseng`, dan `_sendiri`. Yang `_sendiri` tidak boleh lulus. `LAIN="-RdtDudukan=2"` mulai dari tahap kedua |
| `sup_sendiri`, `sup_ketuk`, `sup_nekat` | Sup dengan satu pemain diam atau asal ketuk. Tidak boleh lulus |
| `foto` | Dua strip foto dan kembali ke tempat semula |
| `album` | Album bab dan fps |
| `gerak` | Kaki tidak tergelincir dan tangan tepat di rumah. Perlu gambar |
| `hanyut`, `jatuh`, `tabrak`, `jepit` | Empat cara gagal di jembatan dan air |
| `lompat` | Kirana berulang kali mencoba melompati lubang sebelum lemarinya digeser. Tidak boleh ada yang berhasil |
| `terobos` | Pemain curang: 29 percobaan melompati pagar, sungai, dan pintu yang belum waktunya. `lolos` harus 0 |
| `hiasan` | Setiap benda kecil meluncur di sudut yang benar |
| `ulang`, `tombol` | Mengulang dari awal dan semua tombol papan ketik |

Akhiran `_acak` membuat pemain otomatis menekan tombol sembarangan dulu, lalu bagiannya tetap harus bisa diselesaikan. `selesai`, `tombol`, dan `stik` menamatkan seluruh bab dan butuh `BATAS` paling sedikit 1100.

Akhiran `_iseng` meniru pemain yang tidak mengikuti tujuan: di sela-sela tugas ia berlari ke arah sembarang, melompat terus, dan menekan apa saja. Bagiannya tetap harus bisa ditamatkan, dan tidak ada yang boleh jatuh dari dunia. `LAIN='-RdtBenih=<angka>'` mengganti urutan isengnya. Sesudah tiga kali mulai atau lima menit ia berhenti berulah (`IsRowdy`). Tanpa batas itu, bagian yang mematikan tidak pernah selesai karena celaka berdua mengulang bagiannya.

Setiap Kirana jatuh, baris `RDT_JATUH` mencatat jejak langkahnya.

Setiap skenario yang Damar-nya membawa rumah juga mencetak `RDT_TEMBUS|...|kepala ke rumah`: sedalam apa kulit kepala dan rambutnya masuk ke rumah. Di bawah 2,5 cm berarti hanya gelungan kainnya yang tertekan.

### Prototipe ukuran dunia

`bash prototipe.sh` membuka tanjung, Tempuran, dan pohon baikan dari kotak polos pada malam hari. Damar berjalan turun 45 meter, Kirana melihat dari jendela rumah di kepalanya, dan di tiga tempat keduanya disuruh menunjuk arah rumah dan pohon. Lulus kalau tidak ada yang perlu ditanya dua kali. Jawabannya tercetak di layar dan di baris `RDT_TUNJUK` pada `Saved/Logs/Prototipe.log`. Tombol L mematikan lampu tiang, untuk membandingkan.

`bash prototipe.sh uji` memainkannya sendiri dan memotret ke `Saved/UjiMiring/dunia_*.png`. Itu hanya membuktikan jalurnya bisa ditempuh dan lampunya terlihat, bukan bahwa orang tidak tersesat.

### Memeriksa gerak dan suara satu bab

Tambahkan pada baris perintah game bersama `-RdtAuto=<bagian>`:

- `-RdtJejak=<berkas.csv>` mencatat letak badan, tangan, kaki, dan kamera kedua tokoh tiap langkah. `python periksa_gerak.py <berkas.csv>` mencari kaki yang meluncur, badan yang melompat, dan kamera yang menyentak.
- `-RdtFilmTiap=<n>` menyimpan satu gambar tiap n langkah, dan `-RdtFilmLayar` ikut merekam tulisan di layar.
- `python periksa_suara.py <rekaman.wav> <catatan.log>` mencari ucapan yang terpotong, tenggelam, atau bertumpuk. Rekam suaranya pada `-fps=30`, karena pada 60 lajunya menjadi dua kali.

## Jebakan yang sudah pernah kena

- **Ruangan di dalam rumah dibangun terpisah, berjauhan.** Ambang yang isinya harus kelihatan dibuat dengan `ARdtCelah::Open` (`RdtCelah.cpp`): kamera kedua di ruangan sebelah, dipaskan ke tepi pintunya. Bahannya dibuat `PERENDER=1 bash impor.sh celah.py`. Lubang di lantai memakai arah masuk -90 derajat, di langit-langit 90 derajat. `WatchDamar` kalau yang memandang Damar, `Follow` kalau tujuannya berganti menurut cerita. `GAMBAR=1 bash uji.sh sup_ambang` dan `sumber_ambang` memotret isinya.
- **Jangan menguji dengan foto selagi suara dibuat.** GPU-nya dipakai berdua, ujinya kehabisan waktu tanpa baris `RDT_HASIL`.
- **Lubang yang memang tanpa dasar harus dikecualikan di `IsOffMap`.** Kalau tidak, pemain ditarik balik di tengah lompatan dan kelihatannya seperti lompatannya kurang jauh. Tandanya `RDT_LUAR` lalu `RDT_LEPAS` berulang di tempat yang sama.
- **Tanah siang `SM_Tanah` masih mengenai garis lacak selama cerita malam**, walau tidak kelihatan. Tumbuhan yang ditebar di atasnya melayang.
- **Ruangan yang lebih sempit dari rumahnya memasukkan jari raksasa Damar.** `Fit` di `OutsideView.cpp` melebarkan dunia luarnya.
- **Editor yang terbuka mengunci DLL proyek yang sama.** Pesannya `LNK1104`. Kompilasi di proyek satunya.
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
- **Bahan benda dipoles `unreal/poles.py`**, dijalankan `PERENDER=1 BATAS=300 bash impor.sh poles.py`. Tanpa PERENDER bahannya tidak jadi.
- **Sisa laju sesudah `LaunchCharacter`** menyeret tokoh melewati tempat mendaratnya. Damar yang ditarik dari lumpur pernah tercebur lagi di sisi belakang pematang. Nolkan lajunya waktu ia menapak.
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
- **`Interrupt` tidak memotong orang di tengah kata.** Kalimat yang sedang terucap diselesaikan dulu, antrean di belakangnya yang diganti. Teriakan (suasana `!`) boleh memotong omongan biasa, tetapi tidak memotong teriakan lain, kalimat yang tinggal ujungnya, atau percakapan cerita. Jeritan jatuh ("AAAA", "Waaa") selalu memotong.
- **Percakapan yang membawa cerita ditulis dengan `SayKeep` atau `InterruptKeep`, bukan `Say` dan `Interrupt`.** Sisanya disambung lagi sesudah disela. Dengan `Interrupt` biasa, pemain yang cepat tidak pernah mendengar alasan tugasnya: sebelum 29 Desember sekitar 140 kalimat hilang dalam satu bab, termasuk penjelasan kancing hati dan surat Nenek. Kalau yang dibicarakan sudah terjawab, panggil `ReleaseKept()`. Kalimat yang tidak sempat terucap tercatat sebagai `RDT_HILANG` di log verbose; sesudah menambah dialog, baca daftarnya dan pastikan isinya cuma celetukan.
- **Laju animasi kaki harus diukur, bukan dikira-kira.** Kaki yang menapak harus diam terhadap lantai. Ukur dengan `periksa_gerak.py` sesudah mengubah kecepatan jalan atau ukuran badan.
- **Batas "sudah sampai" dan "sudah siap" di pemain otomatis tidak boleh bercelah.** Yang kedua harus lebih longgar, kalau tidak ia diam selamanya.
- **Pantulan harus mengecil sendiri.** Kasur di Tangga Ambruk pernah memantulkan Damar tanpa akhir. Pantulan yang tidak ditolak tepat waktu sekarang kehilangan tenaga.
- **Urutan `EOyen` dipakai untuk membandingkan.** `Mood <= Hooked` berarti sedang mengejar, dan `Aiming` sampai `Ticklish` berarti cakarnya ada di ruang raksasa. Menambah suasana baru harus di tempat yang benar. Nomor babaknya pakai `FOyenSim::Run`, `Cling`, `Hunt`, `Home`, jangan angka.
- **Kamera yang dekat ke rumah harus ikut rumahnya.** Rumah terayun sampai 20 cm waktu Damar limbung, padahal di luar satu jendela cuma 6 cm. Kamera yang diam pernah memotret jendela sebelahnya. Isi `FRdtShot::Track`, yang dihitung ulang tiap saat.
- **Jangan menguji dengan gambar selagi suara dibuat.** Keduanya memakai kartu grafis. Gambarnya tinggal 4 fps, tekanan tombol pemain otomatis terlewat, dan ujinya gagal tanpa ada yang rusak.
- **Kartu tutorial harus diperiksa dari fotonya.** `GoalAge` pernah tidak balik ke bawah nol sesudah kartu judul bab, jadi semua kartu sesudah bagian Jembatan tertutup selamanya, termasuk di v0.2.1. Uji otomatis tidak merasa ada yang hilang.
- **Jangan menaruh apa pun di antara kamera dan orangnya, atau di depan jendela Kirana.** Di Tempuran, pipa bambu setinggi kepala pernah menutupi kolam dari jendela dan menjepit kamera Damar. Pipanya sekarang ditanam. Sesudah mengubah letak benda, buka foto kedua layar.
- **GPU macet (`DXGI_ERROR_DEVICE_HUNG`).** Tiga kali berhenti di `CullPerPageDrawCommandsCs`, bayangan virtual, selagi Lumen memakai antrean async compute. Karena itu `r.Lumen.AsyncCompute=0` di `DefaultEngine.ini`. Biayanya sekitar 3 fps. Kalau terjadi lagi, cari `Active GPU breadcrumbs` dan `Function =` di `Saved/Logs/RumahDiTangan.log`.

## Memegang benda

Setiap benda yang dipegang diberi tahu ke badan lewat dua perintah di `FRdtActing` (`RdtBody.h`):

- `Grab(sisi, titik, arah jari, arah telapak, jari-jari, arah batang)` untuk gagang, tali, dan pipa. Jari menekuk sampai menyentuh batangnya, jempol mengunci dari sisi lain.
- `Press(sisi, titik, arah jari, arah telapak, tekuk)` untuk permukaan rata: papan, lantai, sisi rantang.

Semua arah di ruang badan: X+ kiri tokoh, Y+ depan, Z+ atas. Benda yang menempel di tangan diletakkan di `GetGripSpot(sisi, jari-jari)`.
Mainan di halaman memakai `HoldGrips`. Tangan Kirana dibuat `paws()` di `Tools/buat_tokoh.py` dan bersembunyi di dalam lengan sweternya selama ia tidak memegang apa-apa.

Memeriksanya: tambahkan `-RdtTangan=1` (depan kiri), `2` (depan kanan), atau `3` (belakang) untuk kamera dekat ke tangan. `RDT_GENGGAM` di log menulis pegangan yang meleset lebih dari 2,5 cm.

## Menulis dialog

Kalimat ditulis sebagai `TEXT("K?Kok gelap?")`. Huruf pertama tokohnya (`D`, `K`, `J`, `N`), huruf kedua perasaannya: spasi biasa, `+` senang, `?` kaget, `!` marah, `~` sedih. Muka tokoh di dunia dan di kotak dialog mengikuti tanda itu. Tombol ditulis sebagai kata kunci, misalnya `{Enter}` untuk lompat Damar dan `{E}` untuk pakai Kirana, supaya ikut berubah kalau tombolnya diganti. Sesudah mengubah kalimat, jalankan `periksa_dialog.py` dan `buat_suara_tokoh.py`, lalu perbarui bahasa Inggrisnya. Naskah urutnya di `naskah-bab-1.md`, dibuat ulang dengan `buat_naskah.py`.

## Letak kode bagian yang baru

| Berkas | Isi |
|---|---|
| `RdtStairs*`, `RdtStoryStairs.cpp` | Tangga Ambruk |
| `RdtSpring*`, `RdtDamarCave.cpp`, `RdtStorySpring.cpp` | Gua mata air |
| `RdtTitip*`, `RdtStoryTitip.cpp`, `RdtVillage.cpp` | Titipan Tetangga dan kampungnya |
| `RdtRiver.*` | Hanyut di sungai, ikan mas raksasa, dan lompatan kembali ke darat |
| `RdtLips.*`, `RdtLips.inl`, `RdtLipsEn.inl` | Buka tutup mulut menurut suara. `.inl` dibuat `buat_bibir.py` |
| `RdtWords.*`, `RdtEnglish.inl` | Tabel bahasa Inggris dan penerjemahnya |
| `RdtStoryTalk.cpp` | Obrolan dengan Pak Jago di sela permainan |
| `RdtLessons.*` | Kartu tutorial. Satu baris per tombol: kapan muncul, apa gunanya, dan apa yang dihitung sudah dicoba |
| `RdtMixer.*` | Mengatur bunyi supaya tidak bertabrakan: paling banyak lima sekaligus, yang sering diulang mengecil, dan semuanya menepi saat ada yang bicara. `Tools/ukur_ramai.py` mengukurnya dari log |
| `RdtFolk.*` | Bu Minah, Ucup, dan Pak Darto: menoleh, menunjuk, mengintip ke jendela rumah |
| `RdtJago.*` | Pak Jago yang muncul di dekat kedua pemain |
| `RdtBind.*`, `RdtPad.*`, `RdtInput.h` | Susunan tombol dan stik |
| `RdtMenu.*`, `RdtHudMenu.cpp` | Menu, kartu "Siapa pegang apa?", dan halaman Ganti tombol |

## Letak kode Perjalanan malam (cerita baru)

| Berkas | Isi |
|---|---|
| `RdtLampRules.h` | Aturan mencocokkan tiga lampu dari jendela loteng. Diuji `Rdt.Lampu` |
| `RdtGutterRules.*` | Aturan talang: miring, laju, celah, sambungan, tikungan, dudukan. Diuji `Rdt.Talang` |
| `RdtGutterTrack.inl`, `RdtGutterPlants.inl` | Titik jalur dan letak tanaman. Dibuat `Tools/jalur_talang.py`, jangan diubah tangan |
| `RdtGutter.*` | Tebing, talang, dan lampu di kejauhan. Hanya ada kalau bagian ini dimainkan |
| `RdtDamarTalang.cpp` | Gerak dan kamera Damar di talang |
| `RdtStoryTalang.cpp` | Dialog, petunjuk, dan adegan `tebing`, `jari`, `lembah_malam` |
| `RdtAutopilotTalang.cpp` | Pemain otomatisnya |
| `Tools/buat_talang.py` | Semua modelnya |
| `RdtNight.*`, `RdtStoryMalam.cpp`, `Tools/buat_malam.py` | Halaman, bus, dan jembatan gantung malam, beserta dialognya |
| `RdtConfluenceRules.*` | Aturan Tempuran: pegangan, sorot, batang, gagak, teratai, roda, timbangan. Diuji `Rdt.Tempuran` |
| `RdtStoryTamat.cpp` | Cerita malam dari kampung sampai tamat: kalimat pengganti (`Tonight`), jam (`GetAir`), banjir, subuh, pulang |
| `RdtConfluence.*`, `RdtConfluencePlan.inl`, `Tools/buat_tempuran.py` | Tempatnya, tumbuhannya, dan modelnya |
| `RdtDamarTempuran.cpp`, `RdtGameModeTempuran.cpp` | Gerak Damar di tiap tahap, dan tombol "pakai" |
| `RdtStoryTempuran.cpp`, `RdtAutopilotTempuran.cpp` | Dialog, tugas, adegan, dan pemain otomatisnya |
| `RdtStoryTugas.cpp` | Baris kedua di bawah tugas: tombol dan cara memulainya, untuk semua bagian |

Tambahkan `-RdtSamping` untuk kamera dari samping, atau `-RdtDudukan=2` untuk mulai dari dudukan kedua.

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
| `RdtTrail.*`, `RdtStorySetapak.cpp` | Jalan setapak penyambung antar tempat. Tanahnya `setapak()` di `buat_balai.py` |
| `RdtDamarTitip.cpp` | Rumah disandarkan di depan bangku tetangga |
| `RdtLantai.*`, `RdtLantaiRules.h`, `RdtStoryLantai.cpp`, `RdtAutopilotLantai.cpp`, `Tools/buat_lantai.py` | Lantai atas yang lapuk. Kembaran mungilnya di `AHouseCarried::ShowUpper` |
| `RdtPipe.*`, `RdtGuling.cpp`, `RdtStoryGorong.cpp` | Gorong-gorong |
| `RdtBalai.*`, `RdtAngkot.*`, `RdtTukar.cpp` | Balai, angkot, dan bertukar tempat |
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

## Tambahan 30 Desember 2026

**Alat baru**

| Skrip | Gunanya |
|---|---|
| `buat_bak.py`, `buat_ramai.py` | Model Tangga Air, dan tumbuhan, hewan kecil, serta tambalan atap |
| `buat_jalur.py` | Membaca `RDT_JALUR` di catatan pemain otomatis (perlu `LogRdt Verbose`), lalu menulis `RdtJalur.inl`. Jalankan lagi kalau jalan yang dilewati Damar berubah |
| `buat_tekstur.py Kusut Pori` | Dengan nama, hanya tekstur itu yang ditulis ulang |
| `unreal/bahan_baru.py` | Membuat bahan yang belum ada tanpa menyusun ulang induknya. `PERENDER=1 BATAS=110` |
| `unreal/tokoh_rupa.py` | Kulit, kaus, celana, dan rambut kedua tokoh. `PERENDER=1` |

**Skenario baru:** `bak`, `bak_iseng`, `bak_sendiri`; akhiran `_pingsan` (Damar, Kirana, lalu dua-duanya pingsan di tempat; untuk gorong, balai, angkot, dan balon), `_berdua` (dua-duanya celaka, lalu bagiannya diulang) dan `_sapa` (saling mengetuk).

**Jebakan**

- `parents()` di `bahan.py` dan `poles.py` bisa menjatuhkan editor (`!IsRooted()`) kalau induknya sudah ada. Tambah induk baru lewat skrip sendiri, atau ganti isi simpulnya di tempat seperti `daun.py`.
- Bentuk badan berubah berarti `model.py` dulu, baru `tokoh.py`. Kalau terbalik: "titik tidak punya bobot".
- Tembakan garis ke tanah di `BeginPlay` belum mengenai apa-apa. Tunggu satu dua gambar. Lantai kotak yang tidak kelihatan juga ikut kena.
- Langit cerita malam hanya lewat `ApplySky()`. `FRdtAir::Apply` langsung akan ditimpa `TickSky` beberapa detik kemudian.
- `SM_Bantal` adalah ransel Kirana, bukan bantal.
- Di cerita malam kampung dan warganya disembunyikan sesudah gua (`ShowVillage(false)`). Yang butuh melihatnya lagi memanggil `UnveilVillage()`. Warga yang "tidak muncul" biasanya karena ini.
- `-RdtLihat=X,Y,Z,TX,TY,TZ` memaku kamera Damar di satu tempat selama uji bergambar, untuk memeriksa benda yang jarang masuk layar.
- Letak cerobong yang dipakai balon ditulis di `RdtBalloon.cpp` menurut `home()` di `level.py`. Rumah warga pindah berarti angka itu ikut diganti.

- **Jangan membaca hasil uji sesudah kompilasi yang gagal.** `uji.sh` tetap jalan memakai versi lama dan tetap mencetak LULUS.
- **Yang celaka harus melepas benda yang dipegangnya.** Tiang terpal pernah tetap menempel di tangan Damar yang pingsan, lalu roboh dan menyeret Kirana.
- **Jalur balon berbelok seketika waktu lingkaran tambahan disisipkan.** Arahnya dihaluskan di `FBalloonSim::Heading`; jangan memakai `WayAt` langsung untuk posisinya.
- **Uji `_pingsan` memakai kejadian aslinya** (`Rehearse` di aturannya), dan memotret `celaka6D` dan `celaka6K` waktu kena, terduduk, dan hampir pulih. Lihat fotonya: yang kena harus tampak, dan reaksinya harus cocok dengan sebabnya.
- **Bagian baru yang lulus sendirian belum tentu tersambung.** `lereng` dan `sup` lulus, tetapi sesudah lereng Kirana terkunci di atap dan ceritanya berhenti. Selama jalan setapak babaknya masih yang lama, jadi keadaan khusus (duduk, bergantung, bertukar) harus dilepas dan tidak boleh dipasang lagi dari babak. Tiap bagian baru diuji dengan `tamat_lereng` atau `utuh`.
- **Kaki di lumpur bukan kaki di bongkah.** `FLerengSim::On` memeriksa tinggi telapaknya juga. Sebelumnya Damar yang sudah jatuh dianggap sampai di bongkah di atasnya, sehingga celah lebarnya terlewati sendirian.
- **Keyboard Parsec dikenali dari alat yang kosong.** Windows mencatat tombol kiriman program dengan `hDevice` nol (`RdtTeman.cpp`). Program pengubah tombol juga begitu, jadi pilihan otomatis baru memisahkan kalau `parsecd.exe` atau `sunshine.exe` berjalan. `-RdtTeman=2` memaksanya untuk uji. Dengan `-RenderOffscreen` pendengarnya tidak dipasang.
- **Jangan membuat suara sambil memfoto.** Kartu grafisnya penuh, permainannya melambat, dan ujinya kehabisan waktu.
- **Benda di dalam rumah bisa ikut hilang di cerita malam.** `ARdtNight::HideDay` menyembunyikan semua bagian `ARdtValley`, padahal tangga tali dan lubang langit-langit dapur juga miliknya, jadi Kirana tampak memanjat udara. Yang harus tetap ada dicatat di `Stays`. Periksa foto `panjat_*` di versi malam, bukan hanya siang.
- **Kaki yang memanjat harus menginjak sesuatu.** Pakai `RdtMath::HoldRung`: tiap telapak diam di satu anak tangga lalu pindah. `Pedal` dan `Crank` hanya mengayuh di udara. Tali yang panjang diregangkan lewat skalanya, jadi jarak anak tangganya ikut melebar; raihan tangan diukur dalam cm. Kalau model tangganya diubah, samakan angka di `RdtTangga.cpp`.
- **Mencari tokoh yang melayang.** Tiap uji mencatat `RDT_MELAYANG` dan memotret `melayang_bXX_D/K` kalau tokoh diam di udara lebih dari 0,6 detik. Talang, batang hanyut, balon, atap angkot, dan gorong-gorong selalu ikut tercatat karena pijakannya tidak punya tabrakan; lihat fotonya sebelum menganggapnya bug.
