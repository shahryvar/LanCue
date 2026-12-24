#include "settings_window/controls/toggle.h"

#include <QEvent>
#include <QPainter>
#include <QSignalBlocker>

namespace lancue::settings_ui {

Toggle::Toggle(UiContext& context, QWidget* parent) : QAbstractButton(parent), m_context(context) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    m_slide.setDuration(ui::tokens::kMotionFast);
    connect(&m_slide, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_position = value.toReal();
        update();
    });
    connect(this, &QAbstractButton::toggled, this, [this](bool on) {
        m_slide.stop();
        m_slide.setStartValue(m_position);
        m_slide.setEndValue(on ? 1.0 : 0.0);
        m_slide.start();
    });
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

void Toggle::setCheckedSilently(bool checked) {
    if (isChecked() == checked) {
        return;
    }
    const QSignalBlocker blocker(this);
    setChecked(checked);
    m_slide.stop();
    m_position = checked ? 1.0 : 0.0;
    update();
}

void Toggle::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    const QRectF track = QRectF(rect()).adjusted(3, 3, -3, -3); // 40x24
    const QColor off = p.sliderTrack;
    const QColor on = p.accent;
    painter.setPen(Qt::NoPen);
    // QColor::fromRgbF takes floats; do the blend in float (MSVC C4244).
    const float t = static_cast<float>(m_position);
    painter.setBrush(QColor::fromRgbF(off.redF() + (on.redF() - off.redF()) * t, off.greenF() + (on.greenF() - off.greenF()) * t,
                                      off.blueF() + (on.blueF() - off.blueF()) * t));
    painter.drawRoundedRect(track, track.height() / 2, track.height() / 2);

    // The on side is the end of the reading direction.
    const qreal travel = track.width() - track.height();
    const qreal along = isRightToLeft() ? (1.0 - m_position) : m_position;
    const qreal knobSize = track.height() - 4.0;
    painter.setBrush(Qt::white);
    painter.drawEllipse(QRectF(track.left() + 2.0 + along * travel, track.top() + 2.0, knobSize, knobSize));

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), (height() - 2) / 2.0, (height() - 2) / 2.0);
    }
}

void Toggle::changeEvent(QEvent* event) {
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::LayoutDirectionChange) {
        update();
    }
    QAbstractButton::changeEvent(event);
}

} // namespace lancue::settings_ui
