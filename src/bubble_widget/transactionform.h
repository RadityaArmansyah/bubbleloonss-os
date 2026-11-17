#ifndef TRANSACTIONFORM_H
#define TRANSACTIONFORM_H

#include <QWidget>
#include <QString>

class QLineEdit;
class QLabel;
class QComboBox;

class TransactionForm : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionForm(QWidget *parent = nullptr);

    void showError(const QString &message);

    void clearInput();

signals:
    void transactionSubmitted(long long amount,
                              const QString &category,
                              const QString &note);

    void cancelled();

private slots:
    void onSaveClicked();

private:
    QLineEdit *amountInput;
    QLineEdit *noteInput;
    QComboBox *categoryBox;
    QLabel *errorLabel;
};

#endif