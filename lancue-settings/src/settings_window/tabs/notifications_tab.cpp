#include <QGuiApplication>
#include <QScreen>
#include <QVBoxLayout>

#include "corelib/ui/toast_monitor_mode.h"
#include "corelib/ui/toast_position.h"
#include "settings_window/controls/action_button.h"
#include "settings_window/controls/position_picker.h"
#include "settings_window/controls/segmented.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/controls/slider_control.h"
#include "settings_window/controls/toggle.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("notifications");

constexpr int kDurationMin = 1000;
constexpr int kDurationMax = 10000;
constexpr int kDurationStep = 500;

// Same order as the Segmented options.
constexpr ui::ToastMonitorMode kModes[] = {ui::ToastMonitorMode::CursorScreen, ui::ToastMonitorMode::Primary,
                                           ui::ToastMonitorMode::All, ui::ToastMonitorMode::Specific};

Str positionString(int index) {
    return static_cast<Str>(static_cast<int>(Str::Pos0) + qBound(0, index, 8));
}

struct Spec {
    QString page;
    QString id;
    Str title;
    Str description;
    QStringList keywords;
    bool stacked = false;
};

SettingRow* makeRow(PageContext& context, const Spec& spec, QWidget* control) {
    return new SettingRow(context.ui, context.controls,
                          {spec.page, spec.id, spec.title, spec.description, spec.keywords, spec.stacked}, control);
}

// ---- Notifications (the whole section is this one page) ---------------------

class NotificationsPage : public QWidget {
public:
    explicit NotificationsPage(PageContext& context) : m_context(context) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_context.ui.metrics().blockSpacing);

        auto* basics = new SettingsCard(m_context.ui, this);
        layout->addWidget(basics);
        m_enabled = new Toggle(m_context.ui);
        basics->addRow(makeRow(m_context,
                               {kPage, QStringLiteral("enabled"), Str::NotifEnabled, Str::NotifEnabledDesc,
                                {QStringLiteral("toast notification popup card show enable on off اعلان کارت نمایش روشن خاموش")}},
                               m_enabled));

        // Where it appears.
        auto* placement = new SettingsCard(m_context.ui, this);
        layout->addWidget(placement);
        m_showOn = new Segmented(m_context.ui);
        m_showOnRow = makeRow(m_context,
                              {kPage, QStringLiteral("show-on"), Str::ShowOn, Str::ShowOnDesc,
                               {QStringLiteral("monitor screen display multiple cursor main all مانیتور نمایشگر صفحه")}, true},
                              m_showOn);
        placement->addRow(m_showOnRow);

        m_display = new Segmented(m_context.ui);
        m_displayRow = makeRow(m_context,
                               {kPage, QStringLiteral("display"), Str::DisplayRow, Str::Count_,
                                {QStringLiteral("monitor screen display choose specific نمایشگر مانیتور انتخاب")}},
                               m_display);
        placement->addRow(m_displayRow);

        m_position = new PositionPicker(m_context.ui);
        placement->addRow(makeRow(m_context,
                                  {kPage, QStringLiteral("position"), Str::Position, Str::PositionDesc,
                                   {QStringLiteral("position corner location place where top bottom left right center موقعیت جا گوشه")}},
                                  m_position));

        // Timing and look. Each slider sits under its own title and
        // description, across the row, so nothing is cut off.
        auto* look = new SettingsCard(m_context.ui, this);
        layout->addWidget(look);
        m_duration = new SliderControl(m_context.ui, {kDurationMin, kDurationMax, kDurationStep, SliderControl::Unit::Seconds, true});
        look->addRow(makeRow(m_context,
                             {kPage, QStringLiteral("duration"), Str::Duration, Str::DurationDesc,
                              {QStringLiteral("duration time seconds long stay timeout permanent forever infinite مدت زمان ثانیه")}, true},
                             m_duration));
        m_opacity = new SliderControl(
            m_context.ui, {settings::kToastOpacityPercentMin, settings::kToastOpacityPercentMax, 1, SliderControl::Unit::Percent, false});
        look->addRow(makeRow(m_context,
                             {kPage, QStringLiteral("opacity"), Str::Opacity, Str::OpacityDesc,
                              {QStringLiteral("opacity transparency transparent alpha see-through شفافیت کدری")}, true},
                             m_opacity));

        auto* preview = new SettingsCard(m_context.ui, this);
        layout->addWidget(preview);
        m_preview = new ActionButton(m_context.ui);
        preview->addRow(makeRow(m_context,
                                {kPage, QStringLiteral("preview"), Str::PreviewRow, Str::PreviewDesc,
                                 {QStringLiteral("preview test demo try show پیش‌نمایش آزمایش")}},
                                m_preview));
        layout->addStretch(1);

        connect(m_enabled, &QAbstractButton::toggled, this, [this](bool on) { m_context.client.setToastEnabled(on); });
        connect(m_showOn, &Segmented::indexChanged, this, [this](int index) {
            m_context.client.setToastMonitorMode(ui::toCode(kModes[index]));
        });
        connect(m_display, &Segmented::indexChanged, this, [this](int index) { m_context.client.setToastMonitorIndex(index); });
        connect(m_position, &PositionPicker::indexChosen, this, [this](int index) {
            m_context.client.setToastPosition(ui::toCode(static_cast<ui::ToastPosition>(index)));
        });
        connect(m_duration, &SliderControl::valueEdited, this, [this](int v) {
            m_context.client.setToastDurationMs(v < 0 ? settings::kToastDurationPermanentMs : v);
        });
        connect(m_opacity, &SliderControl::valueEdited, this, [this](int v) { m_context.client.setToastOpacityPercent(v); });
        connect(m_preview, &QAbstractButton::clicked, this, [this]() { m_context.client.requestPreview(false); });

        connect(&m_context.ui, &UiContext::languageChanged, this, &NotificationsPage::refresh);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &NotificationsPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, &NotificationsPage::refresh);
        connect(qGuiApp, &QGuiApplication::screenAdded, this, &NotificationsPage::refresh);
        connect(qGuiApp, &QGuiApplication::screenRemoved, this, &NotificationsPage::refresh);
        refresh();
    }

private:
    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        const settings::Settings& s = m_context.client.settings();
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;

        m_enabled->setCheckedSilently(s.toastEnabled);
        m_preview->setText(text(Str::Preview, lang));

        m_showOn->setOptions({text(Str::ShowOnCursor, lang), text(Str::ShowOnMain, lang), text(Str::ShowOnAll, lang),
                              text(Str::ShowOnChoose, lang)});
        const ui::ToastMonitorMode mode = ui::fromCode(s.toastMonitorMode, ui::ToastMonitorMode::CursorScreen);
        int modeIndex = 0;
        for (int i = 0; i < 4; ++i) {
            if (kModes[i] == mode) {
                modeIndex = i;
            }
        }
        m_showOn->setCurrentIndex(modeIndex);

        // With one display every mode looks the same: say why it's off.
        const int screens = static_cast<int>(QGuiApplication::screens().size());
        const bool multiple = screens > 1;
        m_showOn->setEnabled(online && multiple);
        m_showOnRow->setDescriptionOverride(multiple ? QString() : text(Str::OneDisplay, lang));

        QStringList displayNames;
        for (int i = 0; i < screens; ++i) {
            displayNames << localizeDigits(QString::number(i + 1), lang);
        }
        m_display->setOptions(displayNames);
        m_display->setCurrentIndex(qBound(0, s.toastMonitorIndex, qMax(0, screens - 1)));
        m_displayRow->setVisible(multiple && mode == ui::ToastMonitorMode::Specific);
        m_display->setEnabled(online);

        const int position = static_cast<int>(ui::fromCode(s.toastPosition, ui::ToastPosition::BottomRight));
        m_position->setIndex(position);
        m_position->setAccessibleDescription(text(positionString(position), lang));

        m_duration->setValue(s.toastDurationMs < 0 ? -1 : s.toastDurationMs);
        m_opacity->setValue(s.toastOpacityPercent);

        m_enabled->setEnabled(online);
        m_position->setEnabled(online);
        m_duration->setEnabled(online);
        m_opacity->setEnabled(online);
        m_preview->setEnabled(online);
    }

    PageContext& m_context;
    Toggle* m_enabled;
    Segmented* m_showOn;
    SettingRow* m_showOnRow;
    Segmented* m_display;
    SettingRow* m_displayRow;
    PositionPicker* m_position;
    SliderControl* m_duration;
    SliderControl* m_opacity;
    ActionButton* m_preview;
};

const PageRegistrar kNotifications{{kPage, Str::RailNotifications, ui::IconId::Bell, 30, false,
                                    [](PageContext& context) -> QWidget* { return new NotificationsPage(context); }}};

} // namespace

} // namespace lancue::settings_ui
