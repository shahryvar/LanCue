#include <vector>

#include <QLabel>
#include <QVBoxLayout>

#include "corelib/platform/IGlobalHotkeyManager.h"
#include "corelib/ui/hotkey_rules.h"
#include "lancueui/fonts.h"
#include "settings_window/controls/hotkey_edit.h"
#include "settings_window/controls/info_banner.h"
#include "settings_window/controls/menu_row.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("shortcuts");
// The shortcuts for converting into one particular language.
const QString kLanguagesPage = QStringLiteral("shortcuts.languages");

struct HotkeyDef {
    const platform::HotkeyId& id;
    Str title;
    Str description;
    const char* keywords;
};

// On the main page: the one most people use.
const HotkeyDef kAutoConvert[] = {
    {platform::kConvertAutoHotkeyId, Str::HkConvertAuto, Str::HkConvertAutoDesc, "convert text switch layout wrong تبدیل متن"},
};
// In the submenu: one per target language.
const HotkeyDef kLanguages[] = {
    {platform::kConvertToEnUsHotkeyId, Str::HkConvertEn, Str::Count_, "convert english latin انگلیسی تبدیل"},
    {platform::kConvertToFaIrHotkeyId, Str::HkConvertFa, Str::Count_, "convert persian farsi فارسی تبدیل"},
    {platform::kConvertToArSaHotkeyId, Str::HkConvertAr, Str::Count_, "convert arabic عربی تبدیل"},
    {platform::kConvertToRuRuHotkeyId, Str::HkConvertRu, Str::Count_, "convert russian cyrillic روسی تبدیل"},
    {platform::kConvertToTrTrHotkeyId, Str::HkConvertTr, Str::Count_, "convert turkish ترکی تبدیل"},
    {platform::kConvertToHeIlHotkeyId, Str::HkConvertHe, Str::Count_, "convert hebrew عبری تبدیل"},
};
const HotkeyDef kToast[] = {
    {platform::kToastShowHotkeyId, Str::HkToastShow, Str::HkToastShowDesc, "notification toast show اعلان نمایش"},
    {platform::kToastDismissHotkeyId, Str::HkToastDismiss, Str::HkToastDismissDesc, "notification toast close dismiss hide اعلان بستن"},
};

QString sectionKeywords(const char* words) {
    return QStringLiteral("shortcut hotkey keyboard key combination میان‌بر کلید ") + QString::fromUtf8(words);
}

// One card of shortcuts: a row each, recorded and checked one at a time.
struct HotkeyGroup {
    const HotkeyDef* defs;
    std::size_t count;
    // Conversion works on the selected text: a banner above the card says so.
    bool withBanner;
};

// A page of shortcut cards. `submenuId`, when set, adds a last row that opens
// that submenu (with `submenuTitle` and a count of what is inside it).
class HotkeyListPage : public QWidget {
public:
    HotkeyListPage(PageContext& context, const QString& pageId, std::vector<HotkeyGroup> groups, const QString& submenuId = {},
                   Str submenuTitle = Str::Count_, std::size_t submenuCount = 0)
        : m_context(context), m_submenuCount(submenuCount) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        for (const HotkeyGroup& group : groups) {
            if (group.withBanner) {
                auto* banner = new InfoBanner(m_context.ui, this);
                layout->addWidget(banner);
                m_banners.push_back(banner);
            }
            auto* card = new SettingsCard(m_context.ui, this);
            layout->addWidget(card);
            for (std::size_t i = 0; i < group.count; ++i) {
                const HotkeyDef& def = group.defs[i];
                auto* edit = new HotkeyEdit(m_context.ui);
                auto* row = new SettingRow(m_context.ui, m_context.controls,
                                           {pageId, def.id, def.title, def.description, {sectionKeywords(def.keywords)}, false, true}, edit);
                card->addRow(row);
                m_entries.push_back({def.id, edit, row});
                wire(m_entries.back());
            }
        }
        if (!submenuId.isEmpty()) {
            auto* card = new SettingsCard(m_context.ui, this);
            layout->addWidget(card);
            m_submenu = new MenuRow(m_context.ui, m_context.nav, submenuId, submenuTitle);
            card->addRow(m_submenu);
        }
        layout->addStretch(1);

        connect(&m_context.ui, &UiContext::languageChanged, this, &HotkeyListPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &HotkeyListPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, &HotkeyListPage::refresh);
        refresh();
    }

private:
    struct Entry {
        platform::HotkeyId id;
        HotkeyEdit* edit;
        SettingRow* row;
    };

    void wire(const Entry& entry) {
        HotkeyEdit* edit = entry.edit;
        SettingRow* row = entry.row;
        const platform::HotkeyId id = entry.id;
        connect(edit, &HotkeyEdit::recordingChanged, this, [this, row, edit](bool recording) {
            row->setDescriptionOverride(recording ? edit->recordingHint() : QString());
            if (recording) {
                m_context.flyout.dismiss();
            }
        });
        connect(edit, &HotkeyEdit::captured, this, [this, id, edit](const platform::HotkeyCombo& combo) { apply(id, edit, combo); });
        connect(edit, &HotkeyEdit::keyRejected, this, [this, edit](ui::HotkeyIssue issue) { reject(edit, issue, {}); });
    }

    void reject(HotkeyEdit* edit, ui::HotkeyIssue issue, const platform::HotkeyCombo& combo) {
        const i18n::AppLanguage lang = m_context.ui.language();
        QString message;
        switch (issue) {
            case ui::HotkeyIssue::NeedsModifier:
                message = text(Str::HkNeedsModifier, lang);
                break;
            case ui::HotkeyIssue::WinKeyForbidden:
                message = text(Str::HkWinKey, lang);
                break;
            case ui::HotkeyIssue::Reserved:
                message = text(Str::HkReserved, lang);
                break;
            default:
                message = text(Str::HkUnsupported, lang);
                break;
        }
        Q_UNUSED(combo);
        edit->setRejected(true);
        m_context.flyout.showMessage(message, OverlayFlyout::Kind::Error);
    }

    void apply(const platform::HotkeyId& id, HotkeyEdit* edit, const platform::HotkeyCombo& combo) {
        const ui::HotkeyIssue issue = ui::checkHotkey(combo);
        if (issue != ui::HotkeyIssue::None) {
            reject(edit, issue, combo);
            return;
        }
        const i18n::AppLanguage lang = m_context.ui.language();
        const QString name = ltrValue(combo.toString());
        // Another LanCue shortcut already has it: refuse before asking the OS.
        const auto& configured = m_context.client.settings().hotkeys;
        for (auto it = configured.constBegin(); it != configured.constEnd(); ++it) {
            if (it.key() != id && it.value().toCombo() == combo) {
                edit->setRejected(true);
                m_context.flyout.showMessage(text(Str::HkDuplicate, lang).arg(name), OverlayFlyout::Kind::Error);
                return;
            }
        }
        edit->setChecking(true);
        m_context.client.setHotkey(id, settings::HotkeyBinding::fromCombo(combo), [this, edit, combo, name](const QString& failure) {
            edit->setChecking(false);
            const i18n::AppLanguage language = m_context.ui.language();
            if (failure.isEmpty()) {
                edit->setCombo(combo);
                return;
            }
            edit->setRejected(true);
            QString message;
            if (failure == QStringLiteral("duplicate")) {
                message = text(Str::HkDuplicate, language).arg(name);
            } else if (failure == QStringLiteral("offline")) {
                message = text(Str::HkOffline, language);
            } else if (failure == QStringLiteral("reserved")) {
                message = text(Str::HkReserved, language);
            } else if (failure == QStringLiteral("needs-modifier")) {
                message = text(Str::HkNeedsModifier, language);
            } else if (failure == QStringLiteral("win-key")) {
                message = text(Str::HkWinKey, language);
            } else if (failure == QStringLiteral("unsupported-key")) {
                message = text(Str::HkUnsupported, language);
            } else {
                message = text(Str::HkConflict, language).arg(name);
            }
            m_context.flyout.showMessage(message, OverlayFlyout::Kind::Error);
        });
    }

    void refresh() {
        for (InfoBanner* banner : m_banners) {
            banner->setText(text(Str::SelectTextBanner, m_context.ui.language()));
        }
        if (m_submenu) {
            m_submenu->setSummary(localizeDigits(text(Str::ShortcutsCount, m_context.ui.language()).arg(static_cast<int>(m_submenuCount)),
                                                 m_context.ui.language()));
        }
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;
        const auto& configured = m_context.client.settings().hotkeys;
        for (const Entry& entry : m_entries) {
            if (entry.edit->isRecording()) {
                continue;
            }
            const auto it = configured.constFind(entry.id);
            entry.edit->setCombo(it == configured.constEnd() ? std::nullopt : std::optional<platform::HotkeyCombo>(it->toCombo()));
            entry.edit->setEnabled(online);
        }
    }

    PageContext& m_context;
    std::vector<InfoBanner*> m_banners;
    MenuRow* m_submenu = nullptr;
    std::size_t m_submenuCount = 0;
    std::vector<Entry> m_entries;
};

// ---- Shortcuts -----------------------------------------------------------------
// The main page has the shortcuts most people use: convert the selected text
// (automatic) and the two notification ones. Converting into one particular
// language is in the submenu.

const PageRegistrar kShortcuts{
    {kPage, Str::RailShortcuts, ui::IconId::Key, 60, false,
     [](PageContext& context) -> QWidget* {
         return new HotkeyListPage(context, kPage, {{kAutoConvert, std::size(kAutoConvert), true}, {kToast, std::size(kToast), false}},
                                   kLanguagesPage, Str::ShortcutsConvert, std::size(kLanguages));
     }}};
const PageRegistrar kLanguagesRegistrar{
    {kLanguagesPage, Str::ShortcutsConvert, ui::IconId::Key, 61, false,
     [](PageContext& context) -> QWidget* {
         return new HotkeyListPage(context, kLanguagesPage, {{kLanguages, std::size(kLanguages), true}});
     },
     kPage}};

} // namespace

} // namespace lancue::settings_ui
