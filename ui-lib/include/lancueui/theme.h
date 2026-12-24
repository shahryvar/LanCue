#pragma once

#include <QColor>
#include <QObject>
#include <QWidget>

#include "corelib/ui/app_theme_mode.h"
#include "corelib/ui/design_tokens.h"

namespace lancue::ui {

QColor toQColor(tokens::Rgb rgb);

// tokens::Colors as QColors, resolved once per theme change instead of on
// every paintEvent.
struct Palette {
    QColor surfacePage;
    QColor surfaceRail;
    QColor surfaceCard;
    QColor surfaceSunken;
    QColor surfaceField;
    QColor surfaceKeycap;
    QColor textPrimary;
    QColor textSecondary;
    QColor textAccent;
    QColor textOnAction;
    QColor borderSubtle;
    QColor borderControl;
    QColor accent;
    QColor accentSoft;
    QColor actionPrimary;
    QColor statusSuccess;
    QColor statusWarning;
    QColor statusDanger;
    QColor statusDangerSoft;
    QColor sliderTrack;

    static Palette from(const tokens::Colors& colors);
};

// Whether the OS is currently in dark mode. QStyleHints::colorScheme() needs
// Qt 6.5; older Qt falls back to judging the default palette's lightness.
bool osPrefersDark();

// Resolves AppThemeMode (Auto/Light/Dark) to a palette and tells widgets to
// repaint when it changes: on setMode(), and, in Auto, when the OS switches.
class ThemeManager : public QObject {
    Q_OBJECT

public:
    explicit ThemeManager(QObject* parent = nullptr);

    void setMode(AppThemeMode mode);
    AppThemeMode mode() const { return m_mode; }
    bool isDark() const { return m_dark; }
    const Palette& palette() const { return m_palette; }

signals:
    void changed();

private:
    void refresh();

    AppThemeMode m_mode = AppThemeMode::Auto;
    bool m_dark = false;
    Palette m_palette;
};

// Gives `widget` and everything under it the theme's page background and
// primary text color through its QPalette (no stylesheet).
void applyPageColors(QWidget& widget, const Palette& palette);

} // namespace lancue::ui
