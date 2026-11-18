#include "mainwindow.h"
#include "../database/database.h"
#include "../database/transaction.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QDateTime>
#include <QMessageBox>
#include <QProgressBar>
#include <QScrollArea>
#include <QFrame>
#include <QLocale>
#include <QIcon>
#include <QCoreApplication>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Bubbleloons OS — Financial Dashboard");
    resize(1040, 680);
    setMinimumSize(860, 560);

    QString iconPath = QCoreApplication::applicationDirPath() + "/logo.png";
    setWindowIcon(QIcon(iconPath));

    setupUi();
    refreshData();

    refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, &MainWindow::refreshData);
    refreshTimer->start(1500);
}

QString MainWindow::formatRupiah(long long amount) const
{
    QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
    return "Rp " + idLocale.toString(amount);
}

void MainWindow::setupUi()
{
    setStyleSheet(R"(
        QMainWindow {
            background-color: #0F172A;
            color: #F8FAFC;
            font-family: 'Segoe UI', 'Ubuntu', sans-serif;
        }
        QFrame#Card {
            background-color: #1E293B;
            border: 1px solid #334155;
            border-radius: 14px;
        }
        QLabel#Title {
            font-size: 20px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLabel#Subtitle {
            font-size: 12px;
            color: #94A3B8;
        }
        QLabel#CardTitle {
            font-size: 12px;
            font-weight: 600;
            color: #94A3B8;
        }
        QLabel#CardValue {
            font-size: 22px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLineEdit, QComboBox {
            background-color: #0F172A;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 13px;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #38BDF8;
        }
        QPushButton#PrimaryBtn {
            background-color: #0284C7;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 9px 18px;
            font-weight: 600;
            font-size: 13px;
        }
        QPushButton#PrimaryBtn:hover {
            background-color: #0369A1;
        }
        QPushButton#SecondaryBtn {
            background-color: #1E293B;
            color: #38BDF8;
            border: 1px solid #38BDF8;
            border-radius: 8px;
            padding: 8px 14px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton#SecondaryBtn:hover {
            background-color: #0F172A;
        }
        QTableWidget {
            background-color: #1E293B;
            alternate-background-color: #172033;
            color: #F8FAFC;
            gridline-color: #334155;
            border: 1px solid #334155;
            border-radius: 10px;
            font-size: 13px;
        }
        QHeaderView::section {
            background-color: #0F172A;
            color: #94A3B8;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #334155;
            font-weight: 600;
        }
        QProgressBar {
            background-color: #0F172A;
            border: none;
            border-radius: 5px;
            height: 8px;
            text-align: center;
        }
        QProgressBar::chunk {
            background-color: #38BDF8;
            border-radius: 5px;
        }
    )");

    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(18);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QVBoxLayout *titleBox = new QVBoxLayout();
    QLabel *lblTitle = new QLabel("Bubbleloons OS");
    lblTitle->setObjectName("Title");
    QLabel *lblSub = new QLabel("Dashboard Keuangan Terintegrasi • Real-Time Sync dengan Floating Bubble");
    lblSub->setObjectName("Subtitle");
    titleBox->addWidget(lblTitle);
    titleBox->addWidget(lblSub);

    QPushButton *btnBubble = new QPushButton("Kembali ke Floating Bubble");
    btnBubble->setObjectName("SecondaryBtn");
    btnBubble->setCursor(Qt::PointingHandCursor);
    connect(btnBubble, &QPushButton::clicked, this, [this]() {
        hide();
        emit switchToBubbleRequested();
    });

    headerLayout->addLayout(titleBox);
    headerLayout->addStretch();
    headerLayout->addWidget(btnBubble);
    mainLayout->addLayout(headerLayout);

    // Summary Cards (Saldo, Pemasukan, Pengeluaran)
    QHBoxLayout *cardsLayout = new QHBoxLayout();
    cardsLayout->setSpacing(16);

    auto createCard = [](const QString &title, const QString &accentColor, QLabel **valueOut) {
        QFrame *card = new QFrame();
        card->setObjectName("Card");
        QVBoxLayout *lay = new QVBoxLayout(card);
        lay->setContentsMargins(18, 14, 18, 14);
        lay->setSpacing(6);

        QLabel *t = new QLabel(title);
        t->setObjectName("CardTitle");
        QLabel *v = new QLabel("Rp 0");
        v->setObjectName("CardValue");
        v->setStyleSheet("color: " + accentColor + "; font-size: 22px; font-weight: 700;");

        lay->addWidget(t);
        lay->addWidget(v);
        *valueOut = v;
        return card;
    };

    cardsLayout->addWidget(createCard("SALDO SAAT INI", "#38BDF8", &lblBalance));
    cardsLayout->addWidget(createCard("TOTAL PEMASUKAN", "#4ADE80", &lblIncome));
    cardsLayout->addWidget(createCard("TOTAL PENGELUARAN", "#F87171", &lblExpense));
    mainLayout->addLayout(cardsLayout);

    // Quick Input Bar
    QFrame *inputCard = new QFrame();
    inputCard->setObjectName("Card");
    QHBoxLayout *inputLayout = new QHBoxLayout(inputCard);
    inputLayout->setContentsMargins(16, 12, 16, 12);
    inputLayout->setSpacing(10);

    cmbType = new QComboBox();
    cmbType->addItem("Pengeluaran (-)", "keluar");
    cmbType->addItem("Pemasukan (+)", "masuk");

    cmbCategory = new QComboBox();
    cmbCategory->addItems({"Makan & Minum", "Transportasi", "Belanja", "Tagihan", "Hiburan", "Gaji / Top Up", "Lainnya"});
    cmbCategory->setEditable(true);

    edtAmount = new QLineEdit();
    edtAmount->setPlaceholderText("Nominal (contoh: 25000)");
    edtAmount->setMaximumWidth(180);

    edtNote = new QLineEdit();
    edtNote->setPlaceholderText("Catatan transaksi...");

    QPushButton *btnAdd = new QPushButton("+ Catat Transaksi");
    btnAdd->setObjectName("PrimaryBtn");
    btnAdd->setCursor(Qt::PointingHandCursor);
    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::onAddTransaction);

    inputLayout->addWidget(cmbType);
    inputLayout->addWidget(cmbCategory);
    inputLayout->addWidget(edtAmount);
    inputLayout->addWidget(edtNote, 1);
    inputLayout->addWidget(btnAdd);
    mainLayout->addWidget(inputCard);

    // Body: Left (Table) & Right (Category Breakdown)
    QHBoxLayout *bodyLayout = new QHBoxLayout();
    bodyLayout->setSpacing(16);

    // Left: Transaction History Table
    QFrame *tableCard = new QFrame();
    tableCard->setObjectName("Card");
    QVBoxLayout *tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(16, 14, 16, 14);
    tableLayout->setSpacing(10);

    QHBoxLayout *filterBar = new QHBoxLayout();
    QLabel *lblHist = new QLabel("Riwayat Transaksi");
    lblHist->setStyleSheet("font-size: 15px; font-weight: 700; color: #F8FAFC;");

    edtSearch = new QLineEdit();
    edtSearch->setPlaceholderText("Cari kategori atau catatan...");
    edtSearch->setMaximumWidth(220);
    connect(edtSearch, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);

    cmbFilterType = new QComboBox();
    cmbFilterType->addItem("Semua Tipe", "all");
    cmbFilterType->addItem("Pemasukan", "masuk");
    cmbFilterType->addItem("Pengeluaran", "keluar");
    connect(cmbFilterType, &QComboBox::currentIndexChanged, this, &MainWindow::onFilterChanged);

    filterBar->addWidget(lblHist);
    filterBar->addStretch();
    filterBar->addWidget(edtSearch);
    filterBar->addWidget(cmbFilterType);
    tableLayout->addLayout(filterBar);

    tblTransactions = new QTableWidget(0, 5);
    tblTransactions->setHorizontalHeaderLabels({"Tanggal", "Tipe", "Kategori", "Nominal", "Catatan"});
    tblTransactions->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tblTransactions->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    tblTransactions->verticalHeader()->setVisible(false);
    tblTransactions->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblTransactions->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblTransactions->setAlternatingRowColors(true);
    tableLayout->addWidget(tblTransactions);

    // Right: Spending by Category
    QFrame *catCard = new QFrame();
    catCard->setObjectName("Card");
    catCard->setFixedWidth(290);
    QVBoxLayout *catMainLayout = new QVBoxLayout(catCard);
    catMainLayout->setContentsMargins(16, 14, 16, 14);
    catMainLayout->setSpacing(10);

    QLabel *lblCatTitle = new QLabel("Pengeluaran per Kategori");
    lblCatTitle->setStyleSheet("font-size: 15px; font-weight: 700; color: #F8FAFC;");
    catMainLayout->addWidget(lblCatTitle);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("background: transparent;");

    categoryContainer = new QWidget();
    categoryContainer->setStyleSheet("background: transparent;");
    categoryLayout = new QVBoxLayout(categoryContainer);
    categoryLayout->setContentsMargins(0, 4, 0, 4);
    categoryLayout->setSpacing(12);
    categoryLayout->addStretch();

    scroll->setWidget(categoryContainer);
    catMainLayout->addWidget(scroll);

    bodyLayout->addWidget(tableCard, 1);
    bodyLayout->addWidget(catCard);
    mainLayout->addLayout(bodyLayout, 1);

    setCentralWidget(central);
}

void MainWindow::onAddTransaction()
{
    bool ok = false;
    long long amount = edtAmount->text().trimmed().toLongLong(&ok);
    if (!ok || amount <= 0) {
        QMessageBox::warning(this, "Input Tidak Valid", "Masukkan nominal angka lebih dari 0.");
        return;
    }

    QString type = cmbType->currentData().toString();
    if (type == "keluar" && amount > getBalance()) {
        QMessageBox::warning(this, "Saldo Tidak Cukup", "Saldo saat ini tidak mencukupi untuk pengeluaran tersebut.");
        return;
    }

    Transaction t;
    t.date = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm").toStdString();
    t.type = type.toStdString();
    t.category = cmbCategory->currentText().trimmed().toStdString();
    t.amount = amount;
    t.note = edtNote->text().trimmed().toStdString();

    if (addTransaction(t)) {
        edtAmount->clear();
        edtNote->clear();
        refreshData();
    } else {
        QMessageBox::critical(this, "Gagal", "Transaksi gagal disimpan ke database.");
    }
}

void MainWindow::onFilterChanged()
{
    refreshData();
}

void MainWindow::refreshData()
{
    auto allTx = getAllTransactions();
    long long totalIncome = 0;
    long long totalExpense = 0;

    for (const auto &tx : allTx) {
        if (tx.type == "masuk") {
            totalIncome += tx.amount;
        } else {
            totalExpense += tx.amount;
        }
    }

    lblBalance->setText(formatRupiah(getBalance()));
    lblIncome->setText(formatRupiah(totalIncome));
    lblExpense->setText(formatRupiah(totalExpense));

    // Populate filtered table (newest first)
    QString keyword = edtSearch->text().trimmed().toLower();
    QString typeFilter = cmbFilterType->currentData().toString();

    std::vector<Transaction> filtered;
    for (auto it = allTx.rbegin(); it != allTx.rend(); ++it) {
        if (typeFilter != "all" && QString::fromStdString(it->type) != typeFilter)
            continue;
        if (!keyword.isEmpty()) {
            QString cat = QString::fromStdString(it->category).toLower();
            QString note = QString::fromStdString(it->note).toLower();
            if (!cat.contains(keyword) && !note.contains(keyword))
                continue;
        }
        filtered.push_back(*it);
    }

    tblTransactions->setRowCount(static_cast<int>(filtered.size()));
    for (int i = 0; i < static_cast<int>(filtered.size()); ++i) {
        const auto &tx = filtered[i];
        bool isIncome = (tx.type == "masuk");

        QTableWidgetItem *itemDate = new QTableWidgetItem(QString::fromStdString(tx.date));
        QTableWidgetItem *itemType = new QTableWidgetItem(isIncome ? "Pemasukan" : "Pengeluaran");
        itemType->setForeground(QColor(isIncome ? "#4ADE80" : "#F87171"));

        QTableWidgetItem *itemCat = new QTableWidgetItem(QString::fromStdString(tx.category));
        QTableWidgetItem *itemAmt = new QTableWidgetItem((isIncome ? "+ " : "- ") + formatRupiah(tx.amount));
        itemAmt->setForeground(QColor(isIncome ? "#4ADE80" : "#F87171"));
        itemAmt->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        QTableWidgetItem *itemNote = new QTableWidgetItem(QString::fromStdString(tx.note));

        tblTransactions->setItem(i, 0, itemDate);
        tblTransactions->setItem(i, 1, itemType);
        tblTransactions->setItem(i, 2, itemCat);
        tblTransactions->setItem(i, 3, itemAmt);
        tblTransactions->setItem(i, 4, itemNote);
    }

    // Populate Category Breakdown
    QLayoutItem *child;
    while ((child = categoryLayout->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }

    auto categories = getTotalByCategory();
    if (categories.empty() || totalExpense <= 0) {
        QLabel *emptyLbl = new QLabel("Belum ada data pengeluaran.");
        emptyLbl->setStyleSheet("color: #64748B; font-size: 12px;");
        categoryLayout->addWidget(emptyLbl);
    } else {
        for (const auto &cat : categories) {
            QWidget *row = new QWidget();
            QVBoxLayout *rowLay = new QVBoxLayout(row);
            rowLay->setContentsMargins(0, 0, 0, 0);
            rowLay->setSpacing(4);

            QHBoxLayout *topRow = new QHBoxLayout();
            QLabel *nameLbl = new QLabel(QString::fromStdString(cat.category));
            nameLbl->setStyleSheet("color: #E2E8F0; font-size: 12px; font-weight: 600;");
            QLabel *valLbl = new QLabel(formatRupiah(cat.total));
            valLbl->setStyleSheet("color: #94A3B8; font-size: 12px;");
            topRow->addWidget(nameLbl);
            topRow->addStretch();
            topRow->addWidget(valLbl);

            QProgressBar *bar = new QProgressBar();
            bar->setTextVisible(false);
            int pct = static_cast<int>((cat.total * 100) / totalExpense);
            bar->setValue(std::max(3, pct));

            rowLay->addLayout(topRow);
            rowLay->addWidget(bar);
            categoryLayout->addWidget(row);
        }
    }
    categoryLayout->addStretch();
}
