#include "settings_window/page_registry.h"

#include <algorithm>

namespace lancue::settings_ui {

PageRegistry& PageRegistry::instance() {
    static PageRegistry registry;
    return registry;
}

void PageRegistry::add(PageDef def) {
    m_pages.push_back(std::move(def));
}

std::vector<PageDef> PageRegistry::pages() const {
    std::vector<PageDef> sorted = m_pages;
    std::sort(sorted.begin(), sorted.end(), [](const PageDef& a, const PageDef& b) { return a.order < b.order; });
    return sorted;
}

} // namespace lancue::settings_ui
