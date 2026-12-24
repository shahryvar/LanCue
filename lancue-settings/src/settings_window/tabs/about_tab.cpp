#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#include "lancueui/fonts.h"
#include "app/core_process.h"
#include "settings_window/controls/action_button.h"
#include "settings_window/controls/code_block.h"
#include "corelib/ui/behavior_options.h"
#include "settings_window/controls/justified_label.h"
#include "settings_window/controls/menu_row.h"
#include "settings_window/controls/segmented.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/controls/toggle.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("about");
const QString kCliPage = QStringLiteral("about.cli");

// lancue-core and lancue-settings keep their logs side by side, each in its
// own app-data folder. Prefer the daemon's; fall back to this window's own.
QString logFolder() {
    const QString own = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString core = QDir::cleanPath(own + QStringLiteral("/../lancue-core/logs"));
    if (QDir(core).exists()) {
        return core;
    }
    return own + QStringLiteral("/logs");
}

// Whether the Developer options are shown. A preference of this window only
// (the daemon doesn't need it), kept per user by QSettings.
QSettings developerPrefs() {
    return QSettings(QStringLiteral("LanCue"), QStringLiteral("lancue-settings"));
}

// The project's address. A build can point somewhere else (a fork) with
// -DLANCUE_REPOSITORY_URL=...; otherwise this is it.
QString repositoryUrl() {
#ifdef LANCUE_REPOSITORY_URL
    return QStringLiteral(LANCUE_REPOSITORY_URL);
#else
    return QStringLiteral("https://github.com/shahryvar/LanCue");
#endif
}

// A line of explanation above a card.
QLabel* makeNote(UiContext& context, QWidget* parent) {
    auto* label = new JustifiedLabel(parent);
    label->setWordWrap(true);
    const auto style = [label, &context]() {
        label->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, context.language()));
        QPalette palette = label->palette();
        palette.setColor(QPalette::WindowText, context.palette().textSecondary);
        label->setPalette(palette);
        label->setAlignment((context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop | Qt::AlignAbsolute);
    };
    style();
    QObject::connect(&context, &UiContext::languageChanged, label, style);
    QObject::connect(&context, &UiContext::themeChanged, label, style);
    return label;
}

class AboutPage : public QWidget {
public:
    explicit AboutPage(PageContext& context) : m_context(context), m_tagline(new JustifiedLabel(this)) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        m_tagline->setWordWrap(true);
        layout->addWidget(m_tagline);

        auto* card = new SettingsCard(m_context.ui, this);
        layout->addWidget(card);
        layout->addStretch(1);

        m_version = new QLabel;
        m_version->setLayoutDirection(Qt::LeftToRight);
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("version"), Str::AboutVersion, Str::Count_,
                                     {QStringLiteral("version build release about نسخه درباره")}},
                                    m_version));

        m_developer = new Toggle(m_context.ui);
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("developer"), Str::AboutDeveloper, Str::AboutDeveloperDesc,
                                     {QStringLiteral("developer debug advanced troubleshooting توسعه‌دهنده عیب‌یابی پیشرفته")}},
                                    m_developer));

        m_logs = new ActionButton(m_context.ui);
        m_logsRow = new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("logs"), Str::AboutLogsRow, Str::AboutLogsDesc,
                                     {QStringLiteral("log logs folder diagnostics debug support گزارش پوشه")}},
                                    m_logs);
        card->addRow(m_logsRow);

        // Updates live here, next to the version they update.
        m_note = makeNote(m_context.ui, this);
        layout->insertWidget(layout->count() - 1, m_note);
        auto* updates = new SettingsCard(m_context.ui, this);
        layout->insertWidget(layout->count() - 1, updates);
        m_interval = new Segmented(m_context.ui);
        updates->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kPage, QStringLiteral("check-interval"), Str::UpdAutoCheck, Str::UpdAutoDesc,
                                        {QStringLiteral("update upgrade check automatic never daily weekly monthly به‌روزرسانی بررسی خودکار روزانه هفتگی ماهانه")}, true},
                                       m_interval));
        m_autoInstall = new Toggle(m_context.ui);
        updates->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kPage, QStringLiteral("auto-install"), Str::UpdAutoInstall, Str::UpdAutoInstallDesc,
                                        {QStringLiteral("update install download automatic silent دانلود نصب خودکار")}},
                                       m_autoInstall));
        m_checkNow = new ActionButton(m_context.ui);
        m_checkNow->setEnabled(false); // arrives with the update service
        updates->addRow(new SettingRow(m_context.ui, m_context.controls,
                                       {kPage, QStringLiteral("check-now"), Str::UpdCheckNowRow, Str::UpdCheckNowDesc,
                                        {QStringLiteral("update check now بررسی به‌روزرسانی")}},
                                       m_checkNow));
        m_repo = new ActionButton(m_context.ui);
        m_repoRow = new SettingRow(m_context.ui, m_context.controls,
                                   {kPage, QStringLiteral("repository"), Str::UpdRepo, Str::UpdRepoDesc,
                                    {QStringLiteral("github repository source code releases download کد منبع مخزن گیت‌هاب")}},
                                   m_repo);
        updates->addRow(m_repoRow);

        auto* more = new SettingsCard(m_context.ui, this);
        layout->insertWidget(layout->count() - 1, more);
        more->addRow(new MenuRow(m_context.ui, m_context.nav, kCliPage, Str::SubCli));

        const bool developer = developerPrefs().value(QStringLiteral("developerMode"), false).toBool();
        m_developer->setCheckedSilently(developer);
        m_logsRow->setVisible(developer);
        connect(m_developer, &QAbstractButton::toggled, this, [this](bool on) {
            developerPrefs().setValue(QStringLiteral("developerMode"), on);
            m_logsRow->setVisible(on);
        });
        connect(m_logs, &QAbstractButton::clicked, this, []() { QDesktopServices::openUrl(QUrl::fromLocalFile(logFolder())); });

        connect(m_interval, &Segmented::indexChanged, this, [this](int index) {
            static const ui::UpdateCheckInterval intervals[] = {ui::UpdateCheckInterval::Never, ui::UpdateCheckInterval::Daily,
                                                                ui::UpdateCheckInterval::Weekly, ui::UpdateCheckInterval::Monthly};
            m_context.client.setUpdateCheckInterval(ui::toCode(intervals[index]));
        });
        connect(m_autoInstall, &QAbstractButton::toggled, this, [this](bool on) { m_context.client.setUpdateAutoInstall(on); });
        connect(m_repo, &QAbstractButton::clicked, this, []() {
            if (!repositoryUrl().isEmpty()) {
                QDesktopServices::openUrl(QUrl(repositoryUrl()));
            }
        });

        connect(&m_context.ui, &UiContext::languageChanged, this, &AboutPage::refresh);
        connect(&m_context.ui, &UiContext::themeChanged, this, &AboutPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &AboutPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, &AboutPage::refresh);
        refresh();
    }

private:
    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        const ui::Palette& p = m_context.ui.palette();
        m_tagline->setText(QStringLiteral("LanCue — ") + text(Str::AboutTagline, lang));
        m_tagline->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, lang));
        QPalette palette = m_tagline->palette();
        palette.setColor(QPalette::WindowText, p.textSecondary);
        m_tagline->setPalette(palette);
        m_tagline->setAlignment((m_context.ui.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute | Qt::AlignTop);

        const QString version = QCoreApplication::applicationVersion();
        m_version->setText(version.isEmpty() ? text(Str::AboutDevBuild, lang) : version);
        m_version->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::SemiBold, lang));
        QPalette versionPalette = m_version->palette();
        versionPalette.setColor(QPalette::WindowText, p.textPrimary);
        m_version->setPalette(versionPalette);
        m_logs->setText(text(Str::AboutLogs, lang));

        const settings::Settings& s = m_context.client.settings();
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;
        m_note->setText(text(Str::UpdNote, lang));
        m_interval->setOptions({text(Str::UpdNever, lang), text(Str::UpdDaily, lang), text(Str::UpdWeekly, lang), text(Str::UpdMonthly, lang)});
        int index = 2;
        switch (ui::updateIntervalFromCode(s.updateCheckInterval)) {
            case ui::UpdateCheckInterval::Never: index = 0; break;
            case ui::UpdateCheckInterval::Daily: index = 1; break;
            case ui::UpdateCheckInterval::Weekly: index = 2; break;
            case ui::UpdateCheckInterval::Monthly: index = 3; break;
        }
        m_interval->setCurrentIndex(index);
        m_autoInstall->setCheckedSilently(s.updateAutoInstall);
        m_interval->setEnabled(online);
        m_autoInstall->setEnabled(online);
        m_checkNow->setText(text(Str::UpdCheckNow, lang));
        m_repo->setText(text(Str::UpdRepoOpen, lang));
        const bool haveRepo = !repositoryUrl().isEmpty();
        m_repo->setEnabled(haveRepo);
        m_repoRow->setDescriptionOverride(haveRepo ? QString() : text(Str::UpdRepoMissing, lang));
    }

    PageContext& m_context;
    QLabel* m_tagline;
    QLabel* m_version = nullptr;
    ActionButton* m_logs = nullptr;
    Toggle* m_developer = nullptr;
    SettingRow* m_logsRow = nullptr;
    QLabel* m_note = nullptr;
    Segmented* m_interval = nullptr;
    Toggle* m_autoInstall = nullptr;
    ActionButton* m_checkNow = nullptr;
    ActionButton* m_repo = nullptr;
    SettingRow* m_repoRow = nullptr;
};

// ---- About > Command line ----------------------------------------------------

class CliPage : public QWidget {
public:
    explicit CliPage(PageContext& context) : m_context(context), m_intro(new JustifiedLabel(this)), m_layouts(new JustifiedLabel(this)) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        m_intro->setWordWrap(true);
        layout->addWidget(m_intro);

        auto* examples = new QWidget(this);
        auto* exampleLayout = new QVBoxLayout(examples);
        exampleLayout->setContentsMargins(0, 0, 0, 0);
        exampleLayout->setSpacing(m_context.ui.metrics().blockSpacing);
        struct Example {
            Str caption;
            const char* command;
        };
        const Example list[] = {
            {Str::CliExample1, "lancue-cli convert --to fa-ir \"SLpi\""},
            {Str::CliExample2, "lancue-cli convert --from en-us --to fa-ir \"SLpi\""},
            {Str::CliExample3, "echo SLpi | lancue-cli convert --to fa-ir"},
            {Str::CliExample4, "lancue-cli detect \"SLpi\""},
        };
        for (const Example& example : list) {
            auto* block = new CodeBlock(m_context.ui, example.caption, QString::fromUtf8(example.command));
            connect(block, &CodeBlock::copied, this, [this]() {
                m_context.flyout.showMessage(text(Str::CliCopied, m_context.ui.language()), OverlayFlyout::Kind::Info, 2500);
            });
            exampleLayout->addWidget(block);
        }
        layout->addWidget(examples);

        m_layouts->setWordWrap(true);
        layout->addWidget(m_layouts);

        auto* card = new SettingsCard(m_context.ui, this);
        layout->addWidget(card);
        m_open = new ActionButton(m_context.ui);
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kCliPage, QStringLiteral("location"), Str::CliLocation, Str::CliLocationDesc,
                                     {QStringLiteral("cli command line terminal shell path folder خط فرمان ترمینال مسیر پوشه")}},
                                    m_open));
        layout->addStretch(1);

        connect(m_open, &QAbstractButton::clicked, this, []() {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(cliExecutablePath()).absolutePath()));
        });
        connect(&m_context.ui, &UiContext::languageChanged, this, &CliPage::refresh);
        connect(&m_context.ui, &UiContext::themeChanged, this, &CliPage::refresh);
        refresh();
    }

private:
    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        const ui::Palette& p = m_context.ui.palette();
        for (QLabel* label : {m_intro, m_layouts}) {
            label->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, lang));
            QPalette palette = label->palette();
            palette.setColor(QPalette::WindowText, label == m_intro ? p.textPrimary : p.textSecondary);
            label->setPalette(palette);
            label->setAlignment((m_context.ui.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop | Qt::AlignAbsolute);
        }
        m_intro->setText(text(Str::CliIntro, lang));
        m_layouts->setText(text(Str::CliLayouts, lang));
        m_open->setText(text(Str::CliOpenFolder, lang));
    }

    PageContext& m_context;
    QLabel* m_intro;
    QLabel* m_layouts;
    ActionButton* m_open;
};

const PageRegistrar kAboutCli{{kCliPage, Str::SubCli, ui::IconId::Info, 101, true,
                               [](PageContext& context) -> QWidget* { return new CliPage(context); }, kPage}};

const PageRegistrar kAbout{{kPage, Str::RailAbout, ui::IconId::Info, 100, true,
                            [](PageContext& context) -> QWidget* { return new AboutPage(context); }}};

} // namespace

} // namespace lancue::settings_ui
