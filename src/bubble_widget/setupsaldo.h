#ifndef SETUPSALDO_H
#define SETUPSALDO_H

#include <QWidget>
#include <QString>

class QLineEdit;
class QLabel;

class SetupSaldo : public QWidget
{
    Q_OBJECT

public:
    explicit SetupSaldo(QWidget *parent = nullptr);

    void showError(const QString &message);

    void clearInput();

signals:
    void saldoSubmitted(long long amount);

private slots:
    void onSaveClicked();

private:
    QLineEdit *amountInput;
    QLabel *errorLabel;
};

#endif