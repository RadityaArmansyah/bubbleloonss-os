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
bool addTransaction(const Transaction& t);

// Mengambil semua transaksi
vector<Transaction> getAllTransactions();

// Menghitung saldo = total pemasukan - total pengeluaran
long long getBalance();

#endif