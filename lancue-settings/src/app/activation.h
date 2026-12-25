#pragma once

#include <optional>

#include <QLocalServer>
#include <QObject>
#include <QPoint>

namespace lancue::settings_ui {

// Lets a second `lancue-settings` launch (a tray click while the window is
// already open) pass its click position to the running one instead of
// opening another window.
class ActivationServer : public QObject {
    Q_OBJECT

public:
    explicit ActivationServer(QObject* parent = nullptr);
    bool listen();

signals:
    void activated(const std::optional<QPoint>& anchor);
    // The tray's Quit: the whole app is closing.
    void quitRequested();

private:
    QLocalServer m_server;
};

// Sends `anchor` to the running instance. Asynchronous: runs the event loop
// until the data is flushed (or a short timeout), then returns.
void notifyRunningInstance(const std::optional<QPoint>& anchor);

// "x,y" from --anchor; nullopt when malformed.
std::optional<QPoint> parseAnchor(const QString& text);

} // namespace lancue::settings_ui
