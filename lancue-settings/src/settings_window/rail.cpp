#include "settings_window/rail.h"

#include <QFontMetrics>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QImage>
#include <QPainter>
#include <QRandomGenerator>
#include <QStyle>
#include <QToolTip>

#include "app/view_strings.h"
#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {

constexpr int kSide = 8;          // gap between the column edge and the capsule
constexpr int kCollapsedPill = 56;
constexpr int kItemHeight = 44;
constexpr int kPillPadding = 6;   // inside the capsule, top and bottom
constexpr int kMenuSize = 40;
constexpr int kMenuSlot = 52;     // the menu button's row at the top of the capsule, with its divider
constexpr int kTop = 6;
constexpr int kBottom = 12;
constexpr int kLabelGap = 4;
constexpr int kLabelEndPadding = 16;

} // namespace

Rail::Rail(UiContext& context, QWidget* parent)
    : QWidget(parent), m_context(context), m_menu(new IconButton(context, ui::IconId::Menu, kMenuSize, false, this)) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    // Not a QWidget background: the glass is painted by the shapes below.
    m_animation.setDuration(ui::tokens::kMotionBase);
    m_animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_progress = value.toReal();
        if (m_progress <= 0.0 && !m_expanded) {
            m_backdrop = QPixmap(); // nothing held while collapsed
        }
        placeSelf();
        updateMaskAndButton();
        emit glassShapeChanged();
        update();
    });
    connect(m_menu, &QAbstractButton::clicked, this, [this]() { setExpanded(!m_expanded); });
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        applyLabels();
        placeSelf();
        updateMaskAndButton();
        emit glassShapeChanged();
        update();
    });

    // Widened is a temporary state (any click outside the rail closes it), so
    // the window always opens with the icons only.
    applyLabels();
}

void Rail::applyLabels() {
    const QString name = text(Str::RailToggle, m_context.language());
    m_menu->setAccessibleName(name);
    m_menu->setToolTip(name);
    setAccessibleName(text(Str::WindowTitle, m_context.language()));
}

int Rail::addItem(const QString& title, ui::IconId icon, bool atBottom) {
    m_items.push_back({title, icon, atBottom});
    if (m_current < 0) {
        m_current = 0;
    }
    placeSelf();
    updateMaskAndButton();
    return static_cast<int>(m_items.size()) - 1;
}

void Rail::setTitle(int index, const QString& title) {
    if (index >= 0 && index < count()) {
        m_items[static_cast<std::size_t>(index)].title = title;
        placeSelf();
        updateMaskAndButton();
        emit glassShapeChanged();
        update();
    }
}

void Rail::setCurrent(int index) {
    if (index < 0 || index >= count() || index == m_current) {
        return;
    }
    m_current = index;
    update();
    emit currentChanged(index);
}

void Rail::setExpanded(bool expanded, bool animate) {
    if (expanded == m_expanded && !m_animation.state()) {
        return;
    }
    m_expanded = expanded;
    if (expanded) {
        refreshBackdrop();
    }
    m_animation.stop();
    if (animate) {
        m_animation.setStartValue(m_progress);
        m_animation.setEndValue(expanded ? 1.0 : 0.0);
        m_animation.start();
    } else {
        m_progress = expanded ? 1.0 : 0.0;
        placeSelf();
        updateMaskAndButton();
        emit glassShapeChanged();
        update();
    }
    emit expandedChanged(expanded);
}

void Rail::refreshBackdrop() {
    if (m_backdropProvider && (m_expanded || m_progress > 0.0)) {
        m_backdrop = m_backdropProvider();
        update();
    }
}

void Rail::setBodyRect(const QRect& body) {
    m_body = body;
    placeSelf();
    updateMaskAndButton();
    emit glassShapeChanged();
}

void Rail::setGlassActive(bool active) {
    m_glass = active;
    update();
}

int Rail::expandedPillWidth() const {
    const QFontMetrics metrics(ui::makeFont(ui::tokens::kBody, ui::FontWeight::Medium, m_context.language()));
    int widest = 0;
    for (const Item& item : m_items) {
        widest = qMax(widest, metrics.horizontalAdvance(item.title));
    }
    return kCollapsedPill + kLabelGap + widest + kLabelEndPadding;
}

int Rail::pillWidth() const {
    const int expanded = expandedPillWidth();
    return kCollapsedPill + static_cast<int>(std::lround((expanded - kCollapsedPill) * m_progress));
}

// The rail's own width follows the capsule so it never blocks clicks beyond it.
void Rail::placeSelf() {
    if (m_body.isEmpty()) {
        return;
    }
    const int width = kColumnWidth + (pillWidth() - kCollapsedPill);
    const bool rtl = m_context.isRtl();
    setGeometry(rtl ? m_body.right() + 1 - width : m_body.left(), m_body.top(), width, m_body.height());
}

// Everything is laid out for left-to-right; visual() mirrors it for RTL.
const QPixmap& Rail::grainTile() {
    static const QPixmap tile = []() {
        QImage image(96, 96, QImage::Format_ARGB32_Premultiplied);
        QRandomGenerator random(20261223); // fixed seed: the same grain every run
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const int gray = static_cast<int>(random.bounded(256u));
                image.setPixelColor(x, y, QColor(gray, gray, gray, 16));
            }
        }
        return QPixmap::fromImage(image);
    }();
    return tile;
}

Rail::Shapes Rail::shapes() const {
    Shapes s;
    const int w = pillWidth();
    int upper = 0;
    for (const Item& item : m_items) {
        upper += item.atBottom ? 0 : 1;
    }
    // One capsule: the menu button first, a divider, then the destinations.
    s.pill = QRect(kSide, kTop, w, kPillPadding + kMenuSlot + upper * kItemHeight + kPillPadding);
    s.hamburger = QRect(kSide + (kCollapsedPill - kMenuSize) / 2, s.pill.top() + kPillPadding, kMenuSize, kMenuSize);
    s.about = QRect(kSide, height() - kBottom - kCollapsedPill, w, kCollapsedPill);

    int row = 0;
    for (const Item& item : m_items) {
        if (item.atBottom) {
            s.items.push_back(s.about.adjusted(kPillPadding, kPillPadding, -kPillPadding, -kPillPadding));
        } else {
            s.items.push_back(QRect(s.pill.left() + kPillPadding, s.pill.top() + kPillPadding + kMenuSlot + row * kItemHeight,
                                    s.pill.width() - 2 * kPillPadding, kItemHeight));
            ++row;
        }
    }
    return s;
}

QRect Rail::visual(const QRect& logical) const {
    return QStyle::visualRect(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight, rect(), logical);
}

void Rail::updateMaskAndButton() {
    const Shapes s = shapes();
    m_menu->setGeometry(visual(s.hamburger));
    // Clicks outside the buttons and capsules fall through to the page.
    QRegion mask;
    mask += visual(s.hamburger).adjusted(-3, -3, 3, 3);
    mask += visual(s.pill).adjusted(-3, -3, 3, 3);
    mask += visual(s.about).adjusted(-3, -3, 3, 3);
    setMask(mask);
}

QPainterPath Rail::glassPath() const {
    const Shapes s = shapes();
    QPainterPath path;
    const auto radius = [](const QRect& r) { return qMin(r.width(), r.height()) / 2.0; };
    for (const QRect& shape : {s.pill, s.about}) {
        const QRect r = visual(shape);
        path.addRoundedRect(QRectF(r), qMin(28.0, radius(r)), qMin(28.0, radius(r)));
    }
    path.translate(geometry().topLeft());
    return path;
}

int Rail::itemAt(const QPoint& pos) const {
    const Shapes s = shapes();
    for (std::size_t i = 0; i < s.items.size(); ++i) {
        if (visual(s.items[i]).contains(pos)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Rail::drawItem(QPainter& painter, const Item& item, const QRect& r, bool selected, bool hovered, bool focused) const {
    const ui::Palette& p = m_context.palette();
    const i18n::AppLanguage lang = m_context.language();
    if (selected || hovered) {
        painter.setPen(Qt::NoPen);
        // Translucent, so the capsule's glass (and the page frosted behind it)
        // still shows through a highlighted item; About's highlight fills its
        // whole pill and looked opaque.
        QColor highlight = selected ? p.accentSoft : p.surfaceSunken;
        // About's item is as big as its whole pill, so its highlight is lighter
        // still: the pill has to look like the other capsule, not like a button.
        highlight.setAlphaF(selected ? (item.atBottom ? 0.28f : 0.55f) : 0.45f); // float: MSVC rejects double
        painter.setBrush(highlight);
        painter.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);
    }
    if (focused) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(r).adjusted(1, 1, -1, -1), r.height() / 2.0 - 1, r.height() / 2.0 - 1);
    }
    const QColor tint = selected ? p.textAccent : p.textSecondary;
    const bool rtl = m_context.isRtl();
    // The icon cell is the first 44px at the start edge of the item.
    const QRectF iconCell = rtl ? QRectF(r.right() - kItemHeight + 1, r.top(), kItemHeight, r.height())
                                : QRectF(r.left(), r.top(), kItemHeight, r.height());
    ui::paintIcon(painter, item.icon, QRectF(iconCell.center().x() - 11, iconCell.center().y() - 11, 22, 22), tint);

    if (m_progress > 0.02) {
        painter.save();
        painter.setOpacity(m_progress);
        painter.setFont(ui::makeFont(ui::tokens::kBody, selected ? ui::FontWeight::SemiBold : ui::FontWeight::Medium, lang));
        painter.setPen(selected ? p.textAccent : p.textPrimary);
        const QRect labelRect = rtl ? QRect(r.left() + 8, r.top(), r.width() - kItemHeight - 8 - kLabelGap, r.height())
                                    : QRect(r.left() + kItemHeight + kLabelGap, r.top(), r.width() - kItemHeight - 8 - kLabelGap, r.height());
        const QString label = QFontMetrics(painter.font()).elidedText(item.title, Qt::ElideRight, labelRect.width());
        painter.drawText(labelRect, Qt::AlignVCenter | Qt::AlignAbsolute | (rtl ? Qt::AlignRight : Qt::AlignLeft), label);
        painter.restore();
    }
}

void Rail::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const Shapes s = shapes();
    // Glass when the compositor blurs behind us; otherwise (almost) opaque.
    QColor tint = p.surfaceCard;
    // Collapsed with glass: a translucent tint over the compositor's blur.
    // Widened: over a blurred copy of the page behind it (frosted glass: the
    // page is there, softly, not readable), so the same material shows
    // over the empty column and over the page, with no two-tone seam. Without
    // glass the collapsed tint is nearly opaque.
    // float: MSVC rejects double here (C4305)
    const float collapsedAlpha = m_glass ? 0.72f : 0.96f;
    const float widenedAlpha = 0.62f;
    tint.setAlphaF(collapsedAlpha + (widenedAlpha - collapsedAlpha) * static_cast<float>(m_progress));
    QColor edge = p.borderControl;
    edge.setAlphaF(0.55f);

    for (const QRect& shape : {s.pill, s.about}) {
        const QRect r = visual(shape);
        const qreal radius = qMin(28.0, qMin(r.width(), r.height()) / 2.0);
        if (!m_backdrop.isNull() && m_progress > 0.0) {
            QPainterPath clip;
            clip.addRoundedRect(QRectF(r), radius, radius);
            painter.save();
            painter.setClipPath(clip);
            painter.setOpacity(m_progress);
            painter.drawPixmap(-geometry().topLeft(), m_backdrop);
            painter.restore();
        }
        painter.setPen(QPen(edge, 1));
        painter.setBrush(tint);
        painter.drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
        if (m_progress > 0.0) {
            // The fine grain acrylic has, over every widened capsule alike, so
            // the one over an empty part of the page (About) has the same
            // texture as the one over text.
            QPainterPath grain;
            grain.addRoundedRect(QRectF(r), radius, radius);
            painter.save();
            painter.setClipPath(grain);
            painter.setOpacity(m_progress);
            painter.drawTiledPixmap(r, grainTile());
            painter.restore();
        }
    }

    // The thin line between the menu button and the destinations.
    {
        QColor line = p.borderSubtle;
        line.setAlphaF(0.9f);
        painter.setPen(Qt::NoPen);
        painter.setBrush(line);
        const QRect divider = visual(QRect(s.pill.left() + 14, s.pill.top() + kPillPadding + kMenuSlot - 6, s.pill.width() - 28, 1));
        painter.drawRect(divider);
    }

    for (std::size_t i = 0; i < m_items.size(); ++i) {
        const int index = static_cast<int>(i);
        drawItem(painter, m_items[i], visual(s.items[i]), index == m_current, index == m_hover && index != m_current,
                 hasFocus() && index == m_focusIndex);
    }
}

void Rail::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int index = itemAt(event->position().toPoint());
        if (index >= 0) {
            m_focusIndex = index;
            setFocus(Qt::MouseFocusReason);
            setCurrent(index);
            return;
        }
    }
    // Only presses inside the capsule shapes reach here (the mask lets the
    // rest through); taking them keeps the window from treating a press on
    // the capsule's padding as "outside the rail" and closing it.
    event->accept();
}

void Rail::mouseMoveEvent(QMouseEvent* event) {
    const int index = itemAt(event->position().toPoint());
    if (index != m_hover) {
        m_hover = index;
        setCursor(index >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void Rail::leaveEvent(QEvent* event) {
    m_hover = -1;
    update();
    QWidget::leaveEvent(event);
}

void Rail::focusInEvent(QFocusEvent* event) {
    m_focusIndex = qMax(0, m_current);
    update();
    QWidget::focusInEvent(event);
}

void Rail::focusOutEvent(QFocusEvent* event) {
    update();
    QWidget::focusOutEvent(event);
}

void Rail::keyPressEvent(QKeyEvent* event) {
    // Visual order: the capsule's items top to bottom, then About.
    switch (event->key()) {
        case Qt::Key_Down:
            m_focusIndex = qMin(count() - 1, m_focusIndex + 1);
            break;
        case Qt::Key_Up:
            m_focusIndex = qMax(0, m_focusIndex - 1);
            break;
        case Qt::Key_Home:
            m_focusIndex = 0;
            break;
        case Qt::Key_End:
            m_focusIndex = count() - 1;
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            setCurrent(m_focusIndex);
            return;
        case Qt::Key_Escape:
            if (m_expanded) {
                setExpanded(false);
                return;
            }
            QWidget::keyPressEvent(event);
            return;
        default:
            QWidget::keyPressEvent(event);
            return;
    }
    update();
}

bool Rail::event(QEvent* e) {
    // With only icons showing, a hover tooltip says what each one is.
    if (e->type() == QEvent::ToolTip && m_progress < 0.5) {
        const auto* help = static_cast<QHelpEvent*>(e);
        const int index = itemAt(help->pos());
        if (index >= 0) {
            QToolTip::showText(help->globalPos(), m_items[static_cast<std::size_t>(index)].title, this);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(e);
}

} // namespace lancue::settings_ui
