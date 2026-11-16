#include "setupsaldo.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

SetupSaldo::SetupSaldo(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);


    QLabel *title = new QLabel("Selamat datang!");
    title->setObjectName("setupTitle");

    QLabel *subtitle = new QLabel(
        "Masukkan saldo awalmu untuk mulai mencatat keuangan."
    );
    subtitle->setObjectName("setupSubtitle");
    subtitle->setWordWrap(true);

    QLabel *fieldLabel = new QLabel("Saldo awal (Rp)");
    fieldLabel->setObjectName("setupFieldLabel");

    amountInput = new QLineEdit();
    amountInput->setObjectName("setupInput");
    amountInput->setPlaceholderText("Contoh: 500000");
    amountInput->setFixedHeight(42);

    errorLabel = new QLabel();
    errorLabel->setObjectName("setupError");
    errorLabel->setWordWrap(true);
    errorLabel->setMinimumHeight(34);
    errorLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QPushButton *saveButton = new QPushButton("Simpan Saldo Awal");
    saveButton->setObjectName("setupSave");
    saveButton->setFixedHeight(44);
    saveButton->setCursor(Qt::PointingHandCursor);

    layout->addStretch(1);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(14);
    layout->addWidget(fieldLabel);
    layout->addWidget(amountInput);
    layout->addWidget(errorLabel);
    layout->addWidget(saveButton);
    layout->addStretch(2);

    setStyleSheet(R"(
        QLabel#setupTitle {
            color: #EAF2FF;
            font-size: 22px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#setupSubtitle {
            color: rgba(234, 242, 255, 170);
            font-size: 13px;
            background: transparent;
        }

        QLabel#setupFieldLabel {
            color: rgba(234, 242, 255, 200);
            font-size: 12px;
            background: transparent;
        }

        QLabel#setupError {
            color: #FF8A8A;
            font-size: 12px;
            background: transparent;
        }

        QLineEdit#setupInput {
            background-color: rgba(255, 255, 255, 22);
            color: #EAF2FF;
            border: 1px solid rgba(255, 255, 255, 50);
            border-radius: 14px;
            padding: 0px 14px;
            font-size: 15px;
        }

        QLineEdit#setupInput:focus {
            border: 1px solid rgba(70, 150, 235, 230);
        }

        QPushButton#setupSave {
            background-color: rgba(40, 120, 208, 230);
            color: white;
            border: none;
            border-radius: 16px;
            font-size: 14px;
            font-weight: bold;
        }

        QPushButton#setupSave:hover {
            background-color: rgba(70, 150, 235, 240);
        }
    )");

    connect(
        saveButton,
        &QPushButton::clicked,
        this,
        &SetupSaldo::onSaveClicked
    );

    connect(
        amountInput,
        &QLineEdit::returnPressed,
        this,
        &SetupSaldo::onSaveClicked
    );
}

void SetupSaldo::showError(const QString &message)
{
    errorLabel->setText(message);
}

void SetupSaldo::clearInput()
{
    amountInput->clear();
    errorLabel->clear();
}

void SetupSaldo::onSaveClicked()
{
    errorLabel->clear();

    QString text = amountInput->text().trimmed();

    if (text.startsWith("Rp", Qt::CaseInsensitive)) {
        text = text.mid(2);
    }

    text.remove(' ');
    text.remove('.');

    // 1. Nominal wajib diisi.
    if (text.isEmpty()) {
        showError("Nominal wajib diisi.");
        return;
    }

    // 2. Tidak boleh negatif.
    if (text.startsWith('-')) {
        showError("Nominal harus angka positif.");
        return;
    }

    // 3. Hanya boleh angka.
    for (const QChar &ch : text) {
        if (!ch.isDigit()) {
            showError("Nominal hanya boleh berisi angka.");
            return;
        }
    }

    // 4. Ubah ke bilangan. Gagal berarti angkanya terlalu besar.
    bool ok = false;
    long long amount = text.toLongLong(&ok);

    if (!ok) {
        showError("Angka terlalu besar.");
        return;
    }

    // 5. Tidak boleh nol.
    if (amount == 0) {
        showError("Nominal tidak boleh nol.");
        return;
    }

    emit saldoSubmitted(amount);
}