#include "transaction.h"
#include <iostream>
using namespace std;

// Menampilkan satu transaksi dalam satu baris
void printTransaction(const Transaction& t) {
    cout << "[" << t.id << "] "
         << t.date << " | "
         << t.type << " | "
         << t.category << " | Rp"
         << t.amount << " | "
         << t.note << endl;

}