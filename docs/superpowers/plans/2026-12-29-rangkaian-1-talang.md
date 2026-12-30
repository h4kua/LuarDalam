# Rangkaian 1: talang tebing

**Tujuan:** beat 1.6 sampai 1.8 (loteng, jari di jendela, talang tebing) bisa dimainkan berdua di game yang sebenarnya, malam hari.

**Spec:** `docs/rancangan-dunia-dan-traversal.md` bagian E rangkaian 1, dan `docs/cerita-lengkap.md` rangkaian 1.

## Keputusan

- Bab 1 yang lama tidak diubah. Perjalanan baru punya titik simpan sendiri, `talang`, dan pilihan sendiri di menu judul. Sesudah sampai di bawah: "Bersambung".
- Babak baru `EStoryBeat::Talang` disisipkan antara `Tangga` dan `Kincir`, sesuai urutan ceritanya. Bab 1 tidak pernah melewatinya.
- Tebingnya aktor sendiri (`ARdtGutter`), dibuat hanya kalau bagian ini dimainkan, jauh dari halaman. Bab 1 tidak menanggung bebannya.
- Bendanya bertanda `Luar`, jadi Kirana melihat tebing yang sama meluncur di balik jendela belakang.
- Titik jalur ditulis sekali di `Tools/jalur_talang.py`, dan dari situ dibuat modelnya (`buat_talang.py`) serta `RdtGutterTrack.inl`.

## Aturan main

| Hal | Damar | Kirana |
|---|---|---|
| Miring rumah | Mencondongkan badan, paling banyak 12 derajat | Berlari ke sisi dapur, paling banyak 12 derajat |
| Laju | Mengerem dengan sandal. Sandalnya panas kalau terlalu lama | - |
| Celah miring | Butuh 17 derajat ke arah celahnya, jadi harus berdua | sama |
| Tikungan | Rumah terlempar ke luar. Tiangnya ada di sisi luar | Berlari ke sisi dalam |
| Sambungan longgar | Harus tegak, paling banyak 7 derajat | Kembali ke tengah |
| Dudukan | Mendorong rumahnya lepas | Menginjak sisi yang mengangkat kaitnya, pada saat yang sama |

Meleset sedikit = tergesek dan melambat. Meleset banyak = rumahnya tersangkut, mereka jatuh ke semak, lalu mulai lagi dari dudukan terakhir.

## Urutan

- [x] Jalur, aturan, dan uji hitungan (`Rdt.Talang.*`)
- [x] Model tebing, talang, portal celah, dudukan, tiang
- [x] Aktor, gerak Damar, kamera, dan malamnya
- [x] Adegan loteng dan jari, dialog, petunjuk, kartu tutorial, menu
- [x] Pemain otomatis `talang`, `talang_landai`, `talang_lamun`, `talang_sendiri`, `talang_loteng`, `talang_iseng`, `talang_adegan`, lalu foto dari kedua layar
- [x] Suara, bibir, terjemahan Inggris
- [x] Catatan

## Berbeda dari rancangan

- Kirana tidak membuka tirai lebih dulu. Ia naik ke undakan dan langsung mengintip lewat jendela bundar.
- Yang masuk jendela empat jari Damar yang mencengkeram ambang, bukan satu jari. Satu jari terlihat aneh di layar.

## Yang mudah luput

- Salah satu pemain diam: tidak boleh bisa lolos sendirian, tetapi juga tidak boleh jatuh tanpa henti di ruas pertama.
- Kirana terseret ke lubang lantai waktu rumahnya miring: lubangnya ditutup kardus sebelum berangkat.
- Permainan diulang di tengah luncuran: kembali ke dudukan terakhir, bukan ke halaman.
- Bab 1 tidak boleh berubah: uji `tangga`, `kincir`, dan `selesai` tetap lulus.
