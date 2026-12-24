#pragma once

#include <memory>
#include <optional>

#include <QLabel>
#include <QScrollArea>
#include <QMargins>
#include <QPoint>
#include <QPointer>
#include <QScreen>
#include <QTimer>
#include <QStackedWidget>
#include <QWidget>

#include "app/settings_client.h"
#include "app/view_context.h"
#include "settings_window/attention_strip.h"
#include "settings_window/control_registry.h"
#include "settings_window/header_bar.h"
#include "settings_window/navigation_controller.h"
#include "settings_window/overlay_flyout.h"
#include "settings_window/search_results.h"
#include "settings_window/title_bar.h"
#include "lancueui/glass.h"
#include "settings_window/page_registry.h"
#include "settings_window/rail.h"

namespace lancue::settings_ui {

// The settings window: a frameless window with its own title bar, a floating
// rail on the start side, and header + page on the other.
// Sized from the screen it opens on and docked next to the taskbar.
class SettingsWindow : public QWidget {
    Q_OBJECT

public:
    SettingsWindow(UiContext& context, SettingsClient& client, QWidget* parent = nullptr);

    // Sizes the window for the screen under `anchor` (or the cursor), puts it
    // against the taskbar edge nearest the anchor, and shows it.
    void showNearTaskbar(const std::optional<QPoint>& anchor);

    // For a second launch: bring the open window forward without moving it.
    void bringToFront();

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildPages();
    void retranslate();
    void applyColors();
    void updateAttentionStrip();
    void showLocation(const NavEntry& entry);
    void placeRail();
    QPixmap captureBackdrop();
    void refreshRailBackdrop();
    void updateBreadcrumb();
    void runSearch(const QString& query);
    void closeSearchAndRestoreFocus();
    void installShortcuts();
    int pageIndex(const QString& pageId) const;
    void applyGeometryFor(QScreen* screen, const std::optional<QPoint>& anchor);
    QMargins frameMargins() const;
    void reconcileFrame();
    void applyFixedSize(QScreen* screen);
    void onScreenChanged(QScreen* screen);
    void resizeForNewScreen();

    UiContext& m_context;
    SettingsClient& m_client;

    std::unique_ptr<PageContext> m_pageContext;
    ControlRegistry m_controls;
    NavigationController m_nav;
    OverlayFlyout* m_flyout = nullptr;
    SearchResults* m_results = nullptr;
    QPointer<QWidget> m_focusBeforeSearch;
    bool m_applyingLocation = false;

    TitleBar* m_titleBar = nullptr;
    QWidget* m_body = nullptr;
    Rail* m_rail = nullptr;
    ui::GlassBackdrop m_glass = ui::GlassBackdrop::None;
    bool m_glassAsked = false;
    QStringList m_breadcrumbPages;
    std::vector<PageDef> m_topLevel;
    HeaderBar* m_header = nullptr;
    AttentionStrip* m_strip = nullptr;
    QStackedWidget* m_stack = nullptr;
    std::vector<QScrollArea*> m_scrolls;
    QTimer m_backdropTimer;
    bool m_capturingBackdrop = false;
    QWidget* m_content = nullptr; // the page column, right of the rail
    std::vector<PageDef> m_defs;

    // Outer (frame included) size. Worked out when the window first opens
    // and once more each time it is moved to a different monitor; it never
    // changes otherwise, and the user can't resize it.
    QSize m_outerSize;
    // True once the first placement has settled. Screen changes reported
    // before that are just the window being set up on its target screen.
    bool m_placementSettled = false;
    // Set when the window has entered another monitor; the resize waits until
    // the window has stopped moving so it doesn't jump under the cursor.
    bool m_screenChangePending = false;
    QTimer m_moveSettleTimer;
    QScreen* m_targetScreen = nullptr;
    std::optional<QPoint> m_anchor;
    QMargins m_usedFrame;
    bool m_reconciled = false;
};

} // namespace lancue::settings_ui
