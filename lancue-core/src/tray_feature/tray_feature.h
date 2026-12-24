#pragma once

#include <memory>

#include <QAction>
#include <QMenu>
#include <QSystemTrayIcon>

#include "corelib/settings/settings_manager.h"
#include "feature.h"

namespace lancue {

class EventBus;

// The tray icon and its menu (open settings, two on/off switches, quit). It lives in the daemon
// rather than in lancue-settings: the settings process exits when its window
// closes (§2.1), so it can't own something that must stay on screen.
class TrayFeature final : public IFeature {
public:
    TrayFeature(EventBus& eventBus, settings::SettingsManager& settingsManager);
    ~TrayFeature() override;

    bool start() override;
    void stop() override;
    void onEvent(const Event& event) override;

private:
    void retranslate();
    void refreshChecks();
    void onActivated(QSystemTrayIcon::ActivationReason reason);

    EventBus& m_eventBus;
    settings::SettingsManager& m_settingsManager;

    std::unique_ptr<QMenu> m_menu;
    std::unique_ptr<QSystemTrayIcon> m_tray;
    QAction* m_openAction = nullptr;
    QAction* m_notificationsAction = nullptr;
    QAction* m_followerAction = nullptr;
    QAction* m_quitAction = nullptr;
};

} // namespace lancue
