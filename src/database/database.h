#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include "transaction.h"
using namespace std;

// Membuka file database (kalau belum ada, otomatis dibuat) dan menyiapkan tabelnya
bool openDatabase(const string& filename);

// Menutup database saat program selesai
void closeDatabase();

// Menyimpan satu transaksi baru ke database
bool deleteTransactionsByMonth(const std::string &yearMonth);
bool addTransaction(const Transaction& t);
bool deleteTransactionById(int id);
bool updateTransactionById(int id, const string& type, const string& category, long long amount, const string& note);


// Mengambil semua transaksi
vector<Transaction> getAllTransactions();

// Menghitung saldo = total pemasukan - total pengeluaran
long long getBalance();

// Satu baris ringkasan: nama kategori dan total pengeluarannya
struct CategoryTotal {
    string category;   // contoh: "makan"
    long long total;   // total pengeluaran kategori itu
};

// Mengambil total pengeluaran per kategori (urut dari yang terbesar)
vector<CategoryTotal> getTotalByCategory();

string getDatabasePath();

#endif