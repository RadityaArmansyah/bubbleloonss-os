#include <QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <QTimer>
#include <QStringList>

#include "bubble.h"

// Header database milik tim. Dibaca saja, tidak diubah.
#include "../database/database.h"

// Nama saluran antar-program. Dipakai agar program kedua bisa
// menemukan bubble yang sudah berjalan.
static const QString SERVER_NAME = "bubbleloons-bubble";

int main(int argc, char *argv[])
{

    QApplication app(argc, argv);

    const bool openRequested = app.arguments().contains("--open");

    QLocalSocket socket;
    socket.connectToServer(SERVER_NAME);

    if (socket.waitForConnected(300)) {
        if (openRequested) {
            socket.write("open\n");
            socket.flush();
            socket.waitForBytesWritten(300);
        }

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
        qWarning("Saluran bubble tidak bisa dibuka, perintah --open dari luar tidak akan jalan.");
    }

    Bubble bubble;

    auto handleMessage = [&bubble](QLocalSocket *client) {
        if (client->readAll().contains("open")) {
            bubble.openPanel();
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

                QObject::connect(
                    client,
                    &QLocalSocket::readyRead,
                    client,
                    [client, handleMessage]() {
                        handleMessage(client);
                    }
                );

                QObject::connect(
                    client,
                    &QLocalSocket::disconnected,
                    client,
                    &QObject::deleteLater
                );
            }
        }
    );

    bubble.show();

    if (openRequested) {
        QTimer::singleShot(0, &bubble, [&bubble]() {
            bubble.openPanel();
        });
    }

    int result = app.exec();

    closeDatabase();

    return result;
}