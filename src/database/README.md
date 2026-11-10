Modul Database Bubbleloons OS

Modul ini adalah tempat menyimpan semua catatan keuangan (pemasukan dan pengeluaran) di Bubbleloons OS. Datanya disimpan memakai SQLite, yaitu database yang isinya cuma satu file (bubbleloons.db). Tidak perlu server, tidak perlu setting rumit.

Cara berpikirnya sederhana:

SQLite = lemari arsip tempat data disimpan.
Modul ini = petugas yang membuka lemari itu. Kalian tinggal minta, misalnya "simpan transaksi ini" atau "berapa saldo sekarang?", dan petugas yang mengerjakannya.

Jadi kalian tidak perlu menulis kode SQL sendiri. Cukup panggil fungsi-fungsi di bawah.

Isi folder
File	Fungsinya
transaction.h / transaction.cpp	Bentuk data satu transaksi dan cara menampilkannya
database.h	Daftar fungsi yang boleh kalian pakai (baca file ini dulu)
database.cpp	Isi dari fungsi-fungsi itu (pakai SQLite)
main.cpp	Program contoh/tes saja. Jangan ikut dipakai saat menyatukan kode
Cara mengetes modul ini

Buka terminal Ubuntu, lalu:

bash
sudo apt install libsqlite3-dev sqlite3
cd ~/bubbleloonss-os/src/database
g++ main.cpp transaction.cpp database.cpp -o bubbleloons_db -lsqlite3
./bubbleloons_db

Kalau berhasil, muncul tiga transaksi contoh, saldo Rp477000, dan ringkasan pengeluaran per kategori.

Setiap program dijalankan, data contoh bertambah lagi karena disimpan di file bubbleloons.db. Kalau mau mulai dari kosong: rm -f bubbleloons.db

Data yang dipakai
Transaction (satu catatan transaksi)
Kolom	Isi	Contoh
id	Nomor urut, diisi otomatis oleh database. Saat membuat transaksi baru, isi 0 saja	0
date	Tanggal, format TTTT-BB-HH	"2026-11-10"
type	Hanya "masuk" (pemasukan) atau "keluar" (pengeluaran), huruf kecil semua	"keluar"
category	Nama kategori	"makan"
amount	Nominal rupiah, bilangan bulat tanpa titik	15000
note	Catatan tambahan, boleh kosong ""	"nasi goreng"
CategoryTotal (ringkasan satu kategori)
Kolom	Isi	Contoh
category	Nama kategori	"makan"
total	Total pengeluaran kategori itu	30000
Daftar fungsi
Fungsi	Gunanya	Hasil
openDatabase("bubbleloons.db")	Membuka database (kalau belum ada, otomatis dibuat). Panggil sekali di awal program	true kalau berhasil, false kalau gagal
closeDatabase()	Menutup database. Panggil sekali di akhir program	tidak ada
addTransaction(t)	Menyimpan satu transaksi baru	true kalau berhasil, false kalau gagal
getAllTransactions()	Mengambil semua transaksi, urut dari yang paling lama	daftar (vector) berisi Transaction
getBalance()	Menghitung saldo = total pemasukan dikurangi total pengeluaran	angka long long
getTotalByCategory()	Total pengeluaran per kategori, dari yang terbesar	daftar (vector) berisi CategoryTotal

Belum tersedia: hapus dan ubah transaksi.

Siapa butuh fungsi yang mana
Branch	Fungsi yang kemungkinan dipakai
Bubble widget (input pengeluaran)	addTransaction
Balance tracker (saldo di top bar)	getBalance, getAllTransactions
Notification (pengingat malam)	getBalance, getTotalByCategory
Contoh pemakaian paling kecil
cpp
#include "../database/database.h"
#include <iostream>
using namespace std;

int main() {
    // 1. Buka database di awal
    if (!openDatabase("bubbleloons.db")) {
        return 1;
    }

    // 2. Simpan satu pengeluaran
    // urutan isi: id, date, type, category, amount, note
    Transaction t = {0, "2026-11-10", "keluar", "makan", 15000, "nasi goreng"};
    addTransaction(t);

    // 3. Lihat saldo
    cout << "Saldo: Rp" << getBalance() << endl;

    // 4. Tutup database di akhir
    closeDatabase();
    return 0;
}
Cara menyatukan ke kode kalian

Anggap kode kalian ada di folder lain, misalnya src/bubble_widget/. Ada 3 langkah:

Langkah 1: Panggil database.h dari kode kalian

Di file .cpp kalian, tambahkan baris ini di bagian atas (sesuaikan jalur foldernya):

cpp
#include "../database/database.h"

Setelah itu semua fungsi di tabel di atas bisa langsung dipakai.

Langkah 2: Ikutkan dua file .cpp milik modul database saat compile

Yang diikutkan: database.cpp dan transaction.cpp. Jangan ikutkan main.cpp dari folder database, karena satu program hanya boleh punya satu main.

Contoh compile dari dalam src/bubble_widget/:

bash
g++ main.cpp ../database/database.cpp ../database/transaction.cpp -o bubble_app -lsqlite3

Penjelasan: main.cpp di depan itu milik kalian sendiri, bukan punya folder database. Bagian -lsqlite3 di akhir wajib ada supaya SQLite ikut tersambung.

Langkah 3: Buka dan tutup database dengan benar
Panggil openDatabase("bubbleloons.db") satu kali di awal program kalian.
Panggil closeDatabase() satu kali di akhir program kalian.
Di antara keduanya, bebas panggil addTransaction, getBalance, dan fungsi lainnya.
Kalau kalian memakai CMake (misalnya untuk Qt)

Contoh bagian CMakeLists.txt:

cmake
find_package(SQLite3 REQUIRED)

add_executable(bubble_app
    main.cpp
    ../database/database.cpp
    ../database/transaction.cpp
)

target_link_libraries(bubble_app SQLite3::SQLite3)

Kalau proyek Qt kalian sudah punya target_link_libraries, cukup tambahkan SQLite3::SQLite3 ke daftar yang sudah ada dan masukkan dua file .cpp tadi ke daftar sumber.

Aturan penting
type harus persis "masuk" atau "keluar" (huruf kecil). Kalau salah tulis (misalnya "Masuk" atau "pengeluaran"), saldo akan salah hitung.
Format tanggal selalu "TTTT-BB-HH", contoh "2026-11-10".
Nominal ditulis bilangan bulat tanpa titik atau koma: 15000, bukan 15.000.
Semua modul memakai file database yang sama supaya datanya nyambung. Pakai nama file yang sama di semua tempat: "bubbleloons.db".
File database dibuat di folder tempat program dijalankan. Kalau program dijalankan dari folder yang berbeda, filenya jadi dua dan datanya terpisah.
Jangan commit file bubbleloons.db dan file hasil compile ke GitHub (sudah ada di .gitignore).
Kalau ada error
Pesan error	Penyebab dan solusi
sqlite3.h: No such file or directory	Library belum terpasang. Jalankan sudo apt install libsqlite3-dev
undefined reference to sqlite3_...	Lupa menulis -lsqlite3 di akhir perintah compile
undefined reference to openDatabase (atau fungsi lain di modul ini)	database.cpp dan transaction.cpp belum ikut di perintah compile
multiple definition of main	main.cpp milik folder database ikut ke-compile. Keluarkan dari perintah
database.h: No such file or directory	Jalur di #include salah. Cek posisi folder kalian terhadap src/database
No such file or directory saat compile	Terminal belum berada di folder yang benar. Cek dengan pwd dan ls
Saldo atau total terlihat dobel	Data tes menumpuk. Hapus dengan rm -f bubbleloons.db, lalu jalankan ulang