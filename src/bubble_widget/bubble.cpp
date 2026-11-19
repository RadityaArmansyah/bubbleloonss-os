#include "bubble.h"
#include "transactionwidget.h"

#include <QPainter>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QMenu>
#include <QPixmap>
#include <QCoreApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QWindow>
#include <QApplication>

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

void Bubble::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(rect());

    QString logoPath = QCoreApplication::applicationDirPath() + "/logo.png";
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

void Bubble::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        QPoint currentPosition = event->globalPosition().toPoint();
        int distance = (currentPosition - pressPosition).manhattanLength();

        if (!dragging && distance > 5) {
            if (windowHandle()) {
                bool success = windowHandle()->startSystemMove();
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

void Bubble::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setCursor(Qt::OpenHandCursor);

        if (!dragging) {
            toggleMiniWindow();
        }

        dragging = false;
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void Bubble::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    menu.setStyleSheet(
        "QMenu { background-color: #0F3D3A; color: #F5DABF; border: 1px solid #266A65; border-radius: 8px; padding: 4px; }"
        "QMenu::item { padding: 6px 14px; border-radius: 6px; }"
        "QMenu::item:selected { background-color: #6C151E; color: #F5DABF; }"
    );

    QAction *actDesktop = menu.addAction("Buka Dashboard Desktop");
    QAction *actPanel = menu.addAction("Buka Panel Cepat");

    QAction *chosen = menu.exec(event->globalPos());
    if (chosen == actDesktop) {
        if (miniWindow && miniWindow->isVisible()) {
            miniWindow->close();
        }
        emit openDesktopRequested();
    } else if (chosen == actPanel) {
        openPanel();
    }
}

void Bubble::openPanel()
{
    if (miniWindow && miniWindow->isVisible()) {
        return;
    }

    TransactionWidget *window = new TransactionWidget(this);
    connect(window, &TransactionWidget::openDesktopRequested, this, [this, window]() {
        window->close();
        emit openDesktopRequested();
    });

    miniWindow = window;
    window->showNextTo(this);
}

void Bubble::toggleMiniWindow()
{
    if (miniWindow && miniWindow->isVisible()) {
        miniWindow->close();
        return;
    }

    openPanel();
}
