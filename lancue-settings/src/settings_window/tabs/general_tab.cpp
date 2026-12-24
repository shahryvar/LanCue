#include <QFile>
#include <QVBoxLayout>

#include "app/core_process.h"
#include "corelib/platform/autostart.h"
#include "corelib/ui/app_theme_mode.h"
#include "corelib/ui/behavior_options.h"
#include "settings_window/controls/action_button.h"
#include "settings_window/controls/segmented.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/controls/toggle.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kGeneral = QStringLiteral("general");

// ---- General (the whole section is this one page) --------------------------

class GeneralPage : public QWidget {
public:
    explicit GeneralPage(PageContext& context) : m_context(context) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        auto* basics = new SettingsCard(m_context.ui, this);
        layout->addWidget(basics);
        m_language = new Segmented(m_context.ui);
        basics->addRow(new SettingRow(m_context.ui, m_context.controls,
                                      {kGeneral, QStringLiteral("language"), Str::GeneralLanguage, Str::Count_,
                                       {QStringLiteral("language persian english farsi فارسی انگلیسی زبان")}},
                                      m_language));
        m_theme = new Segmented(m_context.ui);
        basics->addRow(new SettingRow(m_context.ui, m_context.controls,
                                      {kGeneral, QStringLiteral("theme"), Str::GeneralTheme, Str::Count_,
                                       {QStringLiteral("theme dark light mode appearance تم حالت شب پوسته")}},
                                      m_theme));

        // Starting and stopping: three settings that answer one question,
        // "when does LanCue run?", so they share a card.
        auto* running = new SettingsCard(m_context.ui, this);
        layout->addWidget(running);
        m_run = new Toggle(m_context.ui);
        running->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kGeneral, QStringLiteral("run-at-startup"), Str::StartupRun, Str::StartupRunDesc,
                                        {QStringLiteral("startup start boot login sign in autostart windows راه‌اندازی شروع ورود سیستم")}},
                                       m_run));
        m_close = new Segmented(m_context.ui);
        running->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kGeneral, QStringLiteral("close-action"), Str::CloseTitle, Str::CloseTitleDesc,
                                        {QStringLiteral("close exit quit tray background minimize بستن خروج tray")}, true},
                                       m_close));
        m_service = new Toggle(m_context.ui);
        running->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kGeneral, QStringLiteral("core-enabled"), Str::SvcToggle, Str::SvcDesc,
                                        {QStringLiteral("service core daemon background lancue-core stop start enable disable سرویس پس‌زمینه خاموش روشن")}},
                                       m_service));

        auto* reset = new SettingsCard(m_context.ui, this);
        layout->addWidget(reset);
        m_reset = new ActionButton(m_context.ui);
        reset->addRow(new SettingRow(m_context.ui, m_context.controls,
                                     {kGeneral, QStringLiteral("reset"), Str::ResetRow, Str::GeneralResetDesc,
                                      {QStringLiteral("reset defaults restore بازنشانی پیش‌فرض")}},
                                     m_reset));
        layout->addStretch(1);

        connect(m_language, &Segmented::indexChanged, this, [this](int index) {
            m_context.client.setAppLanguage(i18n::toCode(index == 1 ? i18n::AppLanguage::Persian : i18n::AppLanguage::English));
        });
        connect(m_theme, &Segmented::indexChanged, this, [this](int index) {
            static const ui::AppThemeMode modes[] = {ui::AppThemeMode::Auto, ui::AppThemeMode::Light, ui::AppThemeMode::Dark};
            m_context.client.setAppThemeMode(ui::toCode(modes[index]));
        });
        connect(m_run, &QAbstractButton::toggled, this, [this](bool on) { changeAutostart(on); });
        connect(m_close, &Segmented::indexChanged, this, [this](int index) {
            m_context.client.setCloseAction(ui::toCode(index == 1 ? ui::CloseAction::Quit : ui::CloseAction::Tray));
        });
        connect(m_service, &QAbstractButton::toggled, this, [this](bool on) {
            if (on) {
                if (!startCoreProcess()) {
                    m_service->setCheckedSilently(false);
                    m_context.flyout.showMessage(text(Str::SvcStartFailed, m_context.ui.language()), OverlayFlyout::Kind::Error);
                }
            } else {
                m_context.client.shutdownCore();
            }
        });
        connect(m_reset, &QAbstractButton::clicked, this, [this]() { m_context.client.resetToDefaults(); });

        connect(&m_context.ui, &UiContext::languageChanged, this, &GeneralPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &GeneralPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, &GeneralPage::refresh);
        refresh();
    }

private:
    void changeAutostart(bool on) {
        const i18n::AppLanguage lang = m_context.ui.language();
        if (on && !QFile::exists(coreExecutablePath())) {
            m_run->setCheckedSilently(false);
            m_context.flyout.showMessage(text(Str::StartupCoreMissing, lang), OverlayFlyout::Kind::Error);
            return;
        }
        if (!platform::setAutostartEnabled(on, coreExecutablePath())) {
            m_run->setCheckedSilently(!on);
            m_context.flyout.showMessage(text(Str::StartupFailed, lang), OverlayFlyout::Kind::Error);
        }
    }

    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        const settings::Settings& s = m_context.client.settings();
        const ConnectionState state = m_context.client.connectionState();
        const bool online = state == ConnectionState::Connected;

        // Language names are always written in their own language.
        m_language->setOptions({QStringLiteral("English"), QStringLiteral("فارسی")});
        m_language->setCurrentIndex(i18n::fromCode(s.appLanguage) == i18n::AppLanguage::Persian ? 1 : 0);
        m_theme->setOptions({text(Str::ThemeAuto, lang), text(Str::ThemeLight, lang), text(Str::ThemeDark, lang)});
        const ui::AppThemeMode mode = ui::fromCode(s.appThemeMode, ui::AppThemeMode::Auto);
        m_theme->setCurrentIndex(mode == ui::AppThemeMode::Light ? 1 : (mode == ui::AppThemeMode::Dark ? 2 : 0));
        m_reset->setText(text(Str::GeneralReset, lang));

        // Whether LanCue starts at sign-in lives in the OS, not in settings.json.
        m_run->setCheckedSilently(platform::isAutostartEnabled());
        m_close->setOptions({text(Str::CloseTray, lang), text(Str::CloseQuit, lang)});
        m_close->setCurrentIndex(ui::closeActionFromCode(s.closeAction) == ui::CloseAction::Quit ? 1 : 0);
        // The switch shows whether the service is running: it follows the
        // connection, so it turns on by itself once a started service answers.
        if (state != ConnectionState::Connecting) { // don't flicker while a started service connects
            m_service->setCheckedSilently(state == ConnectionState::Connected);
        }

        m_language->setEnabled(online);
        m_theme->setEnabled(online);
        m_close->setEnabled(online);
        m_reset->setEnabled(online);
    }

    PageContext& m_context;
    Segmented* m_language;
    Segmented* m_theme;
    Toggle* m_run;
    Segmented* m_close;
    Toggle* m_service;
    ActionButton* m_reset;
};

const PageRegistrar kGeneralPage{{kGeneral, Str::RailGeneral, ui::IconId::Gear, 20, false,
                                  [](PageContext& context) -> QWidget* { return new GeneralPage(context); }}};

} // namespace

} // namespace lancue::settings_ui
