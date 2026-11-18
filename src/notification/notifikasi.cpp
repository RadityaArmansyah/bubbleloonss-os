#include "../database/database.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>

using namespace std;

int main() {
    // 1. Buka database (pastikan dijalankan dari direktori yang sama dengan modul lain)
    if (!openDatabase(getDatabasePath())) {
        cerr << "Gagal membuka database bubbleloons.db" << endl;
        return 1;
    }

    // 2. Ambil data saldo dan kategori pengeluaran terbesar
    long long saldo = getBalance();
    vector<CategoryTotal> kategoriList = getTotalByCategory();

    // 3. Susun isi pesan notifikasi
    string judul = "Pengingat Keuangan Harian - Bubbleloons OS";
    string pesan = "Jangan lupa catat transaksimu hari ini!\n";
    pesan += "Saldo saat ini: Rp" + to_string(saldo);

    if (!kategoriList.empty()) {
        // Data sudah terurut dari yang terbesar
        pesan += "\nPengeluaran terbesar: " + kategoriList[0].category +
                 " (Rp" + to_string(kategoriList[0].total) + ")";
    }

    // 4. Kirim notifikasi ke desktop Ubuntu menggunakan notify-send
    string perintahNotif = "notify-send -a \"Bubbleloons OS\" -u normal -i dialog-information -- \"" + judul + "\" \"" + pesan + "\"";
    int status = system(perintahNotif.c_str());

    if (status != 0) {
        cerr << "Peringatan: Gagal memicu notify-send." << endl;
    }

    // 5. Tutup database di akhir program
    closeDatabase();
    return 0;
}
