#pragma once

#include <deque>
#include <functional>

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include "corelib/ipc/ipc_client.h"
#include "corelib/settings/settings_schema.h"
#include "corelib/ui/undo_history.h"

namespace lancue::settings_ui {

enum class ConnectionState {
    Connecting,
    Connected,
    Disconnected,
};

enum class SaveState {
    Idle,
    Pending,
    Saving,
    Failed,
};

// The settings window's one connection to lancue-core. Keeps a local copy of
// the settings, applies each change to it at once (so the UI never waits on
// the daemon), sends the matching Set* message, and saves to disk 400ms after
// the last change. Requests go out one at a time: replies carry no request
// id, so the next one is only sent once the previous reply has arrived.
class SettingsClient : public QObject {
    Q_OBJECT

public:
    explicit SettingsClient(QObject* parent = nullptr);
    ~SettingsClient() override;

    // Connects, and keeps retrying every 2s while lancue-core is unreachable.
    void start();

    ConnectionState connectionState() const { return m_connectionState; }
    SaveState saveState() const { return m_saveState; }
    bool hasSettings() const { return m_hasSettings; }
    const settings::Settings& settings() const { return m_settings; }

    // Every setter below applies at once, tells lancue-core, schedules the
    // autosave and becomes an Undo step (quick changes to one setting merge).
    void setAppLanguage(const QString& code);
    void setAppThemeMode(const QString& code);
    void setCloseAction(const QString& code);          // "tray" | "quit"
    void setUpdateCheckInterval(const QString& code);  // "never" | "daily" | "weekly" | "monthly"
    void setUpdateAutoInstall(bool enabled);
    void setToastEnabled(bool enabled);
    void setToastDurationMs(int durationMs); // settings::kToastDurationPermanentMs = until closed
    void setToastOpacityPercent(int percent);
    void setToastPosition(const QString& code);
    void setToastMonitorMode(const QString& code);
    void setToastMonitorIndex(int index);
    void setFollowerEnabled(bool enabled);
    void setFollowerDurationMs(int durationMs);
    void setFollowerOpacityPercent(int percent);
    // swatch 1-8; 0 removes the layout's color.
    void setLayoutColor(const QString& layoutId, int swatch);

    // "" when the shortcut was registered and stored; otherwise a reason code:
    // "conflict" (another app owns it), "duplicate" (another LanCue shortcut
    // has it), "offline" (lost the connection) or "error". On failure nothing
    // changed.
    using HotkeyResult = std::function<void(const QString& failure)>;
    void setHotkey(const QString& id, const settings::HotkeyBinding& binding, HotkeyResult done);

    // Appearance, notification and cursor settings back to their defaults, as
    // one Undo step. Shortcuts, layout colors and conversion pairs are left
    // alone (they can't be reset atomically).
    void resetToDefaults();

    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

    // Layout ids installed on this machine; empty when the system can't say.
    void requestInstalledLayouts(std::function<void(const QStringList&)> done);
    // Asks lancue-core to exit (the settings window itself stays open).
    void shutdownCore();
    // Asks lancue-core to show the toast / the follower once.
    void requestPreview(bool follower);
    // Retries a failed save.
    void retrySave();

    // Writes any pending change to disk, then quits the application. Used
    // when the window closes, so a change made just before closing isn't lost.
    void flushAndQuit();

signals:
    void connectionStateChanged();
    void saveStateChanged();
    // The whole settings object was (re)loaded from lancue-core.
    void settingsReceived();
    // Any setting changed (by the user, by Undo, or because lancue-core sent
    // a fresh copy). Pages refresh from settings() on this.
    void settingsChanged();
    void undoStateChanged();
    void defaultsRestored();
    void appLanguageChanged();
    void appThemeModeChanged();

private:
    using ReplyHandler = std::function<void(const ipc::Message&)>;
    struct Pending {
        ipc::Message message;
        ReplyHandler onReply;
        // Not empty: a newer request with the same key replaces this one while
        // it still waits in the queue (a slider drag sends only its last value).
        QString coalesceKey;
    };

    // The fields Reset to defaults covers.
    struct Basics {
        QString language;
        QString theme;
        bool toastEnabled;
        int toastDurationMs;
        int toastOpacityPercent;
        QString toastPosition;
        QString toastMonitorMode;
        int toastMonitorIndex;
        bool followerEnabled;
        int followerDurationMs;
        int followerOpacityPercent;
        bool operator==(const Basics&) const = default;
    };
    Basics basics() const;
    static Basics basicsOf(const settings::Settings& s);
    void applyBasics(const Basics& b);

    void applyLanguage(const QString& code);
    void applyTheme(const QString& code);
    void applyCloseAction(const QString& v);
    void applyUpdateInterval(const QString& v);
    void applyUpdateAutoInstall(bool v);
    void applyToastEnabled(bool v);
    void applyToastDuration(int v);
    void applyToastOpacity(int v);
    void applyToastPosition(const QString& v);
    void applyToastMonitorMode(const QString& v);
    void applyToastMonitorIndex(int v);
    void applyFollowerEnabled(bool v);
    void applyFollowerDuration(int v);
    void applyFollowerOpacity(int v);
    void applyLayoutColor(const QString& layoutId, int swatch);

    // Sends a Set* message for a change already made to m_settings, then
    // schedules the autosave.
    void sendChange(const char* type, nlohmann::json payload, const QString& coalesceKey);
    void sendHotkey(const QString& id, const settings::HotkeyBinding& binding, HotkeyResult done);
    template <class T, class Apply>
    void change(const QString& key, const T& current, const T& value, Apply apply);
    void record(const QString& key, std::function<void()> undo, std::function<void()> redo);

    void enqueue(const char* type, nlohmann::json payload, ReplyHandler onReply = {}, const QString& coalesceKey = {});
    void pump();
    void onConnected();
    void onLinkDown();
    void onReply(const ipc::Message& reply);
    void requestSettings();
    void scheduleSave();
    void sendSave();
    void setConnectionState(ConnectionState state);
    void setSaveState(SaveState state);
    void finishQuitIfIdle();

    ipc::IpcClient m_client;
    settings::Settings m_settings;
    bool m_hasSettings = false;

    ConnectionState m_connectionState = ConnectionState::Connecting;
    SaveState m_saveState = SaveState::Idle;

    std::deque<Pending> m_queue;
    bool m_inFlight = false;
    ReplyHandler m_inFlightHandler;

    ui::UndoHistory m_undo;
    QElapsedTimer m_clock;

    QTimer m_reconnectTimer;
    QTimer m_saveTimer;
    bool m_retriedSave = false;
    bool m_quitRequested = false;
};

} // namespace lancue::settings_ui
