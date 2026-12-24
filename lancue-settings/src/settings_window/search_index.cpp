#include "settings_window/search_index.h"

#include <algorithm>

#include "corelib/ui/search_text.h"

namespace lancue::settings_ui {

namespace {

QString bothLanguages(Str id) {
    return text(id, i18n::AppLanguage::English) + QLatin1Char(' ') + text(id, i18n::AppLanguage::Persian);
}

// The section a submenu belongs to ("" for a section itself).
QString sectionTitle(const std::vector<PageDef>& pages, const PageDef& page, i18n::AppLanguage language) {
    for (const PageDef& other : pages) {
        if (other.id == page.parentId) {
            return text(other.title, language);
        }
    }
    return QString();
}

// "Section > Submenu" for a setting on a submenu, just the section otherwise.
QString pagePath(const std::vector<PageDef>& pages, const PageDef& page, i18n::AppLanguage language) {
    if (page.id.isEmpty()) {
        return QString();
    }
    const QString own = text(page.title, language);
    const QString section = sectionTitle(pages, page, language);
    return section.isEmpty() ? own : section + QStringLiteral(" › ") + own;
}

} // namespace

std::vector<SearchHit> searchSettings(const ControlRegistry& registry, const std::vector<PageDef>& pages,
                                      const QString& query, i18n::AppLanguage language, int limit) {
    std::vector<SearchHit> hits;
    const QStringList tokens = ui::searchTokens(ui::normalizeSearchText(query));
    if (tokens.isEmpty()) {
        return hits;
    }
    // One letter is too little to look in descriptions and keywords: it would
    // match something on nearly every setting. Titles only, then.
    const bool titlesOnly = std::all_of(tokens.begin(), tokens.end(), [](const QString& t) { return t.size() < 2; });

    const auto findPage = [&](const QString& pageId) {
        for (const PageDef& page : pages) {
            if (page.id == pageId) {
                return page;
            }
        }
        return PageDef{};
    };

    for (const PageDef& page : pages) {
        const int score = ui::searchScore(ui::normalizeSearchText(bothLanguages(page.title)), tokens);
        if (score > 0) {
            // A page that matches by name is the best answer to its own name.
            // A submenu shows its section: "Notifications > Timing and look".
            hits.push_back({page.id, QString(), text(page.title, language), page.parentId.isEmpty() ? QString() : sectionTitle(pages, page, language), score + 4});
        }
    }

    for (const ControlDef& def : registry.all()) {
        // A row that isn't showing (the display chooser with one monitor, a
        // developer-only tool) can't be jumped to. Stand-ins for a whole
        // page's dynamic content are marked searchOnly.
        if (def.row && def.row->isHidden() && !def.row->property("searchOnly").toBool()) {
            continue;
        }
        const PageDef page = findPage(def.pageId);
        const QString title = ui::normalizeSearchText(bothLanguages(def.title));
        const int titleScore = ui::searchScore(title, tokens);

        QString details;
        if (def.description != Str::Count_) {
            details = bothLanguages(def.description);
        }
        const QString extra = details + QLatin1Char(' ') + def.keywords.join(QLatin1Char(' '));
        int score = titleScore;
        if (score == 0 && !titlesOnly) {
            const QString pageText = page.id.isEmpty() ? QString() : bothLanguages(page.title);
            score = ui::searchScore(ui::normalizeSearchText(title + QLatin1Char(' ') + extra + QLatin1Char(' ') + pageText), tokens);
        } else if (score > 0) {
            score += 2; // a title match beats a description or keyword match
        }
        if (score == 0) {
            continue;
        }

        QString path = pagePath(pages, page, language);
        if (titleScore == 0) {
            // Matched through a description or keyword: show which word, so
            // the result doesn't look random.
            for (const QString& word : extra.split(QChar(u' '), Qt::SkipEmptyParts)) {
                if (ui::normalizeSearchText(word).startsWith(tokens.front())) {
                    path += QStringLiteral(" · ") + word;
                    break;
                }
            }
        }
        hits.push_back({def.pageId, def.controlId, text(def.title, language), path, score});
    }

    std::stable_sort(hits.begin(), hits.end(), [](const SearchHit& a, const SearchHit& b) { return a.score > b.score; });
    if (static_cast<int>(hits.size()) > limit) {
        hits.resize(static_cast<std::size_t>(limit));
    }
    return hits;
}

} // namespace lancue::settings_ui
