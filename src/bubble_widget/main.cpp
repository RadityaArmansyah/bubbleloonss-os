#include <QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <QTimer>
#include <QStringList>

#include "bubble.h"
#include "mainwindow.h"
#include "../database/database.h"

static const QString SERVER_NAME = "bubbleloons-bubble";

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    const bool openRequested = app.arguments().contains("--open");
    const bool desktopRequested = app.arguments().contains("--desktop");

    QLocalSocket socket;
    socket.connectToServer(SERVER_NAME);

    if (socket.waitForConnected(300)) {
        if (desktopRequested) {
            socket.write("desktop\n");
        } else if (openRequested) {
            socket.write("open\n");
        } else {
            socket.write("bubble\n");
        }
        socket.flush();
        socket.waitForBytesWritten(300);
        socket.disconnectFromServer();
        return 0;
    }

    if (!openDatabase(getDatabasePath())) {
        QMessageBox::critical(
            nullptr,
            "Bubbleloons",
            "Database bubbleloons.db tidak bisa dibuka."
        );
        return 1;
    }

    QLocalServer::removeServer(SERVER_NAME);
    QLocalServer server;
    if (!server.listen(SERVER_NAME)) {
        qWarning("Saluran bubble tidak bisa dibuka.");
    }

    Bubble bubble;
    MainWindow mainWindow;

    QObject::connect(&bubble, &Bubble::openDesktopRequested, &mainWindow, [&mainWindow]() {
        mainWindow.refreshData();
        mainWindow.show();
        mainWindow.raise();
        mainWindow.activateWindow();
    });

    QObject::connect(&mainWindow, &MainWindow::switchToBubbleRequested, &bubble, [&bubble]() {
        bubble.show();
        bubble.raise();
        bubble.activateWindow();
    });

    auto handleMessage = [&bubble, &mainWindow](QLocalSocket *client) {
        QByteArray data = client->readAll();
        if (data.contains("desktop")) {
            mainWindow.refreshData();
            mainWindow.show();
            mainWindow.raise();
            mainWindow.activateWindow();
        } else if (data.contains("open")) {
            bubble.show();
            bubble.openPanel();
        } else if (data.contains("bubble")) {
            bubble.show();
        }
    };

    QObject::connect(
        &server,
        &QLocalServer::newConnection,
        &bubble,
        [&server, handleMessage]() {
            while (QLocalSocket *client = server.nextPendingConnection()) {
                if (client->bytesAvailable() > 0) {
                    handleMessage(client);
                }
                QObject::connect(client, &QLocalSocket::readyRead, client, [client, handleMessage]() {
                    handleMessage(client);
                });
                QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            }
        }
    );

    bubble.show();

    if (desktopRequested) {
        QTimer::singleShot(0, &mainWindow, [&mainWindow]() {
            mainWindow.refreshData();
            mainWindow.show();
            mainWindow.raise();
            mainWindow.activateWindow();
        });
    } else if (openRequested) {
        QTimer::singleShot(0, &bubble, [&bubble]() {
            bubble.openPanel();
        });
    }

    int result = app.exec();
    closeDatabase();
    return result;
}
