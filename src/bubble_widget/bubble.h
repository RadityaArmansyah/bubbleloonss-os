#ifndef BUBBLE_H
#define BUBBLE_H

#include <QWidget>
#include <QPointer>
#include <QPoint>

class QMouseEvent;
class QPaintEvent;
class QContextMenuEvent;

class Bubble : public QWidget
{
    Q_OBJECT

public:
    explicit Bubble(QWidget *parent = nullptr);

    void openPanel();

signals:
    void openDesktopRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    QPoint pressPosition;
    bool dragging = false;
    QPointer<QWidget> miniWindow;

    void toggleMiniWindow();
};

#endif
