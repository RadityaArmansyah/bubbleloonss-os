#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <iostream>
using namespace std;

struct Transaction {
    int id;            // nomor urut transaksi (diisi otomatis oleh database nanti)
    string date;       // tanggal
    string type;       // jenis masuk atau keluar
    string category;   // kategori
    long long amount;  // nominal
    string note;       // catatan

};

void printTransaction(const Transaction& t);

#endif