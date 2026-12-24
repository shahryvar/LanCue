#include "settings_window/controls/icon_button.h"

#include <QEnterEvent>
#include <QPainter>

namespace lancue::settings_ui {

IconButton::IconButton(UiContext& context, ui::IconId icon, int size, bool mirrorInRtl, QWidget* parent)
    : QAbstractButton(parent), m_context(context), m_icon(icon), m_size(size), m_mirror(mirrorInRtl) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

void IconButton::setIconId(ui::IconId icon) {
    m_icon = icon;
    update();
}

void IconButton::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    if (isDown() || (m_hover && isEnabled())) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(isDown() ? p.borderSubtle : p.surfaceSunken);
        painter.drawEllipse(rect().adjusted(1, 1, -1, -1));
    }

    painter.save();
    if (m_mirror && isRightToLeft()) {
        painter.translate(width(), 0);
        painter.scale(-1, 1);
    }
    const qreal iconSide = qMin(20, m_size - 8);
    ui::paintIcon(painter, m_icon, QRectF((width() - iconSide) / 2.0, (height() - iconSide) / 2.0, iconSide, iconSide),
                  p.textPrimary);
    painter.restore();

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(rect().adjusted(1, 1, -1, -1));
    }
}

void IconButton::enterEvent(QEnterEvent* event) {
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void IconButton::leaveEvent(QEvent* event) {
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void IconButton::changeEvent(QEvent* event) {
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::LayoutDirectionChange) {
        update();
    }
    QAbstractButton::changeEvent(event);
}

} // namespace lancue::settings_ui
