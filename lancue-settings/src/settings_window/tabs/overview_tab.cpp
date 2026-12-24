#include <QEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QVBoxLayout>

#include "corelib/platform/IGlobalHotkeyManager.h"
#include "corelib/ui/hotkey_rules.h"
#include "corelib/ui/layout_color_palette.h"
#include "corelib/ui/toast_monitor_mode.h"
#include "corelib/ui/toast_position.h"
#include "lancueui/fonts.h"
#include "settings_window/controls/toggle.h"
#include "settings_window/page_registry.h"

namespace lancue::settings_ui {

namespace {

const QString kPage = QStringLiteral("overview");

constexpr int kShortcutTotal = 9;

// A small rounded label: running state, language, theme.
class Chip : public QWidget {
    Q_OBJECT

public:
    Chip(UiContext& context, QWidget* parent = nullptr) : QWidget(parent), m_context(context) {
        setFixedHeight(28);
        connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    }

    // `dot` is shown before the text when valid.
    void set(const QString& text, const QColor& dot, bool clickable) {
        m_text = text;
        m_dot = dot;
        m_clickable = clickable;
        setFocusPolicy(clickable ? Qt::StrongFocus : Qt::NoFocus);
        setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
        setAccessibleName(text);
        updateGeometry();
        update();
    }

    QSize sizeHint() const override {
        const QFontMetrics metrics(font());
        return QSize(metrics.horizontalAdvance(m_text) + 24 + (m_dot.isValid() ? 14 : 0), 28);
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent*) override {
        const ui::Palette& p = m_context.palette();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(hasFocus() ? p.accent : p.borderSubtle, hasFocus() ? 2 : 1));
        painter.setBrush(p.surfaceCard);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), height() / 2.0 - 1, height() / 2.0 - 1);
        painter.setFont(font());
        QRect textRect = rect().adjusted(12, 0, -12, 0);
        if (m_dot.isValid()) {
            const qreal dotX = isRightToLeft() ? width() - 12 - 4 : 12 + 4;
            painter.setPen(Qt::NoPen);
            painter.setBrush(m_dot);
            painter.drawEllipse(QPointF(dotX, height() / 2.0), 4, 4);
            textRect = isRightToLeft() ? textRect.adjusted(0, 0, -14, 0) : textRect.adjusted(14, 0, 0, 0);
        }
        painter.setPen(p.textPrimary);
        painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignAbsolute | (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft), m_text);
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (m_clickable && event->button() == Qt::LeftButton) {
            emit clicked();
        }
    }
    void keyPressEvent(QKeyEvent* event) override {
        if (m_clickable && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space)) {
            emit clicked();
            return;
        }
        QWidget::keyPressEvent(event);
    }
    void changeEvent(QEvent* event) override {
        if (event->type() == QEvent::FontChange) {
            updateGeometry();
        }
        QWidget::changeEvent(event);
    }

private:
    UiContext& m_context;
    QString m_text;
    QColor m_dot;
    bool m_clickable = false;
};

// What a tile can show in its body.
struct Cell {
    QString label;
    QString value;
};

// One section at a glance: title, status pill, optional on/off switch, a few
// label/value pairs, and an optional little picture. Click opens the page.
class Tile : public QWidget {
    Q_OBJECT

public:
    enum class Extra { None, MiniScreen, Badges, Keycaps };

    Tile(UiContext& context, const QString& pageId, QWidget* parent = nullptr)
        : QWidget(parent), m_context(context), m_pageId(pageId) {
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
        connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
        connect(&m_context, &UiContext::densityChanged, this, [this]() {
            updateGeometry();
            layoutSwitch();
            update();
        });
    }

    void enableSwitch() {
        m_switch = new Toggle(m_context, this);
        connect(m_switch, &QAbstractButton::toggled, this, &Tile::switchToggled);
        layoutSwitch();
    }
    Toggle* switchControl() const { return m_switch; }

    void setTitle(const QString& title) { m_title = title; update(); }
    // Pill text; empty = none. `on` picks its colors.
    void setPill(const QString& text, bool on) { m_pill = text; m_pillOn = on; update(); }
    void setCells(const std::vector<Cell>& cells) {
        m_cells = cells;
        updateGeometry();
        update();
    }
    void setDimmed(bool dimmed) { m_dimmed = dimmed; update(); }
    void setWarning(bool warning) { m_warning = warning; update(); }
    void setExtra(Extra extra) { m_extra = extra; updateGeometry(); update(); }
    // For Extra::MiniScreen: 0..8.
    void setMiniScreenIndex(int index) { m_miniIndex = index; update(); }
    // For Extra::Badges: layout id -> swatch (0 none), in display order.
    void setBadges(const std::vector<std::pair<QString, int>>& badges) { m_badges = badges; update(); }
    // For Extra::Keycaps.
    void setKeycaps(const QStringList& caps, const QString& caption) { m_caps = caps; m_capCaption = caption; update(); }

    int pad() const {
        switch (m_context.density()) {
            case ui::tokens::Density::Regular: return 14;
            case ui::tokens::Density::Compact: return 12;
            default: return 10;
        }
    }
    bool roomy() const { return m_context.density() == ui::tokens::Density::Regular; }
    bool tight() const { return m_context.density() == ui::tokens::Density::Tight; }

    QSize sizeHint() const override {
        const int gap = roomy() ? 8 : 6;
        int rows = static_cast<int>((m_cells.size() + 1) / 2);
        if (m_pageId == QStringLiteral("notifications") && tight()) {
            rows = 1; // second row dropped in Tight
        }
        int body = rows * 20 + (rows > 1 ? 4 : 0);
        if (m_extra == Extra::Badges) {
            body = qMax(body, 24);
        }
        if (m_extra == Extra::Keycaps && roomy()) {
            body += 4 + 28;
        }
        if (m_extra == Extra::MiniScreen && !tight()) {
            body = qMax(body, 44);
        }
        return QSize(200, pad() + 28 + gap + body + pad());
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void opened(const QString& pageId);
    void switchToggled(bool on);

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        layoutSwitch();
    }
    void enterEvent(QEnterEvent* event) override { m_hover = true; update(); QWidget::enterEvent(event); }
    void leaveEvent(QEvent* event) override { m_hover = false; m_pressed = false; update(); QWidget::leaveEvent(event); }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && isEnabled()) {
            m_pressed = true;
            update();
        }
    }
    void mouseReleaseEvent(QMouseEvent* event) override {
        const bool fire = m_pressed && rect().contains(event->position().toPoint()) && event->button() == Qt::LeftButton;
        m_pressed = false;
        update();
        if (fire) {
            emit opened(m_pageId);
        }
    }
    void keyPressEvent(QKeyEvent* event) override {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            emit opened(m_pageId);
            return;
        }
        QWidget::keyPressEvent(event);
    }
    void changeEvent(QEvent* event) override {
        if (event->type() == QEvent::EnabledChange || event->type() == QEvent::LayoutDirectionChange) {
            layoutSwitch();
            update();
        }
        QWidget::changeEvent(event);
    }

    void paintEvent(QPaintEvent*) override {
        const ui::Palette& p = m_context.palette();
        const i18n::AppLanguage lang = m_context.language();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

        painter.setPen(QPen(hasFocus() ? p.accent : (m_hover ? p.borderControl : p.borderSubtle), hasFocus() ? 2 : 1));
        painter.setBrush(m_pressed ? p.surfaceSunken : p.surfaceCard);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusLg, ui::tokens::kRadiusLg);

        const bool rtl = isRightToLeft();
        const auto vis = [&](const QRect& r) { return QStyle::visualRect(layoutDirection(), rect(), r); };
        const Qt::Alignment startAlign = Qt::AlignAbsolute | (rtl ? Qt::AlignRight : Qt::AlignLeft);
        const int pd = pad();

        // Header: title, pill ... switch, chevron.
        const QFont titleFont = ui::makeFont(ui::tokens::kTitle, ui::FontWeight::SemiBold, lang);
        painter.setFont(titleFont);
        painter.setPen(p.textPrimary);
        const int titleW = QFontMetrics(titleFont).horizontalAdvance(m_title);
        const QRect headerRow(pd, pd, width() - 2 * pd, 28);
        const QRect titleRect = QRect(headerRow.left(), headerRow.top(), titleW + 2, headerRow.height());
        painter.drawText(vis(titleRect), Qt::AlignVCenter | startAlign, m_title);

        int x = titleRect.right() + 10;
        if (!m_pill.isEmpty()) {
            const QFont pillFont = ui::makeFont(ui::tokens::kCaption, ui::FontWeight::SemiBold, lang);
            const int w = QFontMetrics(pillFont).horizontalAdvance(m_pill) + 20;
            const QRect pill(x, headerRow.top() + 2, w, 24);
            painter.setPen(Qt::NoPen);
            painter.setBrush(m_pillOn ? p.accentSoft : p.surfaceSunken);
            painter.drawRoundedRect(vis(pill), 12, 12);
            painter.setFont(pillFont);
            painter.setPen(m_pillOn ? p.textAccent : p.textSecondary);
            painter.drawText(vis(pill), Qt::AlignCenter, m_pill);
        }
        // Chevron at the end edge.
        painter.save();
        const QRect chevron = vis(QRect(width() - pd - 16, headerRow.top() + 6, 16, 16));
        if (rtl) {
            painter.translate(chevron.center().x() * 2.0, 0);
            painter.scale(-1, 1);
        }
        ui::paintIcon(painter, ui::IconId::Forward, chevron, p.textSecondary);
        painter.restore();

        // Body: label/value cells, two per row.
        const int gap = roomy() ? 8 : 6;
        const int bodyTop = headerRow.bottom() + 1 + gap;
        const QFont labelFont = ui::makeFont(ui::tokens::kCaption, ui::FontWeight::Regular, lang);
        const QFont valueFont = ui::makeFont(ui::tokens::kValue, ui::FontWeight::SemiBold, lang);
        int maxRows = static_cast<int>((m_cells.size() + 1) / 2);
        if (m_pageId == QStringLiteral("notifications") && tight()) {
            maxRows = 1;
        }
        const bool reserveMini = m_extra == Extra::MiniScreen && !tight();
        const int cellsRight = reserveMini ? width() - pd - 72 - 12 : width() - pd;
        const int colWidth = (cellsRight - pd - 12) / 2;
        for (std::size_t i = 0; i < m_cells.size(); ++i) {
            const int row = static_cast<int>(i / 2);
            const int col = static_cast<int>(i % 2);
            if (row >= maxRows) {
                break;
            }
            const int cx = pd + col * (colWidth + 12);
            const int cy = bodyTop + row * 24;
            const QFont& lf = labelFont;
            painter.setFont(lf);
            painter.setPen(p.textSecondary);
            const QString label = m_cells[i].label;
            const int labelW = label.isEmpty() ? 0 : QFontMetrics(lf).horizontalAdvance(label) + 6;
            painter.drawText(vis(QRect(cx, cy, labelW, 20)), Qt::AlignVCenter | startAlign, label);
            painter.setFont(valueFont);
            painter.setPen(m_warning ? p.statusWarning : (m_dimmed ? p.textSecondary : p.textPrimary));
            const QString value = QFontMetrics(valueFont).elidedText(m_cells[i].value, Qt::ElideRight, qMax(10, colWidth - labelW));
            painter.drawText(vis(QRect(cx + labelW, cy, qMax(10, colWidth - labelW), 20)), Qt::AlignVCenter | startAlign, value);
        }

        if (reserveMini) {
            drawMiniScreen(painter, vis(QRect(width() - pd - 72, bodyTop, 72, 44)));
        }
        if (m_extra == Extra::Badges) {
            drawBadges(painter, bodyTop, vis);
        }
        if (m_extra == Extra::Keycaps && roomy()) {
            drawKeycaps(painter, bodyTop + 24, vis);
        }
    }

private:
    void layoutSwitch() {
        if (!m_switch) {
            return;
        }
        const int pd = pad();
        const QSize s = m_switch->sizeHint();
        // Left of the chevron (on the end side), centered on the header row.
        QRect r(width() - pd - 16 - 10 - s.width(), pd + (28 - s.height()) / 2, s.width(), s.height());
        r = QStyle::visualRect(layoutDirection(), rect(), r);
        m_switch->setGeometry(r);
    }

    void drawMiniScreen(QPainter& painter, const QRect& r) {
        const ui::Palette& p = m_context.palette();
        painter.setPen(QPen(p.borderControl, 1));
        painter.setBrush(p.surfaceSunken);
        painter.drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5), 5, 5);
        const int col = m_miniIndex % 3;
        const int row = m_miniIndex / 3;
        // The picture is a physical screen: never mirrored.
        const QRectF inner = QRectF(r).adjusted(5, 5, -5, -5);
        const QPointF c(inner.left() + inner.width() * (col + 0.5) / 3.0, inner.top() + inner.height() * (row + 0.5) / 3.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_dimmed ? p.borderControl : p.accent);
        painter.drawRoundedRect(QRectF(c.x() - 9, c.y() - 4, 18, 8), 4, 4);
    }

    template <class Vis>
    void drawBadges(QPainter& painter, int bodyTop, Vis vis) {
        const ui::Palette& p = m_context.palette();
        // Badges sit after the "N layouts" cell.
        const int pd = pad();
        const QFont valueFont = ui::makeFont(ui::tokens::kValue, ui::FontWeight::SemiBold, m_context.language());
        const int textW = m_cells.empty() ? 0 : QFontMetrics(valueFont).horizontalAdvance(m_cells.front().value) + 16;
        int x = pd + textW;
        const std::size_t shown = qMin<std::size_t>(m_badges.size(), 6);
        painter.setFont(ui::makeFont(ui::tokens::kCaption, ui::FontWeight::SemiBold, i18n::AppLanguage::English));
        for (std::size_t i = 0; i < shown; ++i) {
            const QRect badge(x, bodyTop - 2, 32, 24);
            painter.setPen(Qt::NoPen);
            const int swatch = m_badges[i].second;
            painter.setBrush(swatch > 0 ? QColor(ui::layoutColorSwatchHex(swatch)) : p.surfaceSunken);
            painter.drawRoundedRect(vis(badge), 6, 6);
            painter.setPen(swatch > 0 ? QColor(Qt::white) : p.textPrimary);
            painter.drawText(vis(badge), Qt::AlignCenter, i18n::layoutBadgeCode(m_badges[i].first));
            x += 36;
        }
        if (m_badges.size() > shown) {
            painter.setPen(p.textSecondary);
            painter.drawText(vis(QRect(x, bodyTop - 2, 36, 24)), Qt::AlignVCenter | Qt::AlignAbsolute | (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft),
                             QStringLiteral("+%1").arg(m_badges.size() - shown));
        }
    }

    template <class Vis>
    void drawKeycaps(QPainter& painter, int top, Vis vis) {
        const ui::Palette& p = m_context.palette();
        const int pd = pad();
        const QFont capFont = ui::makeFont(ui::tokens::kCaption, ui::FontWeight::SemiBold, i18n::AppLanguage::English);
        const QFontMetrics metrics(capFont);
        painter.setFont(capFont);
        int x = pd;
        // The caps are physical keys: always left-to-right, but the block as a
        // whole starts on the start side.
        for (const QString& cap : m_caps) {
            const int w = qMax(28, metrics.horizontalAdvance(cap) + 18);
            const QRect r(x, top, w, 28);
            painter.setPen(QPen(p.borderControl, 1));
            painter.setBrush(p.surfaceKeycap);
            const QRect placed = isRightToLeft() ? QRect(width() - x - w, top, w, 28) : r;
            painter.drawRoundedRect(QRectF(placed).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
            painter.setPen(p.textPrimary);
            painter.drawText(placed, Qt::AlignCenter, cap);
            x += w + 4;
        }
        Q_UNUSED(vis);
        const QFont labelFont = ui::makeFont(ui::tokens::kCaption, ui::FontWeight::Regular, m_context.language());
        painter.setFont(labelFont);
        painter.setPen(p.textSecondary);
        const QRect captionRect = QRect(x + 8, top, qMax(0, width() - pd - x - 8), 28);
        painter.drawText(isRightToLeft() ? QRect(pd, top, qMax(0, width() - x - 8 - pd), 28) : captionRect,
                         Qt::AlignVCenter | Qt::AlignAbsolute | (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft), m_capCaption);
    }

    UiContext& m_context;
    QString m_pageId;
    QString m_title;
    QString m_pill;
    bool m_pillOn = false;
    std::vector<Cell> m_cells;
    bool m_dimmed = false;
    bool m_warning = false;
    Extra m_extra = Extra::None;
    int m_miniIndex = 8;
    std::vector<std::pair<QString, int>> m_badges;
    QStringList m_caps;
    QString m_capCaption;
    Toggle* m_switch = nullptr;
    bool m_hover = false;
    bool m_pressed = false;
};

QString durationText(int ms, i18n::AppLanguage lang) {
    return ms < 0 ? text(Str::UntilClosed, lang) : formatSeconds(ms, lang);
}

class OverviewPage : public QWidget {
public:
    explicit OverviewPage(PageContext& context) : m_context(context) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        auto* chips = new QHBoxLayout;
        chips->setSpacing(ui::tokens::kSpace2);
        m_running = new Chip(m_context.ui);
        m_language = new Chip(m_context.ui);
        m_theme = new Chip(m_context.ui);
        chips->addWidget(m_running);
        chips->addWidget(m_language);
        chips->addWidget(m_theme);
        chips->addStretch(1);
        layout->addLayout(chips);
        m_tilesLayout = new QVBoxLayout;
        layout->addLayout(m_tilesLayout);
        layout->addStretch(1);
        m_pageLayout = layout;

        m_notifications = addTile(QStringLiteral("notifications"), Tile::Extra::MiniScreen, true);
        m_cursor = addTile(QStringLiteral("cursor"), Tile::Extra::None, true);
        m_layouts = addTile(QStringLiteral("layouts"), Tile::Extra::Badges, false);
        m_shortcuts = addTile(QStringLiteral("shortcuts"), Tile::Extra::Keycaps, false);

        connect(m_notifications, &Tile::switchToggled, this, [this](bool on) { m_context.client.setToastEnabled(on); });
        connect(m_cursor, &Tile::switchToggled, this, [this](bool on) { m_context.client.setFollowerEnabled(on); });
        connect(m_language, &Chip::clicked, this, [this]() { m_context.nav.navigate(QStringLiteral("general")); });
        connect(m_theme, &Chip::clicked, this, [this]() { m_context.nav.navigate(QStringLiteral("general")); });

        connect(&m_context.ui, &UiContext::languageChanged, this, &OverviewPage::refresh);
        connect(&m_context.ui, &UiContext::themeChanged, this, &OverviewPage::refresh);
        connect(&m_context.ui, &UiContext::densityChanged, this, &OverviewPage::applyDensity);
        connect(&m_context.client, &SettingsClient::settingsChanged, this, &OverviewPage::refresh);
        connect(&m_context.client, &SettingsClient::connectionStateChanged, this, [this]() {
            if (m_context.client.connectionState() == ConnectionState::Connected) {
                requestLayouts();
            }
            refresh();
        });
        applyDensity();
        requestLayouts();
        refresh();
    }

private:
    Tile* addTile(const QString& pageId, Tile::Extra extra, bool withSwitch) {
        auto* tile = new Tile(m_context.ui, pageId, this);
        tile->setExtra(extra);
        if (withSwitch) {
            tile->enableSwitch();
        }
        connect(tile, &Tile::opened, this, [this](const QString& id) { m_context.nav.navigate(id); });
        m_tilesLayout->addWidget(tile);
        return tile;
    }

    void applyDensity() {
        const int spacing = m_context.ui.metrics().blockSpacing;
        m_tilesLayout->setSpacing(spacing);
        m_pageLayout->setSpacing(spacing);
    }

    void requestLayouts() {
        m_context.client.requestInstalledLayouts([this](const QStringList& layouts) {
            m_layoutIds = layouts;
            m_layoutsKnown = true;
            refresh();
        });
    }

    void refresh() {
        const i18n::AppLanguage lang = m_context.ui.language();
        const settings::Settings& s = m_context.client.settings();
        const bool online = m_context.client.connectionState() == ConnectionState::Connected;
        const ui::Palette& p = m_context.ui.palette();
        const QString dash = QStringLiteral("—");

        // Chips.
        m_running->set(online ? text(Str::OvRunning, lang) : (m_context.client.connectionState() == ConnectionState::Connecting
                                                                  ? text(Str::OvConnecting, lang)
                                                                  : text(Str::NotRunning, lang).chopped(1)),
                       online ? p.statusSuccess : p.statusWarning, false);
        const QString languageName = i18n::fromCode(s.appLanguage) == i18n::AppLanguage::Persian ? QStringLiteral("فارسی") : QStringLiteral("English");
        m_language->set(text(Str::GeneralLanguage, lang) + QStringLiteral(": ") + languageName, QColor(), true);
        const ui::AppThemeMode mode = ui::fromCode(s.appThemeMode, ui::AppThemeMode::Auto);
        const Str modeText = mode == ui::AppThemeMode::Light ? Str::ThemeLight : (mode == ui::AppThemeMode::Dark ? Str::ThemeDark : Str::ThemeAuto);
        m_theme->set(text(Str::GeneralTheme, lang) + QStringLiteral(": ") + text(modeText, lang), QColor(), true);

        // Notifications.
        const int position = static_cast<int>(ui::fromCode(s.toastPosition, ui::ToastPosition::BottomRight));
        const ui::ToastMonitorMode monitor = ui::fromCode(s.toastMonitorMode, ui::ToastMonitorMode::CursorScreen);
        Str displayStr = Str::ShowOnCursor;
        if (monitor == ui::ToastMonitorMode::Primary) displayStr = Str::ShowOnMain;
        if (monitor == ui::ToastMonitorMode::All) displayStr = Str::ShowOnAll;
        if (monitor == ui::ToastMonitorMode::Specific) displayStr = Str::ShowOnChoose;
        fillTile(m_notifications, text(Str::RailNotifications, lang), s.toastEnabled, online,
                 {{text(Str::Duration, lang), online ? durationText(s.toastDurationMs, lang) : dash},
                  {text(Str::Opacity, lang), online ? formatPercent(s.toastOpacityPercent, lang) : dash},
                  {text(Str::Position, lang), online ? text(static_cast<Str>(static_cast<int>(Str::Pos0) + position), lang) : dash},
                  {text(Str::DisplayRow, lang), online ? text(displayStr, lang) : dash}});
        m_notifications->setMiniScreenIndex(position);
        m_notifications->switchControl()->setCheckedSilently(s.toastEnabled);

        // Cursor.
        fillTile(m_cursor, text(Str::RailCursor, lang), s.followerEnabled, online,
                 {{text(Str::Duration, lang), online ? durationText(s.followerDurationMs, lang) : dash},
                  {text(Str::Opacity, lang), online ? formatPercent(s.followerOpacityPercent, lang) : dash}});
        m_cursor->switchControl()->setCheckedSilently(s.followerEnabled);

        // Layout colors.
        m_layouts->setTitle(text(Str::RailLayouts, lang));
        m_layouts->setPill(QString(), false);
        m_layouts->setEnabled(online);
        m_layouts->setDimmed(!online);
        std::vector<std::pair<QString, int>> badges;
        for (const QString& id : m_layoutIds) {
            badges.emplace_back(id, s.layoutColorAssignments.value(id, 0));
        }
        m_layouts->setBadges(badges);
        m_layouts->setCells({{QString(), !online ? dash : (m_layoutsKnown && !m_layoutIds.isEmpty()
                                                              ? localizeDigits(text(Str::OvLayoutsCount, lang).arg(m_layoutIds.size()), lang)
                                                              : text(Str::OvNoLayoutsKnown, lang))}});
        if (!m_layoutsKnown || m_layoutIds.isEmpty()) {
            m_layouts->setBadges({});
        }
        m_layouts->setAccessibleName(m_layouts->isEnabled() ? text(Str::RailLayouts, lang) : text(Str::RailLayouts, lang) + QStringLiteral(", ") + dash);

        // Shortcuts.
        m_shortcuts->setTitle(text(Str::RailShortcuts, lang));
        m_shortcuts->setPill(QString(), false);
        m_shortcuts->setEnabled(online);
        const int configured = qMin(static_cast<int>(s.hotkeys.size()), kShortcutTotal);
        m_shortcuts->setWarning(online && configured < kShortcutTotal);
        m_shortcuts->setCells({{QString(), online ? localizeDigits(text(Str::OvShortcutsConfigured, lang).arg(configured).arg(kShortcutTotal), lang) : dash}});
        const auto autoKey = s.hotkeys.constFind(platform::kConvertAutoHotkeyId);
        m_shortcuts->setKeycaps(autoKey == s.hotkeys.constEnd() ? QStringList{} : ui::keycapLabels(autoKey->toCombo()),
                                text(Str::HkConvertAuto, lang));
        m_shortcuts->setAccessibleName(text(Str::RailShortcuts, lang));
    }

    void fillTile(Tile* tile, const QString& title, bool on, bool online, const std::vector<Cell>& cells) {
        const i18n::AppLanguage lang = m_context.ui.language();
        tile->setTitle(title);
        tile->setPill(online ? text(on ? Str::StatusOn : Str::StatusOff, lang) : QString(), on);
        tile->setCells(cells);
        tile->setEnabled(online);
        tile->setDimmed(!on || !online);
        QStringList spoken{title};
        if (online) {
            spoken << text(on ? Str::StatusOn : Str::StatusOff, lang);
            for (const Cell& cell : cells) {
                spoken << cell.value;
            }
        }
        tile->setAccessibleName(spoken.join(QStringLiteral(", ")));
    }

    PageContext& m_context;
    QVBoxLayout* m_pageLayout = nullptr;
    QVBoxLayout* m_tilesLayout = nullptr;
    Chip* m_running;
    Chip* m_language;
    Chip* m_theme;
    Tile* m_notifications;
    Tile* m_cursor;
    Tile* m_layouts;
    Tile* m_shortcuts;
    QStringList m_layoutIds;
    bool m_layoutsKnown = false;
};

const PageRegistrar kOverview{{kPage, Str::RailOverview, ui::IconId::Home, 10, false,
                               [](PageContext& context) -> QWidget* { return new OverviewPage(context); }}};

} // namespace

} // namespace lancue::settings_ui

#include "overview_tab.moc"
