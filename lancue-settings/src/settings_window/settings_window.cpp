#include "settings_window/settings_window.h"

#include <QCloseEvent>
#include <QCursor>
#include <QEvent>
#include <QFontInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QImage>
#include <QScrollBar>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

#include "app/core_process.h"
#include "corelib/logging/logger.h"
#include "corelib/ui/window_placement.h"
#include "lancueui/app_icon.h"
#include "lancueui/fonts.h"
#include "lancueui/glass.h"
#include "lancueui/theme.h"
#include "settings_window/controls/setting_row.h"
#include "settings_window/search_index.h"

namespace lancue::settings_ui {

namespace {

constexpr int kContentMaxWidth = 640;
constexpr int kWindowRadius = 8; // matches Windows 11's own window corners

// A thin scrollbar with rounded ends and no arrows, drawn by a stylesheet on
// the scrollbar itself (not on the page, so nothing else is restyled). The
// handle is 6 px and grows to 8 px under the mouse.
void styleScrollBar(QScrollBar* bar, const ui::Palette& p) {
    QColor idle = p.textSecondary;
    idle.setAlphaF(0.40f); // float: MSVC rejects double
    QColor hover = p.textSecondary;
    hover.setAlphaF(0.70f);
    const auto css = [](const QColor& c) { return c.name(QColor::HexArgb); };
    bar->setStyleSheet(QStringLiteral(
        "QScrollBar:vertical { background: transparent; border: none; width: 10px; margin: 4px 0 4px 0; }"
        "QScrollBar::handle:vertical { background: %1; border-radius: 3px; min-height: 36px; margin: 0 2px 0 2px; }"
        "QScrollBar::handle:vertical:hover { background: %2; border-radius: 4px; margin: 0 1px 0 1px; }"
        "QScrollBar::handle:vertical:pressed { background: %3; border-radius: 4px; margin: 0 1px 0 1px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; border: none; background: none; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }")
                           .arg(css(idle), css(hover), css(p.accent)));
}

// A page inside a scroll area that only shows a scrollbar when the page
// truly doesn't fit — a safety net, not the plan (pages are built to fit).
QScrollArea* hostPage(QWidget* page, UiContext& context) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    styleScrollBar(scroll->verticalScrollBar(), context.palette());
    QObject::connect(&context, &UiContext::themeChanged, scroll,
                     [scroll, &context]() { styleScrollBar(scroll->verticalScrollBar(), context.palette()); });

    auto* column = new QWidget;
    auto* outer = new QHBoxLayout(column);
    outer->setContentsMargins(context.metrics().pagePaddingH, context.metrics().pagePaddingV,
                              context.metrics().pagePaddingH, context.metrics().pagePaddingV);
    page->setMaximumWidth(kContentMaxWidth);
    outer->addStretch(1);
    outer->addWidget(page, 100);
    outer->addStretch(1);
    scroll->setWidget(column);

    QObject::connect(&context, &UiContext::densityChanged, column, [column, &context]() {
        column->layout()->setContentsMargins(context.metrics().pagePaddingH, context.metrics().pagePaddingV,
                                             context.metrics().pagePaddingH, context.metrics().pagePaddingV);
    });
    return scroll;
}

} // namespace

SettingsWindow::SettingsWindow(UiContext& context, SettingsClient& client, QWidget* parent)
    : QWidget(parent), m_context(context), m_client(client) {
    setWindowIcon(ui::makeAppIcon());
    setFocusPolicy(Qt::ClickFocus);

    // No system frame: the window draws its own title bar (Minimize and Close
    // only) and border. It is fixed-size, so there is no resize border either.
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
#ifdef Q_OS_WIN
    // Needed for rounded corners and for the glass (the places the window
    // leaves unpainted show the compositor's blur). Qt 6 allows it only on a
    // frameless window.
    setAttribute(Qt::WA_TranslucentBackground, true);
#endif

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(1, 1, 1, 1);
    root->setSpacing(0);

    m_titleBar = new TitleBar(m_context, this);
    root->addWidget(m_titleBar);

    m_body = new QWidget(this);
    auto* bodyLayout = new QHBoxLayout(m_body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    root->addWidget(m_body, 1);

    // The rail floats over this column; the column keeps the page clear of it.
    auto* railColumn = new QWidget(m_body);
    railColumn->setFixedWidth(Rail::kColumnWidth);
    bodyLayout->addWidget(railColumn);

    m_content = new QWidget(m_body);
    QWidget* content = m_content;
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    bodyLayout->addWidget(content, 1);

    m_header = new HeaderBar(m_context, content);
    contentLayout->addWidget(m_header);

    m_strip = new AttentionStrip(m_context, content);
    contentLayout->addWidget(m_strip);

    m_stack = new QStackedWidget(content);
    contentLayout->addWidget(m_stack, 1);

    // These float over the page, so none of them changes the page's height.
    m_flyout = new OverlayFlyout(m_context, content);
    m_results = new SearchResults(m_context, content);
    m_rail = new Rail(m_context, this);
    m_pageContext = std::make_unique<PageContext>(PageContext{m_context, m_client, m_controls, m_nav, *m_flyout});

    buildPages();

    connect(m_rail, &Rail::currentChanged, this, [this](int index) {
        if (!m_applyingLocation && index >= 0 && index < static_cast<int>(m_topLevel.size())) {
            m_nav.navigate(m_topLevel[static_cast<std::size_t>(index)].id);
        }
    });
    connect(m_rail, &Rail::glassShapeChanged, this, qOverload<>(&QWidget::update));
    // What the widened capsule frosts: the window without the rail, blurred.
    m_rail->setBackdropProvider([this]() { return captureBackdrop(); });
    m_backdropTimer.setSingleShot(true);
    m_backdropTimer.setInterval(30);
    connect(&m_backdropTimer, &QTimer::timeout, m_rail, &Rail::refreshBackdrop);
    connect(&m_nav, &NavigationController::locationChanged, this, &SettingsWindow::showLocation);
    connect(m_titleBar, &TitleBar::minimizeRequested, this, &QWidget::showMinimized);
    connect(m_titleBar, &TitleBar::closeRequested, this, &QWidget::close);
    connect(m_header, &HeaderBar::breadcrumbClicked, this, [this](int index) {
        if (index >= 0 && index < m_breadcrumbPages.size()) {
            m_nav.navigate(m_breadcrumbPages.at(index));
        }
    });

    // Search: typing filters, Up/Down/Enter choose, Esc closes.
    connect(m_header->searchBox(), &SearchBox::textChanged, this, &SettingsWindow::runSearch);
    connect(m_header->searchBox(), &SearchBox::navigationKey, this, [this](int key) {
        if (key == Qt::Key_Up) {
            m_results->moveSelection(-1);
        } else if (key == Qt::Key_Down) {
            m_results->moveSelection(1);
        } else if (key == Qt::Key_Return) {
            m_results->activateCurrent();
        } else {
            closeSearchAndRestoreFocus();
        }
    });
    connect(m_header, &HeaderBar::searchOpened, this, [this]() {
        m_results->reposition(m_header->geometry().bottom() + 1);
        m_focusBeforeSearch = nullptr;
    });
    connect(m_results, &SearchResults::hitChosen, this, [this](const SearchHit& hit) {
        m_header->closeSearch();
        m_results->setHits({}, QString());
        m_nav.navigate(hit.pageId, hit.controlId);
    });
    connect(m_header, &HeaderBar::searchClosed, this, [this]() { m_results->setHits({}, QString()); });

    installShortcuts();

    connect(&m_context, &UiContext::themeChanged, this, &SettingsWindow::applyColors);
    connect(&m_context, &UiContext::languageChanged, this, &SettingsWindow::retranslate);
    connect(&m_client, &SettingsClient::connectionStateChanged, this, &SettingsWindow::updateAttentionStrip);
    connect(&m_client, &SettingsClient::saveStateChanged, this, &SettingsWindow::updateAttentionStrip);
    connect(&m_client, &SettingsClient::defaultsRestored, this, [this]() {
        m_flyout->showMessage(text(Str::ResetBanner, m_context.language()), OverlayFlyout::Kind::Info, 8000,
                              text(Str::Undo, m_context.language()), [this]() { m_client.undo(); });
    });

    m_moveSettleTimer.setSingleShot(true);
    m_moveSettleTimer.setInterval(250);
    connect(&m_moveSettleTimer, &QTimer::timeout, this, &SettingsWindow::resizeForNewScreen);

    qApp->installEventFilter(this);

    applyColors();
    retranslate();
    m_nav.navigate(m_topLevel.front().id);
}

void SettingsWindow::installShortcuts() {
    const auto add = [this](const QKeySequence& keys, std::function<void()> action) {
        auto* shortcut = new QShortcut(keys, this);
        connect(shortcut, &QShortcut::activated, this, std::move(action));
    };
    // Ctrl+1..9 jump to a section.
    for (int i = 0; i < 9; ++i) {
        add(QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_1 + i)), [this, i]() {
            if (i < static_cast<int>(m_topLevel.size())) {
                m_nav.navigate(m_topLevel.at(static_cast<std::size_t>(i)).id);
            }
        });
    }
    add(QKeySequence(Qt::CTRL | Qt::Key_K), [this]() { m_header->openSearch(); });
    add(QKeySequence::Find, [this]() { m_header->openSearch(); });
    // Up the breadcrumb: control -> page -> section.
    add(QKeySequence(Qt::ALT | Qt::Key_Left), [this]() { m_nav.up(); });
    add(QKeySequence(Qt::ALT | Qt::Key_Up), [this]() { m_nav.up(); });
    add(QKeySequence::Undo, [this]() { m_client.undo(); });
    // Two explicit keys, not QKeySequence::Redo: on Windows that standard key
    // already includes Ctrl+Y, and registering it twice makes Qt treat the
    // shortcut as ambiguous and fire neither.
    add(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), [this]() { m_client.redo(); });
    add(QKeySequence(Qt::CTRL | Qt::Key_Y), [this]() { m_client.redo(); });
}

int SettingsWindow::pageIndex(const QString& pageId) const {
    for (std::size_t i = 0; i < m_defs.size(); ++i) {
        if (m_defs[i].id == pageId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void SettingsWindow::buildPages() {
    m_defs = PageRegistry::instance().pages();
    // Submenus are pages too (they live in the stack) but have no rail entry.
    m_nav.setParentLookup([this](const QString& pageId) {
        const int index = pageIndex(pageId);
        return index < 0 ? QString() : m_defs[static_cast<std::size_t>(index)].parentId;
    });
    for (const PageDef& def : m_defs) {
        if (def.parentId.isEmpty()) {
            m_topLevel.push_back(def);
            m_rail->addItem(text(def.title, m_context.language()), def.icon, def.atBottom);
        }
        QScrollArea* scroll = hostPage(def.create(*m_pageContext), m_context);
        m_scrolls.push_back(scroll);
        m_stack->addWidget(scroll);
    }
}

void SettingsWindow::showLocation(const NavEntry& entry) {
    refreshRailBackdrop();
    const int index = pageIndex(entry.pageId);
    if (index < 0) {
        return;
    }
    // The rail marks the section a submenu belongs to.
    const QString section = m_nav.sectionOf(entry.pageId);
    for (std::size_t i = 0; i < m_topLevel.size(); ++i) {
        if (m_topLevel[i].id == section) {
            m_applyingLocation = true;
            m_rail->setCurrent(static_cast<int>(i));
            m_applyingLocation = false;
        }
    }
    m_stack->setCurrentIndex(index);
    updateBreadcrumb();

    if (entry.controlId.isEmpty()) {
        return;
    }
    // Bring the control into view, give it focus, and outline its row.
    if (const ControlDef* def = m_controls.find(entry.pageId, entry.controlId); def && def->row) {
        QScrollArea* scroll = m_scrolls.at(static_cast<std::size_t>(index));
        scroll->ensureVisible(0, def->row->mapTo(scroll->widget(), QPoint(0, 0)).y(), 0, 24);
        if (auto* row = qobject_cast<SettingRow*>(def->row.data())) {
            if (row->control() && row->control()->isEnabled()) {
                row->control()->setFocus(Qt::ShortcutFocusReason);
            }
            row->flash();
        }
    }
}

void SettingsWindow::updateBreadcrumb() {
    const NavEntry* now = m_nav.current();
    if (!now) {
        return;
    }
    QStringList titles;
    m_breadcrumbPages.clear();
    for (const QString& pageId : m_nav.pageChain(now->pageId)) {
        const int index = pageIndex(pageId);
        if (index >= 0) {
            titles << text(m_defs[static_cast<std::size_t>(index)].title, m_context.language());
            m_breadcrumbPages << pageId;
        }
    }
    if (!now->controlId.isEmpty()) {
        if (const ControlDef* def = m_controls.find(now->pageId, now->controlId)) {
            titles << text(def->title, m_context.language());
            m_breadcrumbPages << now->pageId; // the last segment is where we are
        }
    }
    m_header->setSegments(titles);
}

void SettingsWindow::runSearch(const QString& query) {
    m_results->reposition(m_header->geometry().bottom() + 1);
    m_results->setHits(searchSettings(m_controls, m_defs, query, m_context.language()), query);
}

void SettingsWindow::closeSearchAndRestoreFocus() {
    m_header->closeSearch();
    if (m_focusBeforeSearch) {
        m_focusBeforeSearch->setFocus(Qt::OtherFocusReason);
    }
}

bool SettingsWindow::eventFilter(QObject* watched, QEvent* event) {
    // The mouse's Back button goes up one level. The window sees it through
    // the application-wide filter because child widgets receive it first.
    if (event->type() == QEvent::MouseButtonPress && isActiveWindow()) {
        if (static_cast<QMouseEvent*>(event)->button() == Qt::BackButton) {
            m_nav.up();
            return true;
        }
    }
    // While the rail is widened, its frosted backdrop follows the page: any
    // repaint of the page (scrolling with the wheel, a hover, a toast) asks for
    // a fresh copy, at most every 30 ms. Nothing runs while nothing changes.
    if (event->type() == QEvent::Paint && !m_capturingBackdrop && m_rail->isExpanded()) {
        if (auto* widget = qobject_cast<QWidget*>(watched); widget && m_content->isAncestorOf(widget)) {
            if (!m_backdropTimer.isActive()) {
                m_backdropTimer.start();
            }
        }
    }
    // A press anywhere in this window but on the rail's own shapes (page,
    // controls, empty window, title bar) closes a widened rail. The press still
    // goes on to what was clicked, so one click does both.
    if (event->type() == QEvent::MouseButtonPress && m_rail->isExpanded()) {
        if (auto* widget = qobject_cast<QWidget*>(watched);
            widget && widget->window() == this && widget != m_rail && !m_rail->isAncestorOf(widget)) {
            m_rail->setExpanded(false);
        }
    }
    // Remember where focus was when search opens, to return there on Esc.
    if (event->type() == QEvent::FocusIn && !m_header->isSearchOpen()) {
        if (auto* widget = qobject_cast<QWidget*>(watched); widget && widget->window() == this &&
                                                           !m_header->searchBox()->isAncestorOf(widget) && widget != m_header->searchBox()) {
            m_focusBeforeSearch = widget;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SettingsWindow::retranslate() {
    setWindowTitle(text(Str::WindowTitle, m_context.language()));
    for (std::size_t i = 0; i < m_topLevel.size(); ++i) {
        m_rail->setTitle(static_cast<int>(i), text(m_topLevel[i].title, m_context.language()));
    }
    updateBreadcrumb();
    updateAttentionStrip();

    const QFont probe = ui::makeFont(ui::tokens::kBody, ui::FontWeight::Medium, m_context.language());
    logInfo(QStringLiteral("SettingsWindow: UI font for this language asks for [%1], Qt resolves it to '%2'")
                .arg(probe.families().join(QStringLiteral(", ")), QFontInfo(probe).family()));
}

void SettingsWindow::refreshRailBackdrop() {
    if (m_rail->isExpanded()) {
        // After the page has switched (the caller runs this right after).
        QTimer::singleShot(0, m_rail, &Rail::refreshBackdrop);
    }
}

void SettingsWindow::applyColors() {
    ui::applyPageColors(*this, m_context.palette());
    refreshRailBackdrop();
    // The window paints its own background (it leaves the glass unpainted).
    setAutoFillBackground(false);
    if (m_glass != ui::GlassBackdrop::None && windowHandle()) {
        ui::enableWindowGlass(winId(), m_context.theme().isDark());
    }
    updateAttentionStrip();
    update();
}

void SettingsWindow::updateAttentionStrip() {
    const i18n::AppLanguage lang = m_context.language();
    if (m_client.connectionState() != ConnectionState::Connected) {
        m_strip->setMessage(text(Str::NotRunning, lang), text(Str::StartCore, lang), [this]() {
            // Say so when it can't start; a button that does nothing looks broken.
            if (!startCoreProcess()) {
                m_flyout->showMessage(text(Str::SvcStartFailed, m_context.language()), OverlayFlyout::Kind::Error);
            }
        });
    } else if (m_client.saveState() == SaveState::Failed) {
        m_strip->setMessage(text(Str::SaveFailed, lang), text(Str::TryAgain, lang), [this]() { m_client.retrySave(); });
    } else {
        m_strip->setMessage(QString());
    }
}

QPixmap SettingsWindow::captureBackdrop() {
    // The window as it looks without the rail (page color plus the page), then
    // blurred by shrinking and enlarging it. Taken once when the rail widens
    // (and again if the page changes meanwhile); nothing runs while it just
    // sits there, and the OS's own blur is still what the collapsed capsule uses.
    const qreal dpr = devicePixelRatioF();
    QPixmap pm((QSizeF(size()) * dpr).toSize());
    pm.setDevicePixelRatio(dpr);
    pm.fill(m_context.palette().surfacePage);
    m_capturingBackdrop = true; // rendering sends paint events; don't react to our own
    {
        QPainter painter(&pm);
        m_content->render(&painter, m_content->mapTo(this, QPoint(0, 0)));
    }
    m_capturingBackdrop = false;
    QImage image = pm.toImage();
    const QSize full = image.size();
    constexpr int kBlurShrink = 7;
    const QSize small(qMax(1, full.width() / kBlurShrink), qMax(1, full.height() / kBlurShrink));
    image = image.scaled(small, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                .scaled(full, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPixmap blurred = QPixmap::fromImage(image);
    blurred.setDevicePixelRatio(dpr);
    return blurred;
}

void SettingsWindow::placeRail() {
    // Below the title bar, inside the 1px border.
    m_rail->setBodyRect(m_body->geometry());
}

void SettingsWindow::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Rounded corners only when the window is translucent (Windows); elsewhere
    // the window is an ordinary opaque rectangle.
    const qreal radius = testAttribute(Qt::WA_TranslucentBackground) ? kWindowRadius : 0;
    QPainterPath shape;
    shape.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    // With glass, the capsule shapes stay unpainted so the compositor's blur
    // shows through them; the rail draws its own tint there.
    QPainterPath fill = shape;
    if (m_glass != ui::GlassBackdrop::None) {
        fill = fill.subtracted(m_rail->glassPath());
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(p.surfacePage);
    painter.drawPath(fill);

    painter.setPen(QPen(p.borderControl, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shape);
}

QMargins SettingsWindow::frameMargins() const {
    const QRect outer = frameGeometry();
    const QRect inner = geometry();
    return QMargins(inner.left() - outer.left(), inner.top() - outer.top(), outer.right() - inner.right(),
                    outer.bottom() - inner.bottom());
}

void SettingsWindow::applyFixedSize(QScreen* screen) {
    // The window and its frame are measured separately: the formula is for
    // the whole window including title bar and borders.
    const QMargins frame = frameMargins();
    m_usedFrame = frame;
    setFixedSize(m_outerSize.width() - frame.left() - frame.right(), m_outerSize.height() - frame.top() - frame.bottom());
    Q_UNUSED(screen);
}

void SettingsWindow::applyGeometryFor(QScreen* screen, const std::optional<QPoint>& anchor) {
    const QRect available = screen->availableGeometry();
    // Measured here for the first screen only (and again in
    // resizeForNewScreen() for a different monitor).
    if (!m_outerSize.isValid()) {
        m_outerSize = ui::settingsWindowSizeFor(available);
    }
    const QSize outer = m_outerSize;

    applyFixedSize(screen);
    const QMargins frame = m_usedFrame;
    const QPoint topLeft = ui::placeNearTaskbar(screen->geometry(), available, outer, anchor);
    move(topLeft + QPoint(frame.left(), frame.top()));

    // Sizing and placement are the parts that can only be judged on the real
    // screen, so record every number that went into them.
    logInfo(QStringLiteral("SettingsWindow: screen %1x%2 at (%3,%4), available %5x%6 at (%7,%8), scale %9, anchor %10; "
                           "outer %11x%12, frame L%13 T%14 R%15 B%16; fixed size now %17x%18 at (%19,%20)")
                .arg(screen->geometry().width()).arg(screen->geometry().height())
                .arg(screen->geometry().x()).arg(screen->geometry().y())
                .arg(available.width()).arg(available.height()).arg(available.x()).arg(available.y())
                .arg(screen->devicePixelRatio())
                .arg(anchor ? QStringLiteral("(%1,%2)").arg(anchor->x()).arg(anchor->y()) : QStringLiteral("none"))
                .arg(outer.width()).arg(outer.height())
                .arg(frame.left()).arg(frame.top()).arg(frame.right()).arg(frame.bottom())
                .arg(width()).arg(height()).arg(x()).arg(y()));
}

void SettingsWindow::showNearTaskbar(const std::optional<QPoint>& anchor) {
    m_anchor = anchor;
    QScreen* screen = anchor ? QGuiApplication::screenAt(*anchor) : nullptr;
    if (!screen) {
        screen = QGuiApplication::screenAt(QCursor::pos());
    }
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    m_targetScreen = screen;

    // Creating the native window first gives the real frame size on Windows
    // and macOS; windowHandle()->setScreen makes it open at the target
    // screen's scale instead of the primary's.
    winId();
    if (windowHandle()) {
        windowHandle()->setScreen(screen);
    }
    applyGeometryFor(screen, anchor);
    show();
    raise();
    activateWindow();
}

void SettingsWindow::reconcileFrame() {
    if (m_targetScreen && frameMargins() != m_usedFrame) {
        if (!m_placementSettled) {
            applyGeometryFor(m_targetScreen, m_anchor);
        } else {
            // After the user may have moved the window: fix the size only,
            // keeping the top-left corner of the frame where it is.
            const QPoint frameTopLeft = frameGeometry().topLeft();
            applyFixedSize(m_targetScreen);
            move(frameTopLeft + QPoint(m_usedFrame.left(), m_usedFrame.top()));
        }
    }
    if (!m_placementSettled) {
        m_placementSettled = true;
        // Now that placement has settled, a screen change means the user
        // really moved the window to another monitor.
        if (windowHandle()) {
            connect(windowHandle(), &QWindow::screenChanged, this, &SettingsWindow::onScreenChanged, Qt::UniqueConnection);
        }
    }
}

void SettingsWindow::onScreenChanged(QScreen* screen) {
    if (!m_placementSettled || !screen || screen == m_targetScreen) {
        return;
    }
    m_screenChangePending = true;
    m_moveSettleTimer.start();
}

void SettingsWindow::moveEvent(QMoveEvent* event) {
    QWidget::moveEvent(event);
    // Still being dragged: wait for it to stop.
    if (m_screenChangePending) {
        m_moveSettleTimer.start();
    }
}

void SettingsWindow::resizeForNewScreen() {
    m_screenChangePending = false;
    QScreen* screen = windowHandle() ? windowHandle()->screen() : nullptr;
    if (!screen || screen == m_targetScreen) {
        return;
    }
    m_targetScreen = screen;

    // The second (and last) time the size is measured: for the monitor the
    // window now lives on. It keeps the spot the user dropped it on, pulled
    // back inside the new screen's usable area.
    const QRect available = screen->availableGeometry();
    m_outerSize = ui::settingsWindowSizeFor(available);
    const QPoint frameTopLeft = frameGeometry().topLeft();
    applyFixedSize(screen);
    move(ui::clampIntoArea(available, m_outerSize, frameTopLeft) + QPoint(m_usedFrame.left(), m_usedFrame.top()));

    logInfo(QStringLiteral("SettingsWindow: moved to another monitor (%1x%2, scale %3); resized to outer %4x%5")
                .arg(screen->geometry().width()).arg(screen->geometry().height()).arg(screen->devicePixelRatio())
                .arg(m_outerSize.width()).arg(m_outerSize.height()));

    // The new monitor can have a different frame size (DPI); check once.
    QTimer::singleShot(0, this, &SettingsWindow::reconcileFrame);
}

void SettingsWindow::bringToFront() {
    if (isMinimized()) {
        showNormal();
    }
    raise();
    activateWindow();
}

void SettingsWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    m_context.setDensity(ui::tokens::densityForClientHeight(height()));
    placeRail();
}

void SettingsWindow::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!m_glassAsked && windowHandle()) {
        m_glassAsked = true;
        // The window now has a native handle. Ask the OS for a blurred
        // backdrop; what it grants decides how the capsule is painted.
        m_glass = ui::enableWindowGlass(winId(), m_context.theme().isDark());
        m_rail->setGlassActive(m_glass != ui::GlassBackdrop::None);
        logInfo(QStringLiteral("SettingsWindow: glass backdrop = %1")
                    .arg(m_glass == ui::GlassBackdrop::Acrylic ? QStringLiteral("acrylic")
                                                               : (m_glass == ui::GlassBackdrop::BlurBehind ? QStringLiteral("blur-behind")
                                                                                                           : QStringLiteral("none"))));
        update();
    }
    placeRail();
    // Nothing starts focused (otherwise the first control, the search button,
    // would open with a focus ring); Tab moves in from here.
    setFocus(Qt::OtherFocusReason);
    if (!m_reconciled && m_targetScreen) {
        m_reconciled = true;
        // The frame is only certain once the window is on screen (X11 reports
        // it late). Fix the geometry once if it turned out different.
        QTimer::singleShot(0, this, &SettingsWindow::reconcileFrame);
    }
}

void SettingsWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LayoutDirectionChange) {
        updateAttentionStrip();
        placeRail();
    }
    QWidget::changeEvent(event);
}

void SettingsWindow::closeEvent(QCloseEvent* event) {
    // "Quit LanCue completely" also ends the background service; the other
    // choice only closes this window. Either way the client finishes any
    // pending save first (the shutdown request goes out behind it).
    if (m_client.settings().closeAction == QStringLiteral("quit")) {
        m_client.shutdownCore();
    }
    hide();
    m_client.flushAndQuit();
    event->accept();
}

} // namespace lancue::settings_ui
