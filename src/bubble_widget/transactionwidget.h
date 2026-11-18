#ifndef TRANSACTIONWIDGET_H
#define TRANSACTIONWIDGET_H

#include <QWidget>
#include <QString>

class QPaintEvent;
class QStackedWidget;
class QLabel;
class SetupSaldo;
class AdjustSaldo;
class TransactionForm;
class HistoryPage;

class TransactionWidget : public QWidget
{
    Q_OBJECT

signals:
    void openDesktopRequested();

public:
    explicit TransactionWidget(QWidget *parent = nullptr);

    void showNextTo(const QWidget *anchor);

protected:

    void paintEvent(QPaintEvent *event) override;

private slots:
    
    void onSaldoSubmitted(long long amount);

    void onAdjustClicked();

    void onAdjustmentSubmitted(long long amount, const QString &reason);

    void onAdjustCancelled();

    void onRecordClicked();

    void onTransactionSubmitted(long long amount,
                                const QString &category,
                                const QString &note);

    void onFormCancelled();

    void onHistoryClicked();

    void onHistoryBack();

private:
    QStackedWidget *pages;

    SetupSaldo *setupPage;
    AdjustSaldo *adjustPage;
    TransactionForm *formPage;
    HistoryPage *historyPage;
    QWidget *dashboardPage;

    QLabel *balanceLabel;
    QLabel *incomeLabel;
    QLabel *expenseLabel;

    QWidget *buildDashboardPage();

    bool isFirstTime() const;

    void refreshDashboard();

    void refreshHistory();

    static QString formatRupiah(long long amount);
};

#endif