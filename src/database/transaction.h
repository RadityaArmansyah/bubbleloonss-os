#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <iostream>
using namespace std;

struct Transaction {
    int id;
    string date;
    string type;
    string category;
    long long amount;
    string note;

};

void printTransaction(const Transaction& t);

#endif