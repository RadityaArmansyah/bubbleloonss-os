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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void refreshData();

signals:
    void switchToBubbleRequested();

private slots:
    void onAddTransaction();
    void onFilterChanged();

private:
    void setupUi();
    QString formatRupiah(long long amount) const;

    QLabel *lblBalance;
    QLabel *lblIncome;
    QLabel *lblExpense;

    QComboBox *cmbType;
    QComboBox *cmbCategory;
    QLineEdit *edtAmount;
    QLineEdit *edtNote;

    QLineEdit *edtSearch;
    QComboBox *cmbFilterType;
    QTableWidget *tblTransactions;
    QVBoxLayout *categoryLayout;
    QWidget *categoryContainer;

    QTimer *refreshTimer;
};

#endif // MAINWINDOW_H
