#pragma once

#include <QObject>

#include "corelib/i18n/language.h"
#include "corelib/ui/design_tokens.h"
#include "lancueui/theme.h"

namespace lancue::settings_ui {

// What every widget in the settings window reads to paint itself: palette,
// language, density. Widgets connect to the signals and repaint, so a theme
// or language change takes effect without recreating anything.
class UiContext : public QObject {
    Q_OBJECT

public:
    explicit UiContext(QObject* parent = nullptr);

    ui::ThemeManager& theme() { return m_theme; }
    const ui::Palette& palette() const { return m_theme.palette(); }

    i18n::AppLanguage language() const { return m_language; }
    void setLanguage(i18n::AppLanguage language);
    bool isRtl() const { return i18n::directionFor(m_language) == i18n::LayoutDirection::RightToLeft; }

    ui::tokens::Density density() const { return m_density; }
    const ui::tokens::DensityMetrics& metrics() const { return ui::tokens::metricsFor(m_density); }
    void setDensity(ui::tokens::Density density);

signals:
    void themeChanged();
    void languageChanged();
    void densityChanged();

private:
    ui::ThemeManager m_theme;
    i18n::AppLanguage m_language = i18n::AppLanguage::English;
    ui::tokens::Density m_density = ui::tokens::Density::Regular;
};

} // namespace lancue::settings_ui
