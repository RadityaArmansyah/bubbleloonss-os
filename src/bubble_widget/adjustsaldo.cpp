#include "adjustsaldo.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

AdjustSaldo::AdjustSaldo(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    QLabel *title = new QLabel("Tambah Saldo");
    title->setObjectName("adjTitle");

    QLabel *subtitle = new QLabel(
        "Tambahkan saldo secara manual. Ini tidak dihitung sebagai "
        "pemasukan."
    );
    subtitle->setObjectName("adjSubtitle");
    subtitle->setWordWrap(true);

    QLabel *amountLabel = new QLabel("Nominal (Rp)");
    amountLabel->setObjectName("adjFieldLabel");

    amountInput = new QLineEdit();
    amountInput->setObjectName("adjInput");
    amountInput->setPlaceholderText("Contoh: 50000");
    amountInput->setFixedHeight(40);


    QLabel *reasonLabel = new QLabel("Alasan");
    reasonLabel->setObjectName("adjFieldLabel");

    reasonInput = new QLineEdit();
    reasonInput->setObjectName("adjInput");
    reasonInput->setPlaceholderText("Contoh: uang saku dari orang tua");
    reasonInput->setMaxLength(100);
    reasonInput->setFixedHeight(40);

    errorLabel = new QLabel();
    errorLabel->setObjectName("adjError");
    errorLabel->setWordWrap(true);
    errorLabel->setMinimumHeight(34);
    errorLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QPushButton *cancelButton = new QPushButton("Batal");
    cancelButton->setObjectName("adjCancel");
    cancelButton->setFixedHeight(42);
    cancelButton->setCursor(Qt::PointingHandCursor);

    QPushButton *saveButton = new QPushButton("Simpan");
    saveButton->setObjectName("adjSave");
    saveButton->setFixedHeight(42);
    saveButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(8);
    buttonRow->addWidget(cancelButton);
    buttonRow->addWidget(saveButton);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(10);
    layout->addWidget(amountLabel);
    layout->addWidget(amountInput);
    layout->addWidget(reasonLabel);
    layout->addWidget(reasonInput);
    layout->addWidget(errorLabel);
    layout->addLayout(buttonRow);
    layout->addStretch(1);

  
    setStyleSheet(R"(
        QLabel#adjTitle {
            color: #EAF2FF;
            font-size: 20px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#adjSubtitle {
            color: rgba(234, 242, 255, 160);
            font-size: 12px;
            background: transparent;
        }

        QLabel#adjFieldLabel {
            color: rgba(234, 242, 255, 200);
            font-size: 12px;
            background: transparent;
        }

        QLabel#adjError {
            color: #FF8A8A;
            font-size: 12px;
            background: transparent;
        }

        QLineEdit#adjInput {
            background-color: rgba(255, 255, 255, 22);
            color: #EAF2FF;
            border: 1px solid rgba(255, 255, 255, 50);
            border-radius: 14px;
            padding: 0px 14px;
            font-size: 14px;
        }

        QLineEdit#adjInput:focus {
            border: 1px solid rgba(70, 150, 235, 230);
        }

        QPushButton#adjCancel {
            background-color: rgba(255, 255, 255, 22);
            color: #EAF2FF;
            border: 1px solid rgba(255, 255, 255, 50);
            border-radius: 16px;
            font-size: 13px;
            font-weight: bold;
        }

        QPushButton#adjCancel:hover {
            background-color: rgba(255, 255, 255, 38);
        }

        QPushButton#adjSave {
            background-color: rgba(40, 120, 208, 230);
            color: white;
            border: none;
            border-radius: 16px;
            font-size: 13px;
            font-weight: bold;
        }

        QPushButton#adjSave:hover {
            background-color: rgba(70, 150, 235, 240);
        }
    )");

    connect(
        saveButton,
        &QPushButton::clicked,
        this,
        &AdjustSaldo::onSaveClicked
    );

    connect(
        amountInput,
        &QLineEdit::returnPressed,
        reasonInput,
        QOverload<>::of(&QWidget::setFocus)
    );

    connect(
        reasonInput,
        &QLineEdit::returnPressed,
        this,
        &AdjustSaldo::onSaveClicked
    );

    connect(
        cancelButton,
        &QPushButton::clicked,
        this,
        [this]() {
            clearInput();
            emit cancelled();
        }
    );
}

void AdjustSaldo::showError(const QString &message)
{
    errorLabel->setText(message);
}

void AdjustSaldo::clearInput()
{
    amountInput->clear();
    reasonInput->clear();
    errorLabel->clear();
}

void AdjustSaldo::onSaveClicked()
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

    // 6. Alasan wajib diisi.
    const QString reason = reasonInput->text().trimmed();

    if (reason.isEmpty()) {
        showError("Alasan wajib diisi.");
        return;
    }

    // Semua valid: umumkan ke bagian lain untuk disimpan.
    emit adjustmentSubmitted(amount, reason);
}