 #include "database.h"
#include <sqlite3.h>
#include <iostream>
#include <cstdlib>
using namespace std;

// "kabel pengubung ke database, nullptr artinya balum terhubung"
static sqlite3* db = nullptr;

bool openDatabase(const string& fileName) {
    // buka file datababse (kalau belum ada, otomatis dibuat)
    int hasil = sqlite3_open(fileName.c_str(), &db);
    if (hasil != SQLITE_OK) {
        cout << "Gagal membuka database: " << sqlite3_errmsg(db) << endl;
        return false;
    }

sqlite3_busy_timeout(db, 3000);   //kalau database sedang digunakan, tunggu sampai 3 detik    
    
// Perintah SQL untuk membuat tabel transaksi jika belum ada
    const char* sql =
        "CREATE TABLE IF NOT EXISTS transactions ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "type TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "amount INTEGER NOT NULL,"
        "note TEXT"
        ");";
        
    char* pesanError = nullptr;
    hasil = sqlite3_exec(db, sql, nullptr,  nullptr, &pesanError);
    if (hasil != SQLITE_OK) {
        cout << "Gagal membuat tabel: " << pesanError << endl;
        sqlite3_free(pesanError);
        return false;
    } 
        
    return true;
}

void closeDatabase() {
    if (db != nullptr) {
        sqlite3_close(db);
        db = nullptr;
    }
}

bool addTransaction(const Transaction& t) {
        // Aturan: nominal harus positif
    if (t.amount <= 0) {
        cout << "Gagal: nominal harus lebih dari 0." << endl;
        return false;
    }

    // Aturan: pengeluaran tidak boleh melebihi saldo (saldo tidak boleh minus)
    if (t.type == "keluar" && t.amount > getBalance()) {
        cout << "Gagal: saldo tidak cukup untuk pengeluaran ini." << endl;
        return false;
    }
    
    // 1. Siapkan perintah SQL. Tanda ? adalah "tempat kosong" yang diisi nanti
    const char* sql =
        "INSERT INTO transactions (date, type, category, amount, note) "
        "VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt* perintah = nullptr;
    int hasil = sqlite3_prepare_v2(db, sql, -1, &perintah, nullptr);
    if (hasil != SQLITE_OK) {
        cout << "Gagal menyiapkan perintah: " << sqlite3_errmsg(db) << endl;
        return false;
    }

    // 2. Isi tanda ? sesuai urutan (nomor 1 sampai 5)
    sqlite3_bind_text(perintah, 1, t.date.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(perintah, 2, t.type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(perintah, 3, t.category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(perintah, 4, t.amount);
    sqlite3_bind_text(perintah, 5, t.note.c_str(), -1, SQLITE_TRANSIENT);

    // 3. Jalankan perintah
    hasil = sqlite3_step(perintah);

    // 4. Bersihkan perintah yang sudah dipakai
    sqlite3_finalize(perintah);

    if (hasil != SQLITE_DONE) {
        cout << "Gagal menyimpan transaksi: " << sqlite3_errmsg(db) << endl;
        return false;
    }
    return true;
}

vector<Transaction> getAllTransactions() {
    vector<Transaction> daftar;  // wadah kosong untuk menampung hasil

    const char* sql =
        "SELECT id, date, type, category, amount, note "
        "FROM transactions ORDER BY id;";

    sqlite3_stmt* perintah = nullptr;
    int hasil = sqlite3_prepare_v2(db, sql, -1, &perintah, nullptr);
    if (hasil != SQLITE_OK) {
        cout << "Gagal menyiapkan perintah: " << sqlite3_errmsg(db) << endl;
        return daftar;
    }

    // Setiap kali step mengembalikan SQLITE_ROW, artinya ada satu baris data
    while (sqlite3_step(perintah) == SQLITE_ROW) {
        Transaction t;
        t.id = sqlite3_column_int(perintah, 0);
        t.date = (const char*)sqlite3_column_text(perintah, 1);
        t.type = (const char*)sqlite3_column_text(perintah, 2);
        t.category = (const char*)sqlite3_column_text(perintah, 3);
        t.amount = sqlite3_column_int64(perintah, 4);

        // Kolom catatan boleh kosong, jadi dicek dulu
        const char* catatan = (const char*)sqlite3_column_text(perintah, 5);
        if (catatan != nullptr) {
            t.note = catatan;
        } else {
            t.note = "";
        }

        daftar.push_back(t);  // masukkan ke daftar
    }

    sqlite3_finalize(perintah);
    return daftar;
}

long long getBalance() {
    // Pemasukan dijumlahkan (+), pengeluaran dikurangkan (-)
    const char* sql =
        "SELECT COALESCE(SUM(CASE WHEN type = 'masuk' "
        "THEN amount ELSE -amount END), 0) FROM transactions;";

    sqlite3_stmt* perintah = nullptr;
    int hasil = sqlite3_prepare_v2(db, sql, -1, &perintah, nullptr);
    if (hasil != SQLITE_OK) {
        cout << "Gagal menyiapkan perintah: " << sqlite3_errmsg(db) << endl;
        return 0;
    }

    long long saldo = 0;
    if (sqlite3_step(perintah) == SQLITE_ROW) {
        saldo = sqlite3_column_int64(perintah, 0);
    }

    sqlite3_finalize(perintah);
    return saldo;
}

vector<CategoryTotal> getTotalByCategory() {
    vector<CategoryTotal> hasilAkhir;  // wadah kosong untuk menampung hasil

    // Hanya pengeluaran ("keluar"), dikelompokkan per kategori
    const char* sql =
        "SELECT category, SUM(amount) FROM transactions "
        "WHERE type = 'keluar' "
        "GROUP BY category "
        "ORDER BY SUM(amount) DESC;";

    sqlite3_stmt* perintah = nullptr;
    int hasil = sqlite3_prepare_v2(db, sql, -1, &perintah, nullptr);
    if (hasil != SQLITE_OK) {
        cout << "Gagal menyiapkan perintah: " << sqlite3_errmsg(db) << endl;
        return hasilAkhir;
    }

    // Tiap baris hasil = satu kategori beserta totalnya
    while (sqlite3_step(perintah) == SQLITE_ROW) {
        CategoryTotal c;
        c.category = (const char*)sqlite3_column_text(perintah, 0);
        c.total = sqlite3_column_int64(perintah, 1);
        hasilAkhir.push_back(c);
    }

    sqlite3_finalize(perintah);
    return hasilAkhir;
}


bool deleteTransactionsByMonth(const string& yearMonth) {
    if (db == nullptr || yearMonth.size() < 7) return false;
    string year = yearMonth.substr(0, 4);   // contoh: "2026"
    string month = yearMonth.substr(5, 2);  // contoh: "11"

    static const char* monthAbbr[] = {
        "", "Jan", "Feb", "Mar", "Apr", "Mei", "Jun",
        "Jul", "Agu", "Sep", "Okt", "Nov", "Des"
    };
    static const char* monthEn[] = {
        "", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    int mIdx = atoi(month.c_str());
    string abbrId = (mIdx >= 1 && mIdx <= 12) ? monthAbbr[mIdx] : "";
    string abbrEn = (mIdx >= 1 && mIdx <= 12) ? monthEn[mIdx] : "";

    vector<Transaction> all = getAllTransactions();
    const char* delSql = "DELETE FROM transactions WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, delSql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    for (const auto& t : all) {
        bool matchYear = (t.date.find(year) != string::npos);
        bool matchMonth = (t.date.find(year + "-" + month) != string::npos) ||
                          (t.date.find("-" + month + "-") != string::npos) ||
                          (t.date.find("/" + month + "/") != string::npos) ||
                          (!abbrId.empty() && t.date.find(abbrId) != string::npos) ||
                          (!abbrEn.empty() && t.date.find(abbrEn) != string::npos);
        if (matchYear && matchMonth) {
            sqlite3_bind_int(stmt, 1, t.id);
            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
    }

    sqlite3_finalize(stmt);
    return true;
}


bool deleteTransactionById(int id) {
    if (!db) return false;
    const char* sql = "DELETE FROM transactions WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, id);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool updateTransactionById(int id, const string& type, const string& category, long long amount, const string& note) {
    if (!db) return false;
    const char* sql = "UPDATE transactions SET type = ?, category = ?, amount = ?, note = ? WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 3, amount);
    sqlite3_bind_text(stmt, 4, note.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, id);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

string getDatabasePath() {
    const char* home = getenv("HOME");
    if (home == nullptr) {
        return "bubbleloons.db"; // cadangan kalau folder home tidak ditemukan
    }
    return string(home) + "/bubbleloons.db";
    }
