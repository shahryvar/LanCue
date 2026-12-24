#pragma once

#include <QLocalSocket>
#include <QObject>

#include "corelib/ipc/frame_reader.h"
#include "corelib/ipc/message.h"

namespace lancue::ipc {

// The lancue-settings side of the transport. Thin wrapper around
// QLocalSocket that adds the same length-prefixed framing IpcServer uses,
// so message.h's frame format is the only thing either side needs to agree
// on — the socket type itself is symmetric (a QLocalSocket connecting to a
// QLocalServer has no client-vs-server protocol difference beyond who
// calls listen() vs connectToServer()).
class IpcClient : public QObject {
    Q_OBJECT

public:
    explicit IpcClient(QObject* parent = nullptr);

    // Safe to call again after a failure or disconnect: any half-open
    // socket is dropped first.
    void connectToServer();
    void send(const Message& message);
    bool isConnected() const;

signals:
    void connected();
    void replyReceived(const Message& reply);
    void connectionFailed(const QString& reason);
    // The server went away after a successful connect (lancue-core quit or
    // crashed). Not emitted for a connect attempt that never succeeded —
    // that is connectionFailed().
    void disconnected();

private slots:
    void onReadyRead();

private:
    QLocalSocket m_socket;
    FrameReader m_reader;
};

} // namespace lancue::ipc
