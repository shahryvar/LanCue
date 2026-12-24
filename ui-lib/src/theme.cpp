#include "lancueui/theme.h"

#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>

namespace lancue::ui {

QColor toQColor(tokens::Rgb rgb) {
    return QColor::fromRgb(static_cast<QRgb>(rgb));
}

Palette Palette::from(const tokens::Colors& c) {
    Palette p;
    p.surfacePage = toQColor(c.surfacePage);
    p.surfaceRail = toQColor(c.surfaceRail);
    p.surfaceCard = toQColor(c.surfaceCard);
    p.surfaceSunken = toQColor(c.surfaceSunken);
    p.surfaceField = toQColor(c.surfaceField);
    p.surfaceKeycap = toQColor(c.surfaceKeycap);
    p.textPrimary = toQColor(c.textPrimary);
    p.textSecondary = toQColor(c.textSecondary);
    p.textAccent = toQColor(c.textAccent);
    p.textOnAction = toQColor(c.textOnAction);
    p.borderSubtle = toQColor(c.borderSubtle);
    p.borderControl = toQColor(c.borderControl);
    p.accent = toQColor(c.accent);
    p.accentSoft = toQColor(c.accentSoft);
    p.actionPrimary = toQColor(c.actionPrimary);
    p.statusSuccess = toQColor(c.statusSuccess);
    p.statusWarning = toQColor(c.statusWarning);
    p.statusDanger = toQColor(c.statusDanger);
    p.statusDangerSoft = toQColor(c.statusDangerSoft);
    p.sliderTrack = toQColor(c.sliderTrack);
    return p;
}

bool osPrefersDark() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    // Qt before 6.5 has no color-scheme API; the default palette's window
    // color is the closest signal.
    return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
#endif
}

ThemeManager::ThemeManager(QObject* parent) : QObject(parent) {
    refresh();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this]() {
        if (m_mode == AppThemeMode::Auto) {
            refresh();
        }
    });
#endif
}

void ThemeManager::setMode(AppThemeMode mode) {
    m_mode = mode;
    refresh();
}

void ThemeManager::refresh() {
    const bool dark = m_mode == AppThemeMode::Dark || (m_mode == AppThemeMode::Auto && osPrefersDark());
    const bool firstResolve = m_palette.surfacePage == QColor();
    if (!firstResolve && dark == m_dark) {
        return;
    }
    m_dark = dark;
    m_palette = Palette::from(dark ? tokens::kDark : tokens::kLight);
    emit changed();
}

void applyPageColors(QWidget& widget, const Palette& palette) {
    QPalette qpalette = widget.palette();
    qpalette.setColor(QPalette::Window, palette.surfacePage);
    qpalette.setColor(QPalette::WindowText, palette.textPrimary);
    qpalette.setColor(QPalette::Base, palette.surfaceField);
    qpalette.setColor(QPalette::Text, palette.textPrimary);
    qpalette.setColor(QPalette::Button, palette.surfaceCard);
    qpalette.setColor(QPalette::ButtonText, palette.textPrimary);
    widget.setPalette(qpalette);
    widget.setAutoFillBackground(true);
}

} // namespace lancue::ui
