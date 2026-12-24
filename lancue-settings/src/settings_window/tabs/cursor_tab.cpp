#include <QVBoxLayout>

#include "settings_window/controls/action_button.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/controls/slider_control.h"
#include "settings_window/controls/toggle.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("cursor");

class CursorPage : public QWidget {
public:
    explicit CursorPage(PageContext& context) : m_context(context) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        auto* card = new SettingsCard(m_context.ui, this);
        layout->addWidget(card);
        layout->addStretch(1);

        m_enabled = new Toggle(m_context.ui);
        card->addRow(new SettingRow(
            m_context.ui, m_context.controls,
            {kPage, QStringLiteral("enabled"), Str::CursorEnabled, Str::CursorEnabledDesc,
             {QStringLiteral("cursor follower pill label mouse pointer show enable on off follower فالوور ماوس نشانگر روشن خاموش")}},
            m_enabled));

        m_duration = new SliderControl(m_context.ui, {500, 10000, 500, SliderControl::Unit::Seconds, true});
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("duration"), Str::Duration, Str::DurationDesc,
                                     {QStringLiteral("cursor follower duration time seconds stay permanent forever مدت زمان ثانیه")}, true},
                                    m_duration));

        m_opacity = new SliderControl(
            m_context.ui, {settings::kFollowerOpacityPercentMin, settings::kFollowerOpacityPercentMax, 1, SliderControl::Unit::Percent, false});
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("opacity"), Str::Opacity, Str::OpacityDesc,
                                     {QStringLiteral("cursor follower opacity transparency alpha شفافیت کدری")}, true},
                                    m_opacity));

        m_preview = new ActionButton(m_context.ui);
        card->addRow(new SettingRow(m_context.ui, m_context.controls,
                                    {kPage, QStringLiteral("preview"), Str::PreviewRow, Str::PreviewDesc,
                                     {QStringLiteral("cursor follower preview test demo show پیش‌نمایش آزمایش")}},
                                    m_preview));

        connect(m_enabled, &QAbstractButton::toggled, this, [this](bool on) { m_context.client.setFollowerEnabled(on); });
        connect(m_duration, &SliderControl::valueEdited, this, [this](int v) {
            m_context.client.setFollowerDurationMs(v < 0 ? settings::kFollowerDurationPermanentMs : v);
        });
        connect(m_opacity, &SliderControl::valueEdited, this, [this](int v) { m_context.client.setFollowerOpacityPercent(v); });
        connect(m_preview, &QAbstractButton::clicked, this, [this]() { m_context.client.requestPreview(true); });

        connect(&m_context.ui, &UiContext::languageChanged, this, &CursorPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &CursorPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, &CursorPage::refresh);
        refresh();
    }

private:
    void refresh() {
        const settings::Settings& s = m_context.client.settings();
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;
        m_enabled->setCheckedSilently(s.followerEnabled);
        m_duration->setValue(s.followerDurationMs < 0 ? -1 : s.followerDurationMs);
        m_opacity->setValue(s.followerOpacityPercent);
        m_preview->setText(text(Str::Preview, m_context.ui.language()));
        for (QWidget* w : {static_cast<QWidget*>(m_enabled), static_cast<QWidget*>(m_duration), static_cast<QWidget*>(m_opacity),
                           static_cast<QWidget*>(m_preview)}) {
            w->setEnabled(online);
        }
    }

    PageContext& m_context;
    Toggle* m_enabled;
    SliderControl* m_duration;
    SliderControl* m_opacity;
    ActionButton* m_preview;
};

const PageRegistrar kCursor{{kPage, Str::RailCursor, ui::IconId::Cursor, 40, false,
                             [](PageContext& context) -> QWidget* { return new CursorPage(context); }}};

} // namespace

} // namespace lancue::settings_ui
