#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>
#include <QString>
#include <QVector>

class QPushButton;
class QVBoxLayout;

struct HistoryItem {
    QString date;        
    QString category;   
    QString note;      
    QString amountText;  
    bool isIncome;       
};

class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void setItems(const QVector<HistoryItem> &transactions,
                  const QVector<HistoryItem> &balanceChanges);

signals:
    void backClicked();

private slots:
    void onTabChanged();

private:
    QPushButton *transactionTab;
    QPushButton *balanceTab;

    QVBoxLayout *listLayout;

    QVector<HistoryItem> transactionItems;
    QVector<HistoryItem> balanceItems;

    void showList(const QVector<HistoryItem> &items);
};

#endif