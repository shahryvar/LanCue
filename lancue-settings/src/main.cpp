#include <memory>
#include <optional>

#include <QApplication>
#include <QTimer>

#include "app/activation.h"
#include "app/core_process.h"
#include "app/settings_client.h"
#include "app/view_context.h"
#include "corelib/i18n/language.h"
#include "corelib/lifecycle/single_instance_guard.h"
#include "corelib/logging/logger.h"
#include "corelib/ui/app_theme_mode.h"
#include "lancueui/fonts.h"
#include "settings_window/settings_window.h"

using namespace lancue;
using namespace lancue::settings_ui;

namespace {

constexpr int kFirstPaintFallbackMs = 400;

// Reads `--anchor x,y` (set by the tray when it launches this process).
std::optional<QPoint> anchorFromArguments(const QStringList& arguments) {
    const qsizetype at = arguments.indexOf(QStringLiteral("--anchor"));
    if (at < 0 || at + 1 >= arguments.size()) {
        return std::nullopt;
    }
    return parseAnchor(arguments.at(at + 1));
}

void applyLanguage(QApplication& app, UiContext& context, const QString& code) {
    const i18n::AppLanguage language = i18n::fromCode(code);
    // Direction first: widgets laid out after setLanguage() see the right one.
    app.setLayoutDirection(i18n::directionFor(language) == i18n::LayoutDirection::RightToLeft ? Qt::RightToLeft
                                                                                              : Qt::LeftToRight);
    context.setLanguage(language);
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
#ifdef LANCUE_VERSION
    QCoreApplication::setApplicationVersion(QStringLiteral(LANCUE_VERSION));
#endif
    QApplication::setApplicationName(QStringLiteral("lancue-settings"));
    // The window closing must not end the process until the last change has
    // been saved; SettingsClient::flushAndQuit() ends it.
    QApplication::setQuitOnLastWindowClosed(false);

    Logger::init(QStringLiteral("lancue-settings"));

    const std::optional<QPoint> anchor = anchorFromArguments(app.arguments());

    SingleInstanceGuard guard(QStringLiteral("lancue-settings.lock"));
    if (!guard.tryAcquire()) {
        notifyRunningInstance(anchor);
        return 0;
    }

    ui::loadApplicationFonts();

    UiContext context;
    SettingsClient client;
    ActivationServer activation;
    if (!activation.listen()) {
        logWarning(QStringLiteral("lancue-settings: couldn't listen for a second launch."));
    }

    std::unique_ptr<SettingsWindow> window;
    const auto showWindow = [&]() {
        if (window) {
            return;
        }
        window = std::make_unique<SettingsWindow>(context, client);
        window->showNearTaskbar(anchor);
    };

    QObject::connect(&client, &SettingsClient::settingsReceived, &app, [&]() {
        applyLanguage(app, context, client.settings().appLanguage);
        context.theme().setMode(ui::fromCode(client.settings().appThemeMode));
        showWindow();
    });
    QObject::connect(&client, &SettingsClient::appLanguageChanged, &app,
                     [&]() { applyLanguage(app, context, client.settings().appLanguage); });
    QObject::connect(&client, &SettingsClient::appThemeModeChanged, &app,
                     [&]() { context.theme().setMode(ui::fromCode(client.settings().appThemeMode)); });
    QObject::connect(&activation, &ActivationServer::activated, &app, [&](const std::optional<QPoint>&) {
        if (window) {
            window->bringToFront();
        }
    });

    QObject::connect(&activation, &ActivationServer::quitRequested, &client, &SettingsClient::flushAndQuit);

    // The window waits for the first reply so it opens already in the right
    // language and direction; if lancue-core is slow or not running, it opens
    // with defaults anyway and corrects itself when settings arrive.
    QTimer::singleShot(kFirstPaintFallbackMs, &app, showWindow);

    // Run on its own (from the Start menu, say), the window needs lancue-core:
    // if the first connection finds nobody there, start it once in the
    // background; the client keeps retrying and connects when it is up. Only
    // once per run, so turning the service off from the window stays off.
    bool triedToStartCore = false;
    QObject::connect(&client, &SettingsClient::connectionStateChanged, &app, [&]() {
        // Once connected, a lost connection means lancue-core was quit on
        // purpose (or died): don't bring it back behind the user's back.
        if (client.connectionState() == ConnectionState::Connected) {
            triedToStartCore = true;
        }
        if (!triedToStartCore && client.connectionState() == ConnectionState::Disconnected) {
            triedToStartCore = true;
            if (!startCoreProcess()) {
                logWarning(QStringLiteral("lancue-settings: lancue-core isn't running and couldn't be started."));
            }
        }
    });

    client.start();
    return app.exec();
}
