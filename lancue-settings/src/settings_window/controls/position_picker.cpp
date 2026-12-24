#include "settings_window/controls/position_picker.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "app/view_strings.h"

namespace lancue::settings_ui {

namespace {
constexpr int kWidth = 176;
constexpr int kCapsuleW = 36;
constexpr int kCapsuleH = 14;
} // namespace

PositionPicker::PositionPicker(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    // A picture of the screen: always left-to-right.
    setLayoutDirection(Qt::LeftToRight);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::densityChanged, this, [this]() {
        updateGeometry();
        update();
    });
}

QSize PositionPicker::sizeHint() const {
    switch (m_context.density()) {
        case ui::tokens::Density::Regular:
            return QSize(kWidth, 108);
        case ui::tokens::Density::Compact:
            return QSize(kWidth, 96);
        case ui::tokens::Density::Tight:
        default:
            return QSize(kWidth, 88);
    }
}

void PositionPicker::setIndex(int index) {
    if (index < 0 || index > 8 || index == m_index) {
        return;
    }
    m_index = index;
    m_cursor = index;
    update();
}

QRect PositionPicker::cellRect(int index) const {
    const int cw = width() / 3;
    const int ch = height() / 3;
    return QRect((index % 3) * cw, (index / 3) * ch, cw, ch);
}

int PositionPicker::cellAt(const QPoint& pos) const {
    for (int i = 0; i < 9; ++i) {
        if (cellRect(i).contains(pos)) {
            return i;
        }
    }
    return -1;
}

void PositionPicker::choose(int index) {
    if (index < 0 || index > 8) {
        return;
    }
    const bool changed = index != m_index;
    m_index = index;
    m_cursor = index;
    update();
    if (changed) {
        emit indexChosen(index);
    }
}

void PositionPicker::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    // The screen.
    painter.setPen(QPen(p.borderControl, 1));
    painter.setBrush(p.surfaceSunken);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);

    for (int i = 0; i < 9; ++i) {
        const QRectF cell = cellRect(i);
        const QPointF center = cell.center();
        painter.setPen(Qt::NoPen);
        if (i == m_index) {
            painter.setBrush(p.accent);
            painter.drawRoundedRect(QRectF(center.x() - kCapsuleW / 2.0, center.y() - kCapsuleH / 2.0, kCapsuleW, kCapsuleH),
                                    kCapsuleH / 2.0, kCapsuleH / 2.0);
        } else {
            painter.setBrush(p.borderControl);
            painter.drawEllipse(center, 3.0, 3.0);
        }
        if (hasFocus() && i == m_cursor) {
            painter.setPen(QPen(p.accent, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(cell.adjusted(3, 3, -3, -3), ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);
        }
    }
}

void PositionPicker::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        choose(cellAt(event->position().toPoint()));
    }
}

void PositionPicker::keyPressEvent(QKeyEvent* event) {
    int row = m_cursor / 3;
    int col = m_cursor % 3;
    switch (event->key()) {
        case Qt::Key_Left:
            col = qMax(0, col - 1);
            break;
        case Qt::Key_Right:
            col = qMin(2, col + 1);
            break;
        case Qt::Key_Up:
            row = qMax(0, row - 1);
            break;
        case Qt::Key_Down:
            row = qMin(2, row + 1);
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
    m_cursor = row * 3 + col;
    update();
}

void PositionPicker::focusInEvent(QFocusEvent* event) {
    m_cursor = m_index;
    update();
    QWidget::focusInEvent(event);
}

void PositionPicker::focusOutEvent(QFocusEvent* event) {
    update();
    QWidget::focusOutEvent(event);
}

} // namespace lancue::settings_ui
