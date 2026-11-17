#ifndef BUBBLE_H
#define BUBBLE_H

#include <QWidget>
#include <QPointer>
#include <QPoint>

class QMouseEvent;
class QPaintEvent;

class Bubble : public QWidget
{
public:
    explicit Bubble(QWidget *parent = nullptr);

    void openPanel();

protected:
    // Menggambar tampilan bubble
    void paintEvent(QPaintEvent *event) override;

    // Mengatur interaksi mouse
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    // Posisi mouse ketika tombol ditekan
    QPoint pressPosition;

    // Status apakah bubble sedang digeser
    bool dragging = false;

    // Menyimpan panel yang sedang terbuka
    QPointer<QWidget> miniWindow;

    // Membuka atau menutup panel
    void toggleMiniWindow();
};

#endif