#include "../database/database.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <string>

using namespace std;

// Format angka ke format Rupiah (contoh: 477000 -> Rp477.000)
string formatRupiah(long long amount) {
    string str = to_string(amount);
    int len = str.length();
    int count = 0;
    string result = "";

    for (int i = len - 1; i >= 0; i--) {
        result = str[i] + result;
        count++;
        if (count % 3 == 0 && i != 0) {
            result = "." + result;
        }
    }
    return "Rp" + result;
}

int main() {
    // 1. Buka koneksi database
    if (!openDatabase("bubbleloons.db")) {
        cerr << "Gagal membuka database bubbleloons.db!" << endl;
        return 1;
    }

    long long lastBalance = -999999999;

    // 2. Pembacaan saldo otomatis setiap detik
    while (true) {
        long long currentBalance = getBalance();

        if (currentBalance != lastBalance) {
            cout << "💰 Sisa Saldo: " << formatRupiah(currentBalance) << endl;
            lastBalance = currentBalance;
        }

        this_thread::sleep_for(chrono::seconds(1));
    }

    // 3. Tutup koneksi database
    closeDatabase();
    return 0;
}