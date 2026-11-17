#ifndef ADJUSTSALDO_H
#define ADJUSTSALDO_H

#include <QWidget>
#include <QString>

class QLineEdit;
class QLabel;

// Layar tambah saldo: menambah saldo dengan alasan.
// Kelas ini hanya mengurus tampilan dan pengecekan input.
// Penyimpanan ke database dilakukan oleh yang memakainya.
class AdjustSaldo : public QWidget
{
    Q_OBJECT

public:
    explicit AdjustSaldo(QWidget *parent = nullptr);

    // Menampilkan pesan kesalahan di atas tombol.
    void showError(const QString &message);

    // Mengosongkan semua kolom dan pesan kesalahan.
    void clearInput();

signals:
    // Dikirim saat input valid dan tombol Simpan ditekan.
    // Saldo selalu ditambah, jadi tidak ada pilihan tambah/kurangi.
    void adjustmentSubmitted(long long amount, const QString &reason);

    // Dikirim saat pengguna menekan tombol Batal.
    void cancelled();

private slots:
    void onSaveClicked();

private:
    QLineEdit *amountInput;
    QLineEdit *reasonInput;
    QLabel *errorLabel;
};

#endif