#pragma once

#include <functional>
#include <vector>

#include <QWidget>

#include "app/settings_client.h"
#include "app/view_context.h"
#include "app/view_strings.h"
#include "settings_window/control_registry.h"
#include "settings_window/navigation_controller.h"
#include "settings_window/overlay_flyout.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

// What a page needs to build itself.
struct PageContext {
    UiContext& ui;
    SettingsClient& client;
    ControlRegistry& controls;
    NavigationController& nav;
    OverlayFlyout& flyout;
};

// A sidebar destination. Each tab registers itself from its own .cpp (see
// PageRegistrar below), so adding a tab never means editing the window.
struct PageDef {
    QString id;           // stable address ("general"), used by search and history
    Str title;
    ui::IconId icon;
    int order;            // top-to-bottom position in the rail
    bool atBottom;        // pinned under the spacer (About)
    std::function<QWidget*(PageContext&)> create;
    // A submenu: its section's id. It has no rail entry; the section's page
    // lists it as a row, and the breadcrumb shows "Section > Submenu".
    QString parentId = {};
};

class PageRegistry {
public:
    static PageRegistry& instance();
    void add(PageDef def);
    // Sorted by `order`.
    std::vector<PageDef> pages() const;

private:
    std::vector<PageDef> m_pages;
};

struct PageRegistrar {
    explicit PageRegistrar(PageDef def) { PageRegistry::instance().add(std::move(def)); }
};

} // namespace lancue::settings_ui
