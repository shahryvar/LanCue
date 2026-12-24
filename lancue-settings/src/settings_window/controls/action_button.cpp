#include "settings_window/controls/action_button.h"

#include <QEnterEvent>
#include <QFontMetrics>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kHeight = 32;
constexpr int kPadH = 16;
} // namespace

ActionButton::ActionButton(UiContext& context, Kind kind, QWidget* parent)
    : QAbstractButton(parent), m_context(context), m_kind(kind) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        updateGeometry();
        update();
    });
}

QSize ActionButton::sizeHint() const {
    const QFontMetrics metrics(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language()));
    return QSize(metrics.horizontalAdvance(text()) + 2 * kPadH, kHeight);
}

void ActionButton::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QColor fill;
    QColor border;
    QColor label;
    if (m_kind == Kind::Primary) {
        fill = p.actionPrimary;
        border = p.actionPrimary;
        label = p.textOnAction;
        if (isDown()) {
            fill = fill.darker(120);
        } else if (m_hover) {
            fill = fill.darker(108);
        }
    } else {
        fill = isDown() ? p.surfaceSunken : p.surfaceCard;
        border = m_hover ? p.textSecondary : p.borderControl;
        label = p.textPrimary;
    }
    painter.setPen(QPen(border, 1));
    painter.setBrush(fill);
    painter.drawRoundedRect(box, ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);

    painter.setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language()));
    painter.setPen(label);
    painter.drawText(rect(), Qt::AlignCenter, text());

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
    }
}

void ActionButton::enterEvent(QEnterEvent* event) {
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void ActionButton::leaveEvent(QEvent* event) {
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void ActionButton::changeEvent(QEvent* event) {
    if (event->type() == QEvent::EnabledChange) {
        update();
    }
    QAbstractButton::changeEvent(event);
}

} // namespace lancue::settings_ui
