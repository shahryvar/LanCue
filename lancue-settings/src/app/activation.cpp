#include "app/activation.h"

#include <QEventLoop>
#include <QLocalSocket>
#include <QTimer>

#include "corelib/ipc/socket_name.h"

namespace lancue::settings_ui {

namespace {

constexpr const char* kServerName = ipc::kSettingsActivationName;
constexpr int kHandOffTimeoutMs = 1000;

QString encode(const std::optional<QPoint>& anchor) {
    return anchor ? QStringLiteral("%1,%2\n").arg(anchor->x()).arg(anchor->y()) : QStringLiteral("\n");
}

} // namespace

std::optional<QPoint> parseAnchor(const QString& text) {
    const QStringList parts = text.trimmed().split(QLatin1Char(','));
    if (parts.size() != 2) {
        return std::nullopt;
    }
    bool okX = false;
    bool okY = false;
    const int x = parts[0].toInt(&okX);
    const int y = parts[1].toInt(&okY);
    if (!okX || !okY) {
        return std::nullopt;
    }
    return QPoint(x, y);
}

ActivationServer::ActivationServer(QObject* parent) : QObject(parent) {
    connect(&m_server, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket* socket = m_server.nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
                if (socket->canReadLine()) {
                    const QString line = QString::fromUtf8(socket->readLine()).trimmed();
                    if (line == QLatin1String(ipc::kSettingsQuitCommand)) {
                        emit quitRequested();
                    } else {
                        emit activated(parseAnchor(line));
                    }
                    socket->disconnectFromServer();
                }
            });
        }
    });
}

bool ActivationServer::listen() {
    // A crashed previous instance can leave its socket file behind on Unix.
    QLocalServer::removeServer(QString::fromLatin1(kServerName));
    return m_server.listen(QString::fromLatin1(kServerName));
}

void notifyRunningInstance(const std::optional<QPoint>& anchor) {
    QLocalSocket socket;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    QObject::connect(&socket, &QLocalSocket::connected, &socket, [&]() {
        socket.write(encode(anchor).toUtf8());
        socket.flush();
        socket.disconnectFromServer();
    });
    QObject::connect(&socket, &QLocalSocket::disconnected, &loop, &QEventLoop::quit);
    QObject::connect(&socket, &QLocalSocket::errorOccurred, &loop, &QEventLoop::quit);

    timeout.start(kHandOffTimeoutMs);
    socket.connectToServer(QString::fromLatin1(kServerName));
    loop.exec();
}

} // namespace lancue::settings_ui
