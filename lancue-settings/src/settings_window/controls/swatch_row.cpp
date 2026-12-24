#include "settings_window/controls/swatch_row.h"

#include <cmath>

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "app/view_strings.h"
#include "corelib/ui/layout_color_palette.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

namespace {
constexpr int kSize = 24;
constexpr int kGap = 8;
constexpr int kPad = 5; // room for the ring: 3px away from the circle, 2px thick, plus antialiasing
constexpr qreal kMinScale = 0.75;
} // namespace

SwatchRow::SwatchRow(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

QSize SwatchRow::sizeHint() const {
    const int n = ui::kLayoutColorSwatchCount;
    return QSize(n * kSize + (n - 1) * kGap + 2 * kPad, kSize + 2 * kPad);
}

QSize SwatchRow::minimumSizeHint() const {
    // Circles and gaps shrink together down to this scale.
    const int n = ui::kLayoutColorSwatchCount;
    return QSize(static_cast<int>(std::ceil((n * kSize + (n - 1) * kGap) * kMinScale)) + 2 * kPad, kSize + 2 * kPad);
}

QRectF SwatchRow::swatchRect(int swatch) const {
    // Natural size when there is room, otherwise everything scales down.
    const int n = ui::kLayoutColorSwatchCount;
    const qreal natural = n * kSize + (n - 1) * kGap;
    const qreal scale = qBound(kMinScale, (width() - 2.0 * kPad) / natural, 1.0);
    // Not rounded: rounding each circle can push the last ring past the edge.
    const qreal size = kSize * scale;
    const qreal gap = kGap * scale;
    const int slot = swatch - 1;
    const QRectF r(kPad + slot * (size + gap), kPad + (kSize - size) / 2.0, size, size);
    return isRightToLeft() ? QRectF(width() - r.right(), r.y(), r.width(), r.height()) : r;
}

int SwatchRow::swatchAt(const QPoint& pos) const {
    for (int i = ui::kLayoutColorSwatchMin; i <= ui::kLayoutColorSwatchMax; ++i) {
        if (swatchRect(i).adjusted(-kGap / 2.0, 0, kGap / 2.0, 0).contains(QPointF(pos))) {
            return i;
        }
    }
    return 0;
}

void SwatchRow::setSelected(int swatch) {
    if (swatch == m_selected) {
        return;
    }
    m_selected = swatch;
    if (swatch > 0) {
        m_cursor = swatch;
    }
    update();
}

void SwatchRow::choose(int swatch) {
    if (swatch < ui::kLayoutColorSwatchMin || swatch > ui::kLayoutColorSwatchMax) {
        return;
    }
    const bool changed = swatch != m_selected;
    m_selected = swatch;
    m_cursor = swatch;
    update();
    if (changed) {
        emit swatchChosen(swatch);
    }
}

void SwatchRow::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    for (int i = ui::kLayoutColorSwatchMin; i <= ui::kLayoutColorSwatchMax; ++i) {
        const QRectF r = swatchRect(i);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(ui::layoutColorSwatchHex(i)));
        painter.drawEllipse(r);
        if (i == m_selected) {
            // Not color alone: a ring and a check mark.
            painter.setPen(QPen(p.textPrimary, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(r.adjusted(-3, -3, 3, 3));
            ui::paintIcon(painter, ui::IconId::Check, r.adjusted(3, 3, -3, -3), Qt::white);
        }
        if (hasFocus() && i == m_cursor) {
            painter.setPen(QPen(p.accent, 2, Qt::DotLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(r.adjusted(-3, -3, 3, 3));
        }
    }
}

void SwatchRow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        choose(swatchAt(event->position().toPoint()));
    }
}

void SwatchRow::keyPressEvent(QKeyEvent* event) {
    // Left/Right mean previous/next in reading order, so they swap in RTL.
    const int step = isRightToLeft() ? -1 : 1;
    switch (event->key()) {
        case Qt::Key_Right:
            m_cursor = qBound(ui::kLayoutColorSwatchMin, m_cursor + step, ui::kLayoutColorSwatchMax);
            break;
        case Qt::Key_Left:
            m_cursor = qBound(ui::kLayoutColorSwatchMin, m_cursor - step, ui::kLayoutColorSwatchMax);
            break;
        case Qt::Key_Home:
            m_cursor = ui::kLayoutColorSwatchMin;
            break;
        case Qt::Key_End:
            m_cursor = ui::kLayoutColorSwatchMax;
            break;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            choose(m_cursor);
            return;
        default:
            QWidget::keyPressEvent(event);
            return;
    }
    update();
}

void SwatchRow::focusInEvent(QFocusEvent* event) {
    m_cursor = m_selected > 0 ? m_selected : ui::kLayoutColorSwatchMin;
    update();
    QWidget::focusInEvent(event);
}

} // namespace lancue::settings_ui
