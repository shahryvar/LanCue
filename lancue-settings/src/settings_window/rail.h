#pragma once

#include <functional>
#include <vector>

#include <QPainterPath>
#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>

#include "app/view_context.h"
#include "lancueui/icons.h"
#include "settings_window/controls/icon_button.h"

namespace lancue::settings_ui {

// The navigation rail. A menu button on top, then one capsule that holds every
// destination but About, and About alone in a circle at the bottom.
//
// Collapsed it shows only icons. The menu button widens the capsule so each
// icon gets its name beside it; the capsule grows over the page (the rail
// is a floating layer, the page never moves) and shrinks back on the next
// press. Its background is glass: see setGlassActive().
class Rail : public QWidget {
    Q_OBJECT

public:
    // Width the window keeps free for the collapsed rail.
    static constexpr int kColumnWidth = 72;

    Rail(UiContext& context, QWidget* parent = nullptr);

    int addItem(const QString& title, ui::IconId icon, bool atBottom);
    void setTitle(int index, const QString& title);
    void setCurrent(int index);
    int current() const { return m_current; }
    int count() const { return static_cast<int>(m_items.size()); }

    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded, bool animate = true);

    // The area of the window the rail floats over (below the title bar), in
    // the parent's coordinates. The rail places and sizes itself inside it.
    void setBodyRect(const QRect& body);

    // True when the OS compositor is blurring what is behind the window: then
    // the capsule is translucent and the window leaves its place unpainted so
    // the blur shows. Otherwise the capsule is a nearly opaque tint.
    void setGlassActive(bool active);
    // The shapes that are glass, in the parent's coordinates.
    QPainterPath glassPath() const;

    // What the widened capsule frosts: the window without the rail, already
    // blurred and as big as the window (the parent's coordinates). The rail
    // asks for it each time it widens; `refreshBackdrop()` asks again (the
    // page changed under a widened rail).
    void setBackdropProvider(std::function<QPixmap()> provider) { m_backdropProvider = std::move(provider); }
    void refreshBackdrop();

signals:
    void currentChanged(int index);
    void expandedChanged(bool expanded);
    // The glass shapes moved or resized (during the expand animation).
    void glassShapeChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    bool event(QEvent* event) override;

private:
    struct Item {
        QString title;
        ui::IconId icon;
        bool atBottom;
    };

    struct Shapes {
        QRect hamburger;
        QRect pill;
        QRect about;
        std::vector<QRect> items; // parallel to m_items
    };

    Shapes shapes() const;
    int expandedPillWidth() const;
    int pillWidth() const;
    int itemAt(const QPoint& pos) const;
    void placeSelf();
    void updateMaskAndButton();
    void applyLabels();
    void drawItem(QPainter& painter, const Item& item, const QRect& rect, bool selected, bool hovered, bool focused) const;
    QRect visual(const QRect& logical) const;

    UiContext& m_context;
    IconButton* m_menu;
    std::vector<Item> m_items;
    int m_current = -1;
    int m_hover = -1;
    int m_focusIndex = 0;
    bool m_expanded = false;
    bool m_glass = false;
    qreal m_progress = 0.0; // 0 = icons only, 1 = icons and names
    QVariantAnimation m_animation;
    QRect m_body;
    static const QPixmap& grainTile();
    std::function<QPixmap()> m_backdropProvider;
    QPixmap m_backdrop;
};

} // namespace lancue::settings_ui
