#include "transactionwidget.h"
#include "setupsaldo.h"
#include "adjustsaldo.h"
#include "transactionform.h"
#include "historypage.h"
#include <QProcess>
#include <QFile>
#include <QPainter>
#include <QLinearGradient>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFontDatabase>
#include <QPushButton>
#include <QStackedWidget>
#include <QFrame>
#include <QDate>
#include <QTimer>
#include <QVector>
#include <QScreen>
#include <QGuiApplication>

#include "../database/database.h"

static const int PANEL_WIDTH = 356;
static const int PANEL_HEIGHT = 430;

static const int SHADOW = 16;

static const int RADIUS = 28;


static const char *KATEGORI_SALDO_AWAL = "saldo_awal";
static const char *KATEGORI_PENYESUAIAN = "penyesuaian";

TransactionWidget::TransactionWidget(QWidget *parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint)
{
    setAttribute(Qt::WA_TranslucentBackground);

    setAttribute(Qt::WA_DeleteOnClose);

    setFixedSize(
        PANEL_WIDTH + 2 * SHADOW,
        PANEL_HEIGHT + 2 * SHADOW
    );

    QVBoxLayout *layout = new QVBoxLayout(this);

    layout->setContentsMargins(
        SHADOW + 20,
        SHADOW + 18,
        SHADOW + 20,
        SHADOW + 20
    );

    QHBoxLayout *headerLayout = new QHBoxLayout();

    int bFontId = QFontDatabase::addApplicationFont("/usr/local/share/bubbleloons/DisplayFont.ttf");
    QString bFontFam = (bFontId != -1 && !QFontDatabase::applicationFontFamilies(bFontId).isEmpty())
                           ? QFontDatabase::applicationFontFamilies(bFontId).at(0)
                           : "Ubuntu Condensed";
    QLabel *title = new QLabel("BUBBLELOONS-OS");
    QFont bTitleFont(bFontFam, 20, QFont::Black);
    bTitleFont.setStretch(QFont::Condensed);
    bTitleFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    title->setFont(bTitleFont);
    title->setStyleSheet("color: #F5DABF; background: transparent;");

    QPushButton *desktopButton = new QPushButton("⛶");
    desktopButton->setObjectName("closeButton");
    desktopButton->setToolTip("Buka Dashboard Desktop");
    desktopButton->setFixedSize(30, 30);
    desktopButton->setCursor(Qt::PointingHandCursor);
    connect(desktopButton, &QPushButton::clicked, this, &TransactionWidget::openDesktopRequested);

    QPushButton *closeButton = new QPushButton("X");
    closeButton->setObjectName("closeButton");
    closeButton->setFixedSize(30, 30);
    closeButton->setCursor(Qt::PointingHandCursor);

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(desktopButton);
    headerLayout->addSpacing(6);
    headerLayout->addWidget(closeButton);

    pages = new QStackedWidget();

    setupPage = new SetupSaldo();
    dashboardPage = buildDashboardPage();
    adjustPage = new AdjustSaldo();
    formPage = new TransactionForm();
    historyPage = new HistoryPage();

    pages->addWidget(setupPage);
    pages->addWidget(dashboardPage);
    pages->addWidget(adjustPage);
    pages->addWidget(formPage);
    pages->addWidget(historyPage);

    layout->addLayout(headerLayout);
    layout->addSpacing(8);
    layout->addWidget(pages, 1);

    setStyleSheet(R"(
        QLabel#title {
            font-family: 'Nortune', 'Anton', 'Impact', 'Bebas Neue', 'Ubuntu Condensed', sans-serif;
            color: #F5DABF;
            font-size: 22px;
            font-weight: 900;
            letter-spacing: 1.2px;
            background: transparent;
        }

        QPushButton#closeButton {
            background-color: #6C151E;
            color: #F5DABF;
            border: none;
            border-radius: 15px;
            font-size: 14px;
            font-weight: bold;
        }

        QPushButton#closeButton:hover {
            background-color: #881B26;
        }

        QPushButton#plusButton {
            background-color: #6C151E;
            color: #F5DABF;
            border: none;
            border-radius: 15px;
            font-size: 18px;
            font-weight: bold;
        }

        QPushButton#plusButton:hover {
            background-color: #881B26;
        }

        QPushButton#recordButton {
            background-color: #6C151E;
            color: #F5DABF;
            border: none;
            border-radius: 18px;
            font-size: 14px;
            font-weight: bold;
        }

        QPushButton#recordButton:hover {
            background-color: #881B26;
        }

        QPushButton#historyButton {
            background-color: rgba(9, 39, 37, 200);
            color: #F5DABF;
            border: 1px solid rgba(245, 218, 191, 70);
            border-radius: 18px;
            font-size: 14px;
            font-weight: bold;
        }

        QPushButton#historyButton:hover {
            background-color: rgba(245, 218, 191, 35);
        }

        QLabel#toast {
            color: #8EE4AF;
            font-size: 12px;
            background: transparent;
        }

        QFrame#balanceCard, QFrame#smallCard {
            background-color: rgba(9, 39, 37, 175);
            border: 1px solid rgba(245, 218, 191, 55);
            border-radius: 20px;
        }

        QLabel#cardTitle {
            color: rgba(245, 218, 191, 180);
            font-size: 12px;
            background: transparent;
        }

        QLabel#balanceValue {
            color: #F5DABF;
            font-size: 28px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#incomeValue {
            color: #8EE4AF;
            font-size: 15px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#expenseValue {
            color: #F28B82;
            font-size: 15px;
            font-weight: bold;
            background: transparent;
        }
    )");

    connect(
        closeButton,
        &QPushButton::clicked,
        this,
        &QWidget::close
    );

    connect(
        setupPage,
        &SetupSaldo::saldoSubmitted,
        this,
        &TransactionWidget::onSaldoSubmitted
    );

    connect(
        adjustPage,
        &AdjustSaldo::adjustmentSubmitted,
        this,
        &TransactionWidget::onAdjustmentSubmitted
    );

    connect(
        adjustPage,
        &AdjustSaldo::cancelled,
        this,
        &TransactionWidget::onAdjustCancelled
    );

   
    connect(
        formPage,
        &TransactionForm::transactionSubmitted,
        this,
        &TransactionWidget::onTransactionSubmitted
    );

    connect(
        formPage,
        &TransactionForm::cancelled,
        this,
        &TransactionWidget::onFormCancelled
    );

    connect(
        historyPage,
        &HistoryPage::backClicked,
        this,
        &TransactionWidget::onHistoryBack
    );

    if (isFirstTime()) {
        pages->setCurrentWidget(setupPage);
    } else {
        refreshDashboard();
        pages->setCurrentWidget(dashboardPage);
    }
}

QWidget *TransactionWidget::buildDashboardPage()
{
    QWidget *page = new QWidget();

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    QFrame *balanceCard = new QFrame();
    balanceCard->setObjectName("balanceCard");

    QVBoxLayout *balanceLayout = new QVBoxLayout(balanceCard);
    balanceLayout->setContentsMargins(18, 16, 18, 16);

    QHBoxLayout *balanceHeader = new QHBoxLayout();

    QLabel *balanceTitle = new QLabel("Saldo saat ini");
    balanceTitle->setObjectName("cardTitle");

    QPushButton *plusButton = new QPushButton("+");
    plusButton->setObjectName("plusButton");
    plusButton->setFixedSize(30, 30);
    plusButton->setCursor(Qt::PointingHandCursor);
    plusButton->setToolTip("Tambah saldo");

    balanceHeader->addWidget(balanceTitle);
    balanceHeader->addStretch();
    balanceHeader->addWidget(plusButton);

    balanceLabel = new QLabel("Rp0");
    balanceLabel->setObjectName("balanceValue");

    balanceLayout->addLayout(balanceHeader);
    balanceLayout->addWidget(balanceLabel);

    connect(
        plusButton,
        &QPushButton::clicked,
        this,
        &TransactionWidget::onAdjustClicked
    );

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(10);

    auto makeSmallCard = [](const QString &titleText,
                            const QString &valueName,
                            QLabel *&valueLabel) -> QFrame * {
        QFrame *card = new QFrame();
        card->setObjectName("smallCard");

        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(14, 12, 14, 12);

        QLabel *cardTitle = new QLabel(titleText);
        cardTitle->setObjectName("cardTitle");

        valueLabel = new QLabel("Rp0");
        valueLabel->setObjectName(valueName);

        cardLayout->addWidget(cardTitle);
        cardLayout->addWidget(valueLabel);

        return card;
    };

    row->addWidget(makeSmallCard("Pemasukan", "incomeValue", incomeLabel));
    row->addWidget(makeSmallCard("Pengeluaran", "expenseValue", expenseLabel));

    QPushButton *recordButton = new QPushButton("Catat Transaksi");
    recordButton->setObjectName("recordButton");
    recordButton->setFixedHeight(44);
    recordButton->setCursor(Qt::PointingHandCursor);

    connect(
        recordButton,
        &QPushButton::clicked,
        this,
        &TransactionWidget::onRecordClicked
    );

    QPushButton *historyButton = new QPushButton("Riwayat");
    historyButton->setObjectName("historyButton");
    historyButton->setFixedHeight(44);
    historyButton->setFixedWidth(96);
    historyButton->setCursor(Qt::PointingHandCursor);

    connect(
        historyButton,
        &QPushButton::clicked,
        this,
        &TransactionWidget::onHistoryClicked
    );

    QHBoxLayout *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(8);
    buttonRow->addWidget(recordButton, 1);
    buttonRow->addWidget(historyButton);

    QLabel *toast = new QLabel();
    toast->setObjectName("toast");
    toast->setAlignment(Qt::AlignCenter);
    toast->setMinimumHeight(20);

    layout->addWidget(balanceCard);
    layout->addLayout(row);
    layout->addLayout(buttonRow);
    layout->addWidget(toast);
    layout->addStretch(1);

    return page;
}

bool TransactionWidget::isFirstTime() const
{
    const vector<Transaction> all = getAllTransactions();
    return all.empty();
}

void TransactionWidget::onSaldoSubmitted(long long amount)
{
    
    Transaction t;
    t.id = 0; 
    t.date = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
    t.type = "masuk";
    t.category = KATEGORI_SALDO_AWAL;
    t.amount = amount;
    t.note = "Saldo awal";

    if (!addTransaction(t)) {
        setupPage->showError("Gagal menyimpan ke database. Coba lagi.");
        return;
    }

    setupPage->clearInput();
    refreshDashboard();
    pages->setCurrentWidget(dashboardPage);
}

void TransactionWidget::onAdjustClicked()
{
    adjustPage->clearInput();
    pages->setCurrentWidget(adjustPage);
}

void TransactionWidget::onAdjustmentSubmitted(long long amount,
                                              const QString &reason)
{
    Transaction t;
    t.id = 0; 
    t.date = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
    t.type = "masuk";
    t.category = KATEGORI_PENYESUAIAN;
    t.amount = amount;
    t.note = reason.toStdString();

    if (!addTransaction(t)) {
        adjustPage->showError("Gagal menyimpan ke database. Coba lagi.");
        return;
    }

    adjustPage->clearInput();
    refreshDashboard();
    pages->setCurrentWidget(dashboardPage);
}

void TransactionWidget::onAdjustCancelled()
{
    pages->setCurrentWidget(dashboardPage);
}

void TransactionWidget::onRecordClicked()
{
    formPage->clearInput();
    pages->setCurrentWidget(formPage);
}

void TransactionWidget::onTransactionSubmitted(long long amount,
                                               const QString &category,
                                               const QString &note)
{
    Transaction t;
    t.id = 0; 
    t.date = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
    t.type = "keluar";
    t.category = category.toStdString();
    t.amount = amount;
    t.note = note.toStdString();

    if (!addTransaction(t)) {
        formPage->showError("Gagal menyimpan ke database. Coba lagi.");
        return;
    }

    if (QFile::exists("/usr/local/bin/notifikasi")) {
        QProcess::startDetached("/usr/local/bin/notifikasi", QStringList());
    } else if (QFile::exists("/tmp/notifikasi")) {
        QProcess::startDetached("/tmp/notifikasi", QStringList());
    }
    
    formPage->clearInput();
    refreshDashboard();
    pages->setCurrentWidget(dashboardPage);

    QLabel *toast = dashboardPage->findChild<QLabel *>("toast");

    if (toast) {
        toast->setText("Pengeluaran berhasil disimpan.");

        QTimer::singleShot(2500, toast, [toast]() {
            toast->clear();
        });
    }
}

void TransactionWidget::onFormCancelled()
{
    pages->setCurrentWidget(dashboardPage);
}

void TransactionWidget::onHistoryClicked()
{
    refreshHistory();
    pages->setCurrentWidget(historyPage);
}

void TransactionWidget::onHistoryBack()
{
    pages->setCurrentWidget(dashboardPage);
}

void TransactionWidget::refreshDashboard()
{
    const long long balance = getBalance();

    long long income = 0;
    long long expense = 0;

    const vector<Transaction> all = getAllTransactions();

    for (const Transaction &t : all) {
        if (t.category == KATEGORI_SALDO_AWAL) {
            continue;
        }

        if (t.type == "masuk") {
            income += t.amount;
        } else if (t.type == "keluar") {
            expense += t.amount;
        }
    }

    balanceLabel->setText(formatRupiah(balance));
    incomeLabel->setText(formatRupiah(income));
    expenseLabel->setText(formatRupiah(expense));
}

void TransactionWidget::refreshHistory()
{
    QVector<HistoryItem> transactions;
    QVector<HistoryItem> balanceChanges;

    const vector<Transaction> all = getAllTransactions();

    for (size_t i = all.size(); i > 0; --i) {
        const Transaction &t = all[i - 1];

        HistoryItem item;
        item.date = QString::fromStdString(t.date);
        item.category = QString::fromStdString(t.category);
        item.note = QString::fromStdString(t.note);
        item.amountText = formatRupiah(t.amount);
        item.isIncome = (t.type == "masuk");

        if (t.category == KATEGORI_SALDO_AWAL) {
            item.category = "Saldo awal";
            balanceChanges.append(item);
        } else if (t.category == KATEGORI_PENYESUAIAN) {
            item.category = "Tambah saldo";
            balanceChanges.append(item);
        } else {
            transactions.append(item);
        }
    }

    historyPage->setItems(transactions, balanceChanges);
}

QString TransactionWidget::formatRupiah(long long amount)
{
    const bool negative = amount < 0;
    const QString digits = QString::number(negative ? -amount : amount);

    QString result;
    int count = 0;

    for (int i = digits.size() - 1; i >= 0; --i) {
        result.prepend(digits[i]);
        ++count;

        if (count % 3 == 0 && i != 0) {
            result.prepend('.');
        }
    }

    const QString prefix = negative ? "-Rp" : "Rp";

    return prefix + result;
}

void TransactionWidget::showNextTo(const QWidget *anchor)
{
    QScreen *screen = anchor->screen();

    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }

    const QRect area = screen->availableGeometry();
    const int gap = 10;

    int x = anchor->x() - gap - SHADOW - PANEL_WIDTH;

    if (x + SHADOW < area.left()) {
        x = anchor->x() + anchor->width() + gap - SHADOW;
    }

    int y = anchor->y() - SHADOW;

    const int minY = area.top() - SHADOW;
    const int maxY = area.bottom() - PANEL_HEIGHT - SHADOW;

    y = qBound(minY, y, maxY);

    move(x, y);
    show();
}

void TransactionWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF panel(SHADOW, SHADOW, PANEL_WIDTH, PANEL_HEIGHT);

    painter.setPen(Qt::NoPen);

    for (int i = SHADOW; i > 0; --i) {
        QRectF layer = panel.adjusted(-i, -i, i, i);

        painter.setBrush(QColor(0, 0, 0, 4));
        painter.drawRoundedRect(layer, RADIUS + i, RADIUS + i);
    }

    QLinearGradient glass(panel.topLeft(), panel.bottomRight());
    glass.setColorAt(0.0, QColor(15, 61, 58, 242));
    glass.setColorAt(1.0, QColor(9, 39, 37, 248));

    painter.setBrush(glass);
    painter.setPen(QPen(QColor(245, 218, 191, 65), 1.2));
    painter.drawRoundedRect(panel, RADIUS, RADIUS);

    
    QLinearGradient shine(
        panel.topLeft(),
        QPointF(panel.left(), panel.top() + 120)
    );
    shine.setColorAt(0.0, QColor(255, 255, 255, 28));
    shine.setColorAt(1.0, QColor(255, 255, 255, 0));

    painter.setPen(Qt::NoPen);
    painter.setBrush(shine);
    painter.drawRoundedRect(panel, RADIUS, RADIUS);
}