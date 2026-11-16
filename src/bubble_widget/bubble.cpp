#include "bubble.h"
#include "transactionwidget.h"

#include <QPainter>
#include <QMouseEvent>
#include <QPixmap>
#include <QCoreApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QWindow>
#include <QApplication>

// Konstruktor bubble
Bubble::Bubble(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(60, 60);

    setWindowFlags(
        Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint |
        Qt::Tool
    );

    setAttribute(Qt::WA_TranslucentBackground);

    setCursor(Qt::OpenHandCursor);

    QScreen *screen = QGuiApplication::primaryScreen();

    if (screen) {
        QRect area = screen->availableGeometry();

        move(
            area.right() - width() - 25,
            area.top() + 100
        );
    }
}

// Menggambar bubble
void Bubble::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);

    painter.setRenderHint(QPainter::Antialiasing);

    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);

    painter.drawEllipse(rect());

    QString logoPath =
        QCoreApplication::applicationDirPath() + "/logo.png";

    QPixmap logo(logoPath);

    if (!logo.isNull()) {
        QPixmap scaledLogo = logo.scaled(
            44,
            44,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
        );

        int x = (width() - scaledLogo.width()) / 2;
        int y = (height() - scaledLogo.height()) / 2;

        painter.drawPixmap(x, y, scaledLogo);
    }
}

// Saat mouse ditekan
void Bubble::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {

        pressPosition = event->globalPosition().toPoint();

        dragging = false;

        setCursor(Qt::ClosedHandCursor);

        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

// Saat mouse digerakkan
void Bubble::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {

        QPoint currentPosition =
            event->globalPosition().toPoint();

        int distance =
            (currentPosition - pressPosition).manhattanLength();

        // Mulai drag jika mouse bergerak lebih dari 5 pixel
        if (!dragging && distance > 5) {

            if (windowHandle()) {

                bool success =
                    windowHandle()->startSystemMove();

                if (success) {
                    dragging = true;
                }
            }
        }

        event->accept();
        return;
    }

    QWidget::mouseMoveEvent(event);
}

// Saat mouse dilepaskan
void Bubble::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {

        setCursor(Qt::OpenHandCursor);

        // Jika tidak terjadi drag, anggap sebagai klik
        if (!dragging) {
            toggleMiniWindow();
        }

        dragging = false;

        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

// Membuka panel jika belum terbuka
void Bubble::openPanel()
{
    // Sudah terbuka: tidak perlu membuat lagi.
    if (miniWindow && miniWindow->isVisible()) {
        return;
    }

    // Bubble dijadikan "induk" supaya popup punya pegangan di Wayland.
    TransactionWidget *window = new TransactionWidget(this);

    miniWindow = window;

    window->showNextTo(this);
}

// Membuka dan menutup panel saat bubble diklik
void Bubble::toggleMiniWindow()
{
    // Jika panel sedang terbuka, tutup
    if (miniWindow && miniWindow->isVisible()) {
        miniWindow->close();
        return;
    }

    openPanel();
}