#include "app/settings_client.h"

#include <QCoreApplication>

#include <vector>

#include "corelib/ipc/message_types.h"
#include "corelib/logging/logger.h"

namespace lancue::settings_ui {

namespace {
constexpr int kReconnectMs = 2000;
constexpr int kAutosaveMs = 400;
constexpr int kQuitFlushTimeoutMs = 1500;
} // namespace

SettingsClient::SettingsClient(QObject* parent) : QObject(parent), m_client(this), m_settings(settings::defaultSettings()) {
    m_clock.start();
    m_reconnectTimer.setSingleShot(true);
    m_reconnectTimer.setInterval(kReconnectMs);
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(kAutosaveMs);

    connect(&m_client, &ipc::IpcClient::connected, this, &SettingsClient::onConnected);
    connect(&m_client, &ipc::IpcClient::replyReceived, this, &SettingsClient::onReply);
    connect(&m_client, &ipc::IpcClient::connectionFailed, this, &SettingsClient::onLinkDown);
    connect(&m_client, &ipc::IpcClient::disconnected, this, &SettingsClient::onLinkDown);
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this]() {
        setConnectionState(ConnectionState::Connecting);
        m_client.connectToServer();
    });
    connect(&m_saveTimer, &QTimer::timeout, this, &SettingsClient::sendSave);
}

SettingsClient::~SettingsClient() {
    // The socket is a child object, so it is deleted after this class's own
    // members (the timers). Closing it emits `disconnected`, whose slot uses
    // those timers: cut the connection to this object before any member goes.
    QObject::disconnect(&m_client, nullptr, this, nullptr);
    m_reconnectTimer.stop();
    m_saveTimer.stop();
}

void SettingsClient::start() {
    setConnectionState(ConnectionState::Connecting);
    m_client.connectToServer();
}

void SettingsClient::setConnectionState(ConnectionState state) {
    if (state == m_connectionState) {
        return;
    }
    m_connectionState = state;
    emit connectionStateChanged();
}

void SettingsClient::setSaveState(SaveState state) {
    if (state == m_saveState) {
        return;
    }
    m_saveState = state;
    emit saveStateChanged();
}

void SettingsClient::onConnected() {
    setConnectionState(ConnectionState::Connected);
    requestSettings();
}

void SettingsClient::onLinkDown() {
    // connectionFailed and disconnected can both fire for one drop.
    std::vector<ReplyHandler> waiting;
    if (m_inFlightHandler) {
        waiting.push_back(std::move(m_inFlightHandler));
    }
    for (Pending& pending : m_queue) {
        if (pending.onReply) {
            waiting.push_back(std::move(pending.onReply));
        }
    }
    m_queue.clear();
    m_inFlight = false;
    m_inFlightHandler = {};
    if (m_connectionState != ConnectionState::Disconnected) {
        setConnectionState(ConnectionState::Disconnected);
    }
    // Anyone waiting on a reply (a shortcut being checked) hears it failed.
    ipc::Message lost;
    lost.type = ipc::kError;
    lost.payload = {{"reason", "connection lost"}, {"code", "offline"}};
    for (const ReplyHandler& handler : waiting) {
        handler(lost);
    }
    if (m_quitRequested) {
        QCoreApplication::quit();
        return;
    }
    if (!m_reconnectTimer.isActive()) {
        m_reconnectTimer.start();
    }
}

void SettingsClient::requestSettings() {
    enqueue(ipc::kGetSettings, nlohmann::json::object(), [this](const ipc::Message& reply) {
        const auto parsed = settings::fromJson(reply.payload);
        if (!parsed) {
            logError(QStringLiteral("SettingsClient: lancue-core sent settings this window can't read."));
            return;
        }
        m_settings = *parsed;
        m_hasSettings = true;
        emit settingsReceived();
        emit settingsChanged();
    });
}

void SettingsClient::enqueue(const char* type, nlohmann::json payload, ReplyHandler onReply, const QString& coalesceKey) {
    if (m_connectionState != ConnectionState::Connected) {
        return;
    }
    if (!coalesceKey.isEmpty()) {
        for (Pending& waiting : m_queue) {
            if (waiting.coalesceKey == coalesceKey) {
                waiting.message.payload = std::move(payload);
                return;
            }
        }
    }
    Pending pending;
    pending.message.type = type;
    pending.message.payload = std::move(payload);
    pending.onReply = std::move(onReply);
    pending.coalesceKey = coalesceKey;
    m_queue.push_back(std::move(pending));
    pump();
}

void SettingsClient::pump() {
    if (m_inFlight || m_queue.empty() || !m_client.isConnected()) {
        return;
    }
    Pending next = std::move(m_queue.front());
    m_queue.pop_front();
    m_inFlight = true;
    m_inFlightHandler = std::move(next.onReply);
    m_client.send(next.message);
}

void SettingsClient::onReply(const ipc::Message& reply) {
    ReplyHandler handler = std::move(m_inFlightHandler);
    m_inFlightHandler = {};
    m_inFlight = false;

    if (reply.type == ipc::kError) {
        logWarning(QStringLiteral("SettingsClient: lancue-core rejected a request: %1")
                       .arg(QString::fromStdString(reply.payload.value("reason", std::string("no reason given")))));
    }
    if (handler) {
        handler(reply);
    }
    pump();
    finishQuitIfIdle();
}

void SettingsClient::sendChange(const char* type, nlohmann::json payload, const QString& coalesceKey) {
    enqueue(
        type, std::move(payload),
        [this](const ipc::Message& reply) {
            if (reply.type == ipc::kError) {
                requestSettings(); // the daemon refused it: show what it really holds
            }
        },
        coalesceKey);
    scheduleSave();
    emit settingsChanged();
}

void SettingsClient::record(const QString& key, std::function<void()> undo, std::function<void()> redo) {
    m_undo.record(key, std::move(undo), std::move(redo), m_clock.elapsed());
    emit undoStateChanged();
}

template <class T, class Apply>
void SettingsClient::change(const QString& key, const T& current, const T& value, Apply apply) {
    if (current == value) {
        return;
    }
    const T old = current;
    apply(value);
    record(key, [apply, old]() { apply(old); }, [apply, value]() { apply(value); });
}

void SettingsClient::applyLanguage(const QString& code) {
    m_settings.appLanguage = code;
    emit appLanguageChanged();
    sendChange(ipc::kSetAppLanguage, {{"language", code.toStdString()}}, QStringLiteral("language"));
}

void SettingsClient::applyTheme(const QString& code) {
    m_settings.appThemeMode = code;
    emit appThemeModeChanged();
    sendChange(ipc::kSetAppThemeMode, {{"mode", code.toStdString()}}, QStringLiteral("theme"));
}

void SettingsClient::applyCloseAction(const QString& v) {
    m_settings.closeAction = v;
    sendChange(ipc::kSetCloseAction, {{"action", v.toStdString()}}, QStringLiteral("closeAction"));
}

void SettingsClient::applyUpdateInterval(const QString& v) {
    m_settings.updateCheckInterval = v;
    sendChange(ipc::kSetUpdateCheckInterval, {{"interval", v.toStdString()}}, QStringLiteral("updateInterval"));
}

void SettingsClient::applyUpdateAutoInstall(bool v) {
    m_settings.updateAutoInstall = v;
    sendChange(ipc::kSetUpdateAutoInstall, {{"enabled", v}}, QStringLiteral("updateAutoInstall"));
}

void SettingsClient::applyToastEnabled(bool v) {
    m_settings.toastEnabled = v;
    sendChange(ipc::kSetToastEnabled, {{"enabled", v}}, QStringLiteral("toastEnabled"));
}

void SettingsClient::applyToastDuration(int v) {
    m_settings.toastDurationMs = v;
    sendChange(ipc::kSetToastDuration, {{"durationMs", v}}, QStringLiteral("toastDuration"));
}

void SettingsClient::applyToastOpacity(int v) {
    m_settings.toastOpacityPercent = v;
    sendChange(ipc::kSetToastOpacityPercent, {{"percent", v}}, QStringLiteral("toastOpacity"));
}

void SettingsClient::applyToastPosition(const QString& v) {
    m_settings.toastPosition = v;
    sendChange(ipc::kSetToastPosition, {{"position", v.toStdString()}}, QStringLiteral("toastPosition"));
}

void SettingsClient::applyToastMonitorMode(const QString& v) {
    m_settings.toastMonitorMode = v;
    sendChange(ipc::kSetToastMonitorMode, {{"mode", v.toStdString()}}, QStringLiteral("toastMonitorMode"));
}

void SettingsClient::applyToastMonitorIndex(int v) {
    m_settings.toastMonitorIndex = v;
    sendChange(ipc::kSetToastMonitorIndex, {{"index", v}}, QStringLiteral("toastMonitorIndex"));
}

void SettingsClient::applyFollowerEnabled(bool v) {
    m_settings.followerEnabled = v;
    sendChange(ipc::kSetFollowerEnabled, {{"enabled", v}}, QStringLiteral("followerEnabled"));
}

void SettingsClient::applyFollowerDuration(int v) {
    m_settings.followerDurationMs = v;
    sendChange(ipc::kSetFollowerDuration, {{"durationMs", v}}, QStringLiteral("followerDuration"));
}

void SettingsClient::applyFollowerOpacity(int v) {
    m_settings.followerOpacityPercent = v;
    sendChange(ipc::kSetFollowerOpacityPercent, {{"percent", v}}, QStringLiteral("followerOpacity"));
}

void SettingsClient::applyLayoutColor(const QString& layoutId, int swatch) {
    if (swatch == 0) {
        m_settings.layoutColorAssignments.remove(layoutId);
    } else {
        m_settings.layoutColorAssignments.insert(layoutId, swatch);
    }
    sendChange(ipc::kSetLayoutColorAssignment, {{"layoutId", layoutId.toStdString()}, {"swatchIndex", swatch}},
               QStringLiteral("layoutColor:") + layoutId);
}

void SettingsClient::setAppLanguage(const QString& code) {
    change(QStringLiteral("language"), m_settings.appLanguage, code, [this](const QString& v) { applyLanguage(v); });
}

void SettingsClient::setAppThemeMode(const QString& code) {
    change(QStringLiteral("theme"), m_settings.appThemeMode, code, [this](const QString& v) { applyTheme(v); });
}

void SettingsClient::setCloseAction(const QString& code) {
    change(QStringLiteral("closeAction"), m_settings.closeAction, code, [this](const QString& v) { applyCloseAction(v); });
}

void SettingsClient::setUpdateCheckInterval(const QString& code) {
    change(QStringLiteral("updateInterval"), m_settings.updateCheckInterval, code,
           [this](const QString& v) { applyUpdateInterval(v); });
}

void SettingsClient::setUpdateAutoInstall(bool enabled) {
    change(QStringLiteral("updateAutoInstall"), m_settings.updateAutoInstall, enabled,
           [this](bool v) { applyUpdateAutoInstall(v); });
}

void SettingsClient::setToastEnabled(bool enabled) {
    change(QStringLiteral("toastEnabled"), m_settings.toastEnabled, enabled, [this](bool v) { applyToastEnabled(v); });
}

void SettingsClient::setToastDurationMs(int durationMs) {
    change(QStringLiteral("toastDuration"), m_settings.toastDurationMs, durationMs,
           [this](int v) { applyToastDuration(v); });
}

void SettingsClient::setToastOpacityPercent(int percent) {
    change(QStringLiteral("toastOpacity"), m_settings.toastOpacityPercent, percent,
           [this](int v) { applyToastOpacity(v); });
}

void SettingsClient::setToastPosition(const QString& code) {
    change(QStringLiteral("toastPosition"), m_settings.toastPosition, code,
           [this](const QString& v) { applyToastPosition(v); });
}

void SettingsClient::setToastMonitorMode(const QString& code) {
    change(QStringLiteral("toastMonitorMode"), m_settings.toastMonitorMode, code,
           [this](const QString& v) { applyToastMonitorMode(v); });
}

void SettingsClient::setToastMonitorIndex(int index) {
    change(QStringLiteral("toastMonitorIndex"), m_settings.toastMonitorIndex, index,
           [this](int v) { applyToastMonitorIndex(v); });
}

void SettingsClient::setFollowerEnabled(bool enabled) {
    change(QStringLiteral("followerEnabled"), m_settings.followerEnabled, enabled,
           [this](bool v) { applyFollowerEnabled(v); });
}

void SettingsClient::setFollowerDurationMs(int durationMs) {
    change(QStringLiteral("followerDuration"), m_settings.followerDurationMs, durationMs,
           [this](int v) { applyFollowerDuration(v); });
}

void SettingsClient::setFollowerOpacityPercent(int percent) {
    change(QStringLiteral("followerOpacity"), m_settings.followerOpacityPercent, percent,
           [this](int v) { applyFollowerOpacity(v); });
}

void SettingsClient::setLayoutColor(const QString& layoutId, int swatch) {
    const int current = m_settings.layoutColorAssignments.value(layoutId, 0);
    change(QStringLiteral("layoutColor:") + layoutId, current, swatch,
           [this, layoutId](int v) { applyLayoutColor(layoutId, v); });
}

SettingsClient::Basics SettingsClient::basicsOf(const settings::Settings& s) {
    return Basics{s.appLanguage,      s.appThemeMode,        s.toastEnabled,        s.toastDurationMs,
                  s.toastOpacityPercent, s.toastPosition,    s.toastMonitorMode,    s.toastMonitorIndex,
                  s.followerEnabled,  s.followerDurationMs,  s.followerOpacityPercent};
}

SettingsClient::Basics SettingsClient::basics() const {
    return basicsOf(m_settings);
}

void SettingsClient::applyBasics(const Basics& b) {
    const Basics now = basics();
    if (now.language != b.language) applyLanguage(b.language);
    if (now.theme != b.theme) applyTheme(b.theme);
    if (now.toastEnabled != b.toastEnabled) applyToastEnabled(b.toastEnabled);
    if (now.toastDurationMs != b.toastDurationMs) applyToastDuration(b.toastDurationMs);
    if (now.toastOpacityPercent != b.toastOpacityPercent) applyToastOpacity(b.toastOpacityPercent);
    if (now.toastPosition != b.toastPosition) applyToastPosition(b.toastPosition);
    if (now.toastMonitorMode != b.toastMonitorMode) applyToastMonitorMode(b.toastMonitorMode);
    if (now.toastMonitorIndex != b.toastMonitorIndex) applyToastMonitorIndex(b.toastMonitorIndex);
    if (now.followerEnabled != b.followerEnabled) applyFollowerEnabled(b.followerEnabled);
    if (now.followerDurationMs != b.followerDurationMs) applyFollowerDuration(b.followerDurationMs);
    if (now.followerOpacityPercent != b.followerOpacityPercent) applyFollowerOpacity(b.followerOpacityPercent);
}

void SettingsClient::resetToDefaults() {
    const Basics before = basics();
    const Basics after = basicsOf(settings::defaultSettings());
    if (before == after || m_connectionState != ConnectionState::Connected) {
        return;
    }
    applyBasics(after);
    // One step, never merged with another change.
    record(QString(), [this, before]() { applyBasics(before); }, [this, after]() { applyBasics(after); });
    emit defaultsRestored();
}

void SettingsClient::sendHotkey(const QString& id, const settings::HotkeyBinding& binding, HotkeyResult done) {
    if (m_connectionState != ConnectionState::Connected) {
        if (done) {
            done(QStringLiteral("offline"));
        }
        return;
    }
    enqueue(ipc::kSetHotkey,
            {{"id", id.toStdString()}, {"modifiers", binding.modifiers}, {"key", binding.key}},
            [this, id, binding, done](const ipc::Message& reply) {
                QString failure;
                if (reply.type == ipc::kError) {
                    failure = QString::fromStdString(reply.payload.value("code", std::string("error")));
                } else {
                    m_settings.hotkeys.insert(id, binding);
                    scheduleSave();
                    emit settingsChanged();
                }
                if (done) {
                    done(failure);
                }
            });
}

void SettingsClient::setHotkey(const QString& id, const settings::HotkeyBinding& binding, HotkeyResult done) {
    const auto previous = m_settings.hotkeys.constFind(id);
    const bool hadPrevious = previous != m_settings.hotkeys.constEnd();
    const settings::HotkeyBinding old = hadPrevious ? *previous : settings::HotkeyBinding{};
    if (hadPrevious && old == binding) {
        if (done) {
            done(QString());
        }
        return;
    }
    sendHotkey(id, binding, [this, id, binding, old, hadPrevious, done](const QString& failure) {
        // Only a replaced shortcut can be undone: "no shortcut" can't be
        // stored (the settings loader refills every missing id with its default).
        if (failure.isEmpty() && hadPrevious) {
            // Undo goes back through the same checked path; if the old
            // combination is taken by now, resync instead of pretending.
            const auto resyncOnFailure = [this](const QString& f) {
                if (!f.isEmpty()) {
                    requestSettings();
                }
            };
            record(
                QString(), [this, id, old, resyncOnFailure]() { sendHotkey(id, old, resyncOnFailure); },
                [this, id, binding, resyncOnFailure]() { sendHotkey(id, binding, resyncOnFailure); });
        }
        if (done) {
            done(failure);
        }
    });
}

bool SettingsClient::canUndo() const {
    return m_connectionState == ConnectionState::Connected && m_undo.canUndo();
}

bool SettingsClient::canRedo() const {
    return m_connectionState == ConnectionState::Connected && m_undo.canRedo();
}

void SettingsClient::undo() {
    if (canUndo() && m_undo.undo()) {
        emit undoStateChanged();
    }
}

void SettingsClient::redo() {
    if (canRedo() && m_undo.redo()) {
        emit undoStateChanged();
    }
}

void SettingsClient::requestInstalledLayouts(std::function<void(const QStringList&)> done) {
    enqueue(ipc::kGetInstalledLayouts, nlohmann::json::object(), [done](const ipc::Message& reply) {
        QStringList layouts;
        if (reply.type != ipc::kError && reply.payload.contains("layouts") && reply.payload["layouts"].is_array()) {
            for (const auto& item : reply.payload["layouts"]) {
                if (item.is_string()) {
                    layouts.append(QString::fromStdString(item.get<std::string>()));
                }
            }
        }
        if (done) {
            done(layouts);
        }
    });
}

void SettingsClient::shutdownCore() {
    // After this the connection drops; the reconnect timer keeps trying, so
    // the window shows "not running" and offers Start.
    enqueue(ipc::kShutdown, nlohmann::json::object());
}

void SettingsClient::requestPreview(bool follower) {
    enqueue(follower ? ipc::kPreviewFollower : ipc::kPreviewToast, nlohmann::json::object());
}

void SettingsClient::retrySave() {
    if (m_saveState == SaveState::Failed) {
        m_retriedSave = false;
        sendSave();
    }
}

void SettingsClient::scheduleSave() {
    m_retriedSave = false;
    setSaveState(SaveState::Pending);
    m_saveTimer.start();
}

void SettingsClient::sendSave() {
    setSaveState(SaveState::Saving);
    enqueue(ipc::kSaveSettings, nlohmann::json::object(), [this](const ipc::Message& reply) {
        if (reply.type != ipc::kError) {
            setSaveState(SaveState::Idle);
            return;
        }
        setSaveState(SaveState::Failed);
        if (!m_retriedSave) {
            // One automatic retry after 2s, then the failure stays visible.
            m_retriedSave = true;
            QTimer::singleShot(kReconnectMs, this, [this]() {
                if (m_saveState == SaveState::Failed) {
                    sendSave();
                }
            });
        }
    });
}

void SettingsClient::flushAndQuit() {
    m_quitRequested = true;
    if (m_connectionState != ConnectionState::Connected) {
        QCoreApplication::quit();
        return;
    }
    if (m_saveTimer.isActive()) {
        m_saveTimer.stop();
        sendSave();
    }
    // Never hang the exit on a stuck daemon.
    QTimer::singleShot(kQuitFlushTimeoutMs, qApp, &QCoreApplication::quit);
    finishQuitIfIdle();
}

void SettingsClient::finishQuitIfIdle() {
    if (m_quitRequested && !m_inFlight && m_queue.empty() && !m_saveTimer.isActive()) {
        QCoreApplication::quit();
    }
}

} // namespace lancue::settings_ui
