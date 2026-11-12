#include "database.h"
#include "transaction.h"
#include <iostream>
using namespace std;

int main() {
    // 1. Buka database (file bubbleloons.db akan dibuat otomatis)
    if (!openDatabase(getDatabasePath())) {
        cout << "Program berhenti karena database gagal dibuka." << endl;
        return 1;
    }

    // 2. Siapkan 3 transaksi contoh
    // Urutan isi: id, date, type, category, amount, note
    // id diisi 0 saja karena nanti diisi otomatis oleh database
    Transaction t1 = {0, "2026-11-08", "masuk", "uang saku", 500000, "kiriman bulanan"};
    Transaction t2 = {0, "2026-11-08", "keluar", "makan", 15000, "nasi goreng"};
    Transaction t3 = {0, "2026-11-08", "keluar", "transport", 8000, "ojek ke kampus"};

    // 3. Simpan ke database
    addTransaction(t1);
    addTransaction(t2);
    addTransaction(t3);

    // 4. Ambil semua transaksi lalu tampilkan satu per satu
    cout << "=== Daftar Transaksi ===" << endl;
    vector<Transaction> daftar = getAllTransactions();
    for (int i = 0; i < daftar.size(); i++) {
        printTransaction(daftar[i]);
    }

    // 5. Tampilkan saldo
    cout << "========================" << endl;
    cout << "Saldo: Rp" << getBalance() << endl;

    // Tampilkan total pengeluaran per kategori
    cout << "=== Pengeluaran per Kategori ===" << endl;
    vector<CategoryTotal> ringkasan = getTotalByCategory();
    for (int i = 0; i < ringkasan.size(); i++) {
        cout << ringkasan[i].category << ": Rp" << ringkasan[i].total << endl;
    }
    
    // 6. Tutup database
    closeDatabase();
    return 0;
}