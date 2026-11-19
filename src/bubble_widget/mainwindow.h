#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTimer>
#include <QTabWidget>

class CategoryDonutWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void refreshData();
    void exportMonthlyRecapToExcel();

signals:
    void switchToBubbleRequested();

private slots:
    void onAddTransaction();
    void onFilterChanged();
    void onResetCurrentMonth();
    void updateClock();

private:
    void setupUi();
    void checkAndHandleMonthlyAutoReset();
    void executeMonthlyReset(const QString &targetMonthPrefix, bool carryOverBalance);
    QString formatRupiah(long long amount) const;

    QLabel *lblDateTime;
    QLabel *lblBalance;
    QLabel *lblIncome;
    QLabel *lblExpense;

    QComboBox *cmbSelectMonth;
    QComboBox *cmbSelectYear;

    QComboBox *cmbType;
    QComboBox *cmbCategory;
    QLineEdit *edtAmount;
    QLineEdit *edtNote;

    QLineEdit *edtSearch;
    QComboBox *cmbFilterType;
    QTableWidget *tblTransactions;
    QVBoxLayout *monthlyRecapLayout;
    QWidget *monthlyRecapContainer;
    QString lastRecapSignature;

    QVBoxLayout *categoryLayout;
    QWidget *categoryContainer;
    CategoryDonutWidget *donutChart;

    QTimer *refreshTimer;
    QTimer *clockTimer;
};

#endif // MAINWINDOW_H
