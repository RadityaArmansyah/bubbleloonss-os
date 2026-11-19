#include "transactionform.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>

TransactionForm::TransactionForm(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Judul form.
    QLabel *title = new QLabel("Catat Pengeluaran");
    title->setObjectName("formTitle");

    amountInput = new QLineEdit();
    amountInput->setObjectName("formInput");
    amountInput->setPlaceholderText("Nominal (Rp), contoh: 25000");
    amountInput->setFixedHeight(40);

    // Kolom keterangan.
    noteInput = new QLineEdit();
    noteInput->setObjectName("formInput");
    noteInput->setPlaceholderText("Keterangan, contoh: makan siang");
    noteInput->setMaxLength(100);
    noteInput->setFixedHeight(40);

    categoryBox = new QComboBox();
    categoryBox->setObjectName("formCombo");
    categoryBox->setFixedHeight(40);
    categoryBox->setCursor(Qt::PointingHandCursor);

    categoryBox->addItem("Pilih kategori");
    categoryBox->addItems({
        "Makanan",
        "Transportasi",
        "Belanja",
        "Hiburan",
        "Pendidikan",
        "Kesehatan",
        "Lainnya"
    });

    errorLabel = new QLabel();
    errorLabel->setObjectName("formError");
    errorLabel->setWordWrap(true);
    errorLabel->setMinimumHeight(34);
    errorLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QPushButton *cancelButton = new QPushButton("Batal");
    cancelButton->setObjectName("formCancel");
    cancelButton->setFixedHeight(42);
    cancelButton->setCursor(Qt::PointingHandCursor);

    QPushButton *saveButton = new QPushButton("Simpan");
    saveButton->setObjectName("formSave");
    saveButton->setFixedHeight(42);
    saveButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(8);
    buttonRow->addWidget(cancelButton);
    buttonRow->addWidget(saveButton);

    layout->addWidget(title);
    layout->addSpacing(6);
    layout->addWidget(amountInput);
    layout->addWidget(noteInput);
    layout->addWidget(categoryBox);
    layout->addWidget(errorLabel);
    layout->addLayout(buttonRow);
    layout->addStretch(1);

    setStyleSheet(R"(
        QLabel#formTitle {
            color: #F5DABF;
            font-size: 20px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#formError {
            color: #F28B82;
            font-size: 12px;
            background: transparent;
        }

        QLineEdit#formInput {
            background-color: rgba(9, 39, 37, 200);
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            border-radius: 14px;
            padding: 0px 14px;
            font-size: 14px;
        }

        QLineEdit#formInput:focus {
            border: 1px solid #881B26;
        }

        QComboBox#formCombo {
            background-color: rgba(9, 39, 37, 200);
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            border-radius: 14px;
            padding: 0px 14px;
            font-size: 14px;
        }

        QComboBox#formCombo::drop-down {
            border: none;
            width: 28px;
        }

        QComboBox#formCombo QAbstractItemView {
            background-color: #101A33;
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            selection-background-color: #6C151E;
            outline: 0;
        }

        QPushButton#formCancel {
            background-color: rgba(9, 39, 37, 200);
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            border-radius: 16px;
            font-size: 13px;
            font-weight: bold;
        }

        QPushButton#formCancel:hover {
            background-color: rgba(245, 218, 191, 35);
        }

        QPushButton#formSave {
            background-color: #6C151E;
            color: #F5DABF;
            border: none;
            border-radius: 16px;
            font-size: 13px;
            font-weight: bold;
        }

        QPushButton#formSave:hover {
            background-color: #881B26;
        }
    )");


    connect(
        saveButton,
        &QPushButton::clicked,
        this,
        &TransactionForm::onSaveClicked
    );

    connect(
        amountInput,
        &QLineEdit::returnPressed,
        noteInput,
        QOverload<>::of(&QWidget::setFocus)
    );

    connect(
        noteInput,
        &QLineEdit::returnPressed,
        this,
        &TransactionForm::onSaveClicked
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

void TransactionForm::showError(const QString &message)
{
    errorLabel->setText(message);
}

void TransactionForm::clearInput()
{
    amountInput->clear();
    noteInput->clear();
    errorLabel->clear();

    categoryBox->setCurrentIndex(0);
}

void TransactionForm::onSaveClicked()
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

    // 6. Keterangan wajib diisi.
    const QString note = noteInput->text().trimmed();

    if (note.isEmpty()) {
        showError("Keterangan wajib diisi.");
        return;
    }

    // 7. Kategori wajib dipilih (item pertama hanya petunjuk).
    if (categoryBox->currentIndex() <= 0) {
        showError("Kategori wajib dipilih.");
        return;
    }

    // Semua valid: umumkan ke bagian lain untuk disimpan.
    emit transactionSubmitted(
        amount,
        categoryBox->currentText(),
        note
    );
}