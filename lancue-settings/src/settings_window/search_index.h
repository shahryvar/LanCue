#pragma once

#include <vector>

#include <QString>

#include "corelib/i18n/language.h"
#include "settings_window/control_registry.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

struct SearchHit {
    QString pageId;
    QString controlId; // empty = the page itself
    QString title;     // in the UI language
    QString path;      // the page's title in the UI language ("" for a page hit)
    int score = 0;
};

// Finds settings and pages for `query`. Matches both languages at once (a
// Persian window answers an English word and the other way round), after
// Persian/Arabic letters, digits and diacritics are normalized.
std::vector<SearchHit> searchSettings(const ControlRegistry& registry, const std::vector<PageDef>& pages,
                                      const QString& query, i18n::AppLanguage language, int limit = 6);

} // namespace lancue::settings_ui
