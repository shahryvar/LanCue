#include "app/view_context.h"

namespace lancue::settings_ui {

UiContext::UiContext(QObject* parent) : QObject(parent), m_theme(this) {
    connect(&m_theme, &ui::ThemeManager::changed, this, &UiContext::themeChanged);
}

void UiContext::setLanguage(i18n::AppLanguage language) {
    if (language == m_language) {
        return;
    }
    m_language = language;
    emit languageChanged();
}

void UiContext::setDensity(ui::tokens::Density density) {
    if (density == m_density) {
        return;
    }
    m_density = density;
    emit densityChanged();
}

} // namespace lancue::settings_ui
