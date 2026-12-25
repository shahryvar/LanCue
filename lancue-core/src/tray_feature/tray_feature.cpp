#include "tray_feature/tray_feature.h"

#include <QApplication>
#include <QCursor>
#include <QTimer>

#include "corelib/eventbus/event_bus.h"
#include "corelib/i18n/language.h"
#include "corelib/logging/logger.h"
#include "lancueui/app_icon.h"
#include "tray_feature/settings_launcher.h"

namespace lancue {

namespace {
constexpr int kQuitDelayMs = 500;
} // namespace

TrayFeature::TrayFeature(EventBus& eventBus, settings::SettingsManager& settingsManager)
    : m_eventBus(eventBus), m_settingsManager(settingsManager) {}

TrayFeature::~TrayFeature() = default;

bool TrayFeature::start() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        // Common on a bare Linux session (no StatusNotifier host) and on CI.
        // The daemon is still useful without a tray, so this isn't an error.
        logWarning(QStringLiteral("TrayFeature: no system tray available, running without a tray icon."));
        return true;
    }

    m_menu = std::make_unique<QMenu>();
    m_openAction = m_menu->addAction(QString());
    // The action a plain click on the icon takes is shown in bold, as menus do.
    QFont openFont = m_openAction->font();
    openFont.setBold(true);
    m_openAction->setFont(openFont);
    m_menu->addSeparator();
    // Two switches worth reaching without opening the window: the same
    // settings as the Notifications and Cursor pages, so the two stay in step.
    m_notificationsAction = m_menu->addAction(QString());
    m_notificationsAction->setCheckable(true);
    m_followerAction = m_menu->addAction(QString());
    m_followerAction->setCheckable(true);
    m_menu->addSeparator();
    m_quitAction = m_menu->addAction(QString());

    QObject::connect(m_notificationsAction, &QAction::triggered, m_menu.get(),
                     [this](bool checked) {
                         m_settingsManager.setToastEnabled(checked);
                         m_settingsManager.save();
                     });
    QObject::connect(m_followerAction, &QAction::triggered, m_menu.get(),
                     [this](bool checked) {
                         m_settingsManager.setFollowerEnabled(checked);
                         m_settingsManager.save();
                     });

    // The anchor is read when the action fires: the cursor is then on the
    // menu item, right next to the tray icon.
    QObject::connect(m_openAction, &QAction::triggered, m_menu.get(), []() {
        launchSettings(QCursor::pos());
    });
    QObject::connect(m_quitAction, &QAction::triggered, m_menu.get(), []() {
        requestSettingsQuit();
        // Keep serving IPC for a moment so the window can save first.
        QTimer::singleShot(kQuitDelayMs, qApp, &QCoreApplication::quit);
    });

    m_tray = std::make_unique<QSystemTrayIcon>(ui::makeAppIcon());
    m_tray->setContextMenu(m_menu.get());
    QObject::connect(m_tray.get(), &QSystemTrayIcon::activated, m_menu.get(), [this](QSystemTrayIcon::ActivationReason r) {
        onActivated(r);
    });

    retranslate();

    // The language and the two switches are what the menu shows; follow them
    // when they change from the settings window, the CLI or a reset.
    m_eventBus.subscribe(EventType::SettingsChanged, [this](const Event& event) {
        if (event.data.toString() == QString::fromUtf8(settings::kFieldAppLanguage)) {
            retranslate();
        }
        refreshChecks();
    });

    m_tray->show();
    logInfo(QStringLiteral("TrayFeature: started."));
    return true;
}

void TrayFeature::stop() {
    if (m_tray) {
        m_tray->hide();
    }
}

void TrayFeature::onEvent(const Event&) {}

void TrayFeature::retranslate() {
    const i18n::AppLanguage language = i18n::fromCode(m_settingsManager.current().appLanguage);
    m_openAction->setText(i18n::trayOpenSettingsText(language));
    m_notificationsAction->setText(i18n::trayShowNotificationsText(language));
    m_followerAction->setText(i18n::trayShowCursorFollowerText(language));
    m_quitAction->setText(i18n::trayQuitText(language));
    refreshChecks();
    m_tray->setToolTip(i18n::trayTooltipText(language));
    m_menu->setLayoutDirection(i18n::directionFor(language) == i18n::LayoutDirection::RightToLeft ? Qt::RightToLeft
                                                                                                  : Qt::LeftToRight);
}

void TrayFeature::refreshChecks() {
    const settings::Settings& current = m_settingsManager.current();
    m_notificationsAction->setChecked(current.toastEnabled);
    m_followerAction->setChecked(current.followerEnabled);
}

void TrayFeature::onActivated(QSystemTrayIcon::ActivationReason reason) {
    // Trigger is a left click on Windows and most Linux trays; macOS shows
    // the menu for it instead and never delivers it.
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        launchSettings(QCursor::pos());
    }
}

} // namespace lancue
