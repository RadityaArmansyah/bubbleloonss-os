#include "historypage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QScrollArea>
#include <QFrame>
#include <QLayoutItem>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Baris atas: judul di kiri, tombol Kembali di kanan.
    QLabel *title = new QLabel("Riwayat");
    title->setObjectName("histTitle");

    QPushButton *backButton = new QPushButton("Kembali");
    backButton->setObjectName("histBack");
    backButton->setFixedHeight(30);
    backButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *headerRow = new QHBoxLayout();
    headerRow->addWidget(title);
    headerRow->addStretch();
    headerRow->addWidget(backButton);

    transactionTab = new QPushButton("Transaksi");
    transactionTab->setObjectName("histTab");
    transactionTab->setCheckable(true);
    transactionTab->setChecked(true);
    transactionTab->setFixedHeight(34);
    transactionTab->setCursor(Qt::PointingHandCursor);

    balanceTab = new QPushButton("Saldo");
    balanceTab->setObjectName("histTab");
    balanceTab->setCheckable(true);
    balanceTab->setFixedHeight(34);
    balanceTab->setCursor(Qt::PointingHandCursor);

    QButtonGroup *group = new QButtonGroup(this);
    group->setExclusive(true);
    group->addButton(transactionTab);
    group->addButton(balanceTab);

    QHBoxLayout *tabRow = new QHBoxLayout();
    tabRow->setSpacing(8);
    tabRow->addWidget(transactionTab);
    tabRow->addWidget(balanceTab);

    QWidget *listContainer = new QWidget();
    listContainer->setObjectName("histList");

    listLayout = new QVBoxLayout(listContainer);
    listLayout->setContentsMargins(0, 0, 4, 0);
    listLayout->setSpacing(8);

    QScrollArea *scroll = new QScrollArea();
    scroll->setObjectName("histScroll");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(listContainer);

    layout->addLayout(headerRow);
    layout->addLayout(tabRow);
    layout->addWidget(scroll, 1);

    setStyleSheet(R"(
        QLabel#histTitle {
            color: #F5DABF;
            font-size: 18px;
            font-weight: bold;
            background: transparent;
        }

        QPushButton#histBack {
            background-color: rgba(9, 39, 37, 200);
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            border-radius: 15px;
            padding: 0px 14px;
            font-size: 12px;
            font-weight: bold;
        }

        QPushButton#histBack:hover {
            background-color: rgba(245, 218, 191, 35);
        }

        QPushButton#histTab {
            background-color: rgba(9, 39, 37, 175);
            color: rgba(245, 218, 191, 200);
            border: 1px solid rgba(245, 218, 191, 55);
            border-radius: 14px;
            font-size: 13px;
            font-weight: bold;
        }

        QPushButton#histTab:checked {
            background-color: #6C151E;
            color: #F5DABF;
            border: 1px solid #F5DABF;
        }

        QScrollArea#histScroll {
            background: transparent;
            border: none;
        }

        QScrollArea#histScroll > QWidget > QWidget {
            background: transparent;
        }

        QWidget#histList {
            background: transparent;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 6px;
            margin: 0px;
        }

        QScrollBar::handle:vertical {
            background: rgba(255, 255, 255, 60);
            border-radius: 3px;
            min-height: 24px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }

        QFrame#histRow {
            background-color: rgba(9, 39, 37, 175);
            border: 1px solid rgba(255, 255, 255, 36);
            border-radius: 16px;
        }

        QLabel#histCategory {
            color: #F5DABF;
            font-size: 13px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#histNote {
            color: rgba(245, 218, 191, 185);
            font-size: 12px;
            background: transparent;
        }

        QLabel#histDate {
            color: rgba(234, 242, 255, 120);
            font-size: 11px;
            background: transparent;
        }

        QLabel#histIncome {
            color: #8EE4AF;
            font-size: 13px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#histExpense {
            color: #F28B82;
            font-size: 13px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#histEmpty {
            color: rgba(234, 242, 255, 130);
            font-size: 13px;
            background: transparent;
        }
    )");

    // Tombol Kembali memberi tahu jendela untuk pindah halaman.
    connect(
        backButton,
        &QPushButton::clicked,
        this,
        &HistoryPage::backClicked
    );

   
    connect(
        transactionTab,
        &QPushButton::toggled,
        this,
        &HistoryPage::onTabChanged
    );
}

void HistoryPage::setItems(const QVector<HistoryItem> &transactions,
                           const QVector<HistoryItem> &balanceChanges)
{
    transactionItems = transactions;
    balanceItems = balanceChanges;

    transactionTab->setChecked(true);
    onTabChanged();
}

void HistoryPage::onTabChanged()
{
    if (transactionTab->isChecked()) {
        showList(transactionItems);
    } else {
        showList(balanceItems);
    }
}

void HistoryPage::showList(const QVector<HistoryItem> &items)
{
    // 1. Bersihkan baris lama.
    while (QLayoutItem *old = listLayout->takeAt(0)) {
        if (QWidget *w = old->widget()) {
            w->deleteLater();
        }
        delete old;
    }

    // 2. Kalau tidak ada data, tampilkan pesan kosong.
    if (items.isEmpty()) {
        QLabel *empty = new QLabel("Belum ada data.");
        empty->setObjectName("histEmpty");
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(60);

        listLayout->addWidget(empty);
        listLayout->addStretch(1);
        return;
    }

    // 3. Buat satu baris untuk setiap item.
    for (const HistoryItem &item : items) {
        QFrame *row = new QFrame();
        row->setObjectName("histRow");

        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(14, 10, 14, 10);
        rowLayout->setSpacing(10);

        QVBoxLayout *left = new QVBoxLayout();
        left->setSpacing(2);

        QLabel *category = new QLabel(item.category);
        category->setObjectName("histCategory");

        QLabel *note = new QLabel(item.note);
        note->setObjectName("histNote");
        note->setWordWrap(true);

        left->addWidget(category);
        left->addWidget(note);

        QVBoxLayout *right = new QVBoxLayout();
        right->setSpacing(2);

        const QString sign = item.isIncome ? "+" : "-";

        QLabel *amount = new QLabel(sign + item.amountText);
        amount->setObjectName(item.isIncome ? "histIncome" : "histExpense");
        amount->setAlignment(Qt::AlignRight | Qt::AlignTop);

        QLabel *date = new QLabel(item.date);
        date->setObjectName("histDate");
        date->setAlignment(Qt::AlignRight | Qt::AlignTop);

        right->addWidget(amount);
        right->addWidget(date);
        right->addStretch(1);

        rowLayout->addLayout(left, 1);
        rowLayout->addLayout(right);

        listLayout->addWidget(row);
    }

    listLayout->addStretch(1);
}