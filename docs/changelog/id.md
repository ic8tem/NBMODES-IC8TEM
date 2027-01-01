# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · **Bahasa Indonesia** · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Yang baru di 1.19.0

### Dekode

- **MSK144:** dekoder MSHV kini bekerja juga di MSK144, berdampingan dengan milik WSJT-X. Juga baru: bantuan dari kedua tanda panggil yang sudah diketahui (tanda «a2»), pencarian sinyal lemah di bawah sinyal kuat, dan koreksi kesalahan yang lebih dalam. Semuanya menambah apa yang sudah didekode sebelumnya.
- **FSK441:** baris «(N)» yang lengkap dengan kedua tanda panggil yang benar memajukan QSO. Baris tanpa isi yang dikenali berwarna abu-abu. **Belum terbaca: N** menyimpan 20 ping terakhir yang tidak terbaca: satu klik mencobanya lagi.
- **FT8, lebih banyak sinyal lemah:** lebih banyak pass di fase akhir, yang lebih berat hanya di PC cepat. Sinyal di batas berwarna abu-abu dengan «?»: tidak memulai jawaban otomatis dan tidak dikirim ke PSK Reporter.
- **FT8, dB seperti WSJT-X:** laporan yang dikirim ke stasiun kuat lebih tinggi daripada sebelumnya.
- **FT4:** satu pass tambahan untuk sinyal lemah, dan kerja PC lebih ringan. Mesin peka selalu aktif dan tidak ada yang perlu dipilih.
- **QO-100 dan satelit:** dengan **Pemulihan drift** aktif, sinyal FT8 yang frekuensinya bergeser dipulihkan mulai 144 MHz ke atas. Mati secara default, hanya untuk PC cepat.
- **Q65:** Anda bisa melihat berapa periode yang dirata-ratakan. Di EME, peringatan muncul 10, 3, dan 1 menit sebelum jendela Bulan bersama berakhir.
- **Seberapa pasti sebuah baris:** arahkan mouse ke baris FT8 atau FT4 dan keterangannya berbunyi «pasti», «baik», atau «di batas».

### Keamanan pancaran

- **Penjaga PTT** (Windows): program kecil terpisah melepas PTT jika NBMODES macet atau ditutup paksa.
- **TX tanpa operator:** berhenti setelah jumlah menit yang Anda pilih. Mati secara default, di Pengaturan › Umum.
- **Dekoder yang tidak mau mulai lagi:** NBMODES tetap terbuka, menghentikan TX, dan mencoba lagi setelah 5, 15, dan 60 detik. Di MSK144 Anda bisa terus memancar.
- **Multi Answer** selalu mati saat NBMODES dimulai.
- **Menutup saat QSO berlangsung:** Anda bisa memilih **Tutup di akhir QSO**.
- **Hound:** lama memanggil dalam menit diatur di Pengaturan.

### Jendela

- **Menu selalu terlihat** (IK0NHT, Pierluigi): kotak yang dulu menyembunyikannya sudah dihapus.
- **Stasiun yang sudah dikontak dicoret di setiap pesan** (IZ8EDJ, Oreste), tidak hanya di CQ dan 73.
- **Peringatan «memanggil Anda»** (IZ0BTV, Simone): dengan «CQ: Tidak ada» peringatan tetap di layar selama ada yang memanggil Anda. Jika ada beberapa peringatan, semuanya muncul bergantian.
- **Dua tema berkontras tinggi**, hitam dan putih, serta tema gelap yang lebih mudah dibaca.
- **Ctrl dan roda mouse** mengubah ukuran dekode. Arsir baris selang-seling ada di menu Tampilan.
- **Dual listening** (IK0NHT): «[S]» menandai baris yang hanya didengar oleh SDR. Dengar lebar kini juga mencakup 160 dan 80 meter.

### Log, jaringan, dan file

- **eQSL, QRZ, dan Club Log:** tanpa jaringan, QSO menunggu lalu terkirim sendiri. **Belum terkirim**, di jendela Log, menunjukkan mana yang kurang dan alasannya. Setelah koreksi, NBMODES bertanya apakah QSO perlu dikirim lagi.
- **Kata sandi eQSL** di keychain sistem, tidak lagi sebagai teks biasa. Jika Anda kembali ke versi lama, Anda harus mengetiknya lagi.
- **Negara bagian AS per band:** tabel negara bagian yang sudah dikontak dan dikonfirmasi, di menu jendela Log.
- **JTAlert dan GridTracker** juga menerima baris yang disembunyikan oleh filter. Program lain tidak bisa lagi menutup NBMODES.
- **KiwiSDR:** apa yang didengarnya tidak lagi dikirim ke PSK Reporter atau LiveCQ.
- **File WAV tersimpan:** paling banyak 5 GB, atau ukuran yang Anda pilih. Untuk pertama kali, peringatan muncul tiga hari sebelum ada yang dihapus.
- **10 menit terakhir audio** untuk didekode lagi. Mati secara default.
- **Pengaturan rusak:** NBMODES sendiri mengembalikan salinan dari hari sebelumnya dan memberi tahu Anda.
- **Konfigurasi WSJT-X** dapat diimpor sebagai profil lengkap.

### Lebih ringan

- Mesin MSHV memesan memori 71-78 MB lebih sedikit, dan log jauh lebih jarang ditulis ke disk.

Fitur-fitur ini sudah diuji di PC, belum di udara. Jika Anda memakainya, beri tahu kami bagaimana hasilnya.

---

## Yang baru di 1.18.0

### QSO dan dekode

- **Multi Answer, TX yang tetap mati** (IZ0BTV, Simone): NBMODES kini kembali ke CQ dengan sendirinya, juga saat stasiun lawan tidak mendengar RR73 Anda dan mengulang laporannya. Log mencatat mengapa TX mati. RR73 langsung dikirim lagi, juga saat «CQ:» mati.
- **Multi Answer dengan beberapa slot** (IW0QOX, Andrea): stasiun yang sudah menutup QSO menerima 73, bukan RR73 lagi.
- **Lokator meragukan:** di FT8 dan FT4 tanda «⚠» menunjukkan lokator yang jauh dari negara tanda panggilnya. Barisnya tetap ada, tetapi tidak dihitung sebagai grid baru.
- **Tanda panggil dan lokator tanpa CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» tidak lagi ditampilkan sebagai Jepang; negaranya mengikuti tanda panggil.
- **Klik ganda pada 73 dari tanda panggil gabungan** (IZ7NLJ): pada baris seperti «IU5SEY/7 \<E21EIC\> 73» kini E21EIC yang dipanggil. Sebelumnya DX lama tetap tersimpan dan dialah yang menerima 73.
- **MSK144:** satu percobaan tambahan pada ping yang fase sinyalnya bergeser. Ini menambah dekoder sebelumnya tanpa mengubahnya.
- **FSK441, dekoder kedua (N):** kini bawaan nyala, dan dinyalakan satu kali bagi yang memperbarui. Jika Anda mematikannya, ia tetap mati.
- **FT8, laporan salah berkurang:** laporan yang terbawa dekoder dari periode sebelumnya sudah hilang.
- **Peringatan Hound:** sebuah pesan memberi tahu jika Hound atau SuperHound aktif di frekuensi panggil FT8 yang biasa.

### Jendela

- **Jendela yang lebih luwes:** ukuran yang sama selalu memberi tampilan yang sama, dan tombol mengecil alih-alih keluar dari tepi.
- **Perintah yang sama di setiap tampilan.** Perintah untuk satu mode hanya muncul di mode itu.
- **Penghitung QSO dan grid** untuk mode yang sedang dipakai.
- **Jendela Log diurutkan menurut tanggal dan jam** (IC8FAX).
- **Warna di setiap baris** (IK3BNO, Emiliano): bawaan nyala, dan dinyalakan satu kali bagi yang memperbarui.
- **Waterfall dengan skala di atas** (IC8AIK, Mario): sesuai pilihan Anda, di tombol baris dan waktu pada Wide Graph.
- **Tema gelap:** hijau untuk «sudah dikontak» lebih tua dan teksnya terbaca.
- **Tanda panggil lebih kecil di antara \< \>** (IZ7NLJ): pilihan di menu Tampilan, mati secara default. Baris panjang memakan lebih sedikit tempat dan negaranya lebih mudah dibaca.
- **Daftar frekuensi** (IZ7NLJ): di Pengaturan › Umum Anda memilih fon dan perataannya. Halaman Frekuensi punya tiga tab dalam serta filter Band dan Mode, dan terbaca bahkan di 1024x768.
- **Tampilan JTDX** (IZ7NLJ): batang di antara kedua jendela dekode bisa digeser lebih jauh ke kanan.

### Radio dan SDR

- **Klik pada mode** (IK0NHT, Pierluigi): mengembalikan radio ke mode data jika program lain meninggalkannya di LSB atau CW.
- **IC-7610 sebagai SDR** (IK0XBX): satu pilihan saja, «IC-7610 (otomatis)», menemukan sendiri cara yang tepat.
- **KiwiSDR dan SDR jaringan:** tempelkan alamat halaman webnya; penerima terakhir dan favorit disimpan.
- **MAP65 dan QMAP dengan lebih banyak penerima:** RTL-SDR, Airspy, HackRF, SoapySDR, dan HPSDR, juga dengan dua antena. Linrad bekerja seperti sebelumnya. Keduanya mengikuti radio, juga saat SDR tersambung ke keluaran IF radio.
- **Pita lebar dalam tab** (IK0NHT): HF dan 50 MHz, VHF dengan transverter, MAP65 dan QMAP, masing-masing dengan kanalnya sendiri.
- **MSKMAP, eksperimental:** program terpisah yang mendekode MSK144 di seluruh lebar SDR. Klik ganda sebuah stasiun dan NBMODES pindah ke sana dengan tanda panggil sudah terisi; TX Anda sendiri yang menyalakan.
- **Profil** (DK5EW): tanda panggil dan lokator sudah terisi, dan sebuah tombol membuat profil untuk radio lain. **Ubah menjadi profil untuk satu radio…** memberi radio dan audio sendiri kepada profil yang tadinya hanya mengganti tanda panggil.

### Jaringan dan log

- **LiveCQ oleh N6NU:** Anda bisa mengirim dekode Anda dan membaca dekode orang lain. Mati secara default.
- **DX cluster** (IC8FAX): pilihan fon, pengaturan di jendela yang sama, spot otomatis untuk setiap QSO (mati secara default).
- **LoTW** (DD0VF, Steffen): tanggal akhir sesuai pilihan Anda, dan opsinya juga bisa dibuka dari Filter.
- **QRZ dan Club Log** (IU8MHG, Gianni): spasi yang ikut tersalin bersama kunci dihapus, dan kunci bisa diketik lagi dari menu.
- **Impor QSO dari Log4OM dan CQRLOG:** frekuensi, hari, dan jamnya benar. Jika Anda sudah pernah mengimpor dari CQRLOG atau log SQLite lain, hapus QSO itu sebelum mengimpor lagi, atau semuanya akan muncul dua kali.
- **Negara bagian AS lebih akurat:** jika satu grid mencakup beberapa negara bagian, lokator CALL3 yang dipakai, dan negara bagiannya juga masuk ke log. **Lengkapi negara bagian AS yang kosong…**, di menu jendela Log, melengkapi QSO lama: jumlahnya ditampilkan dan Anda ditanya lebih dulu.
- **File WAV tersimpan** juga untuk **1 hari** saja: File › Simpan › Simpan file WAV.

### Lebih ringan

- Penyimpanan CALL3.TXT setiap jam turun dari sekitar 3,5 menjadi 0,3 detik. Panel perintah tidak lagi diukur ulang setiap kali TX mulai dan berakhir. Di luar FT8 dan FT4, sekitar 50 MB dibebaskan.

Fitur-fitur ini sudah diuji di PC, belum di udara. Jika Anda memakainya, beri tahu kami bagaimana hasilnya.
