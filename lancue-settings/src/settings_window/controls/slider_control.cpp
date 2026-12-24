#include "settings_window/controls/slider_control.h"

#include <QFontMetrics>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSignalBlocker>
#include <QStyleOptionSlider>
#include <QWheelEvent>

#include "app/view_strings.h"
#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kHandle = 20;
constexpr int kGroove = 4;
constexpr int kValueWidth = 72;
constexpr int kInfinityWidth = 32;
} // namespace

PaintedSlider::PaintedSlider(UiContext& context, QWidget* parent)
    : QSlider(Qt::Horizontal, parent), m_context(context) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

int PaintedSlider::valueAt(int x) const {
    const int span = qMax(1, width() - kHandle);
    qreal ratio = qBound<qreal>(0.0, (x - kHandle / 2.0) / span, 1.0);
    if (isRightToLeft()) {
        ratio = 1.0 - ratio;
    }
    return minimum() + qRound(ratio * (maximum() - minimum()));
}

void PaintedSlider::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    setFocus(Qt::MouseFocusReason);
    setSliderDown(true);
    setValue(valueAt(static_cast<int>(event->position().x())));
}

void PaintedSlider::mouseMoveEvent(QMouseEvent* event) {
    if (isSliderDown()) {
        setValue(valueAt(static_cast<int>(event->position().x())));
    }
}

void PaintedSlider::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        setSliderDown(false);
    }
}

void PaintedSlider::wheelEvent(QWheelEvent* event) {
    event->ignore(); // let the page scroll
}

void PaintedSlider::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    const int span = width() - kHandle;
    const qreal range = qMax(1, maximum() - minimum());
    qreal ratio = (value() - minimum()) / range;
    if (isRightToLeft()) {
        ratio = 1.0 - ratio;
    }
    const qreal handleX = kHandle / 2.0 + span * ratio;
    const qreal cy = height() / 2.0;

    const QRectF groove(kHandle / 2.0, cy - kGroove / 2.0, span, kGroove);
    painter.setPen(Qt::NoPen);
    painter.setBrush(p.sliderTrack);
    painter.drawRoundedRect(groove, kGroove / 2.0, kGroove / 2.0);

    // The filled part runs from the start edge to the handle.
    QRectF filled = groove;
    if (isRightToLeft()) {
        filled.setLeft(handleX);
    } else {
        filled.setRight(handleX);
    }
    painter.setBrush(p.accent);
    painter.drawRoundedRect(filled, kGroove / 2.0, kGroove / 2.0);

    painter.setPen(QPen(p.accent, 2));
    painter.setBrush(p.surfaceCard);
    painter.drawEllipse(QPointF(handleX, cy), kHandle / 2.0 - 1, kHandle / 2.0 - 1);

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(handleX, cy), kHandle / 2.0 + 2, kHandle / 2.0 + 2);
    }
}

InfinityButton::InfinityButton(UiContext& context, QWidget* parent) : QAbstractButton(parent), m_context(context) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

void InfinityButton::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity);

    const bool on = isChecked();
    painter.setPen(QPen(on ? p.accent : p.borderControl, 1));
    painter.setBrush(on ? p.accentSoft : p.surfaceCard);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);

    // The lemniscate, two loops meeting in the middle.
    const qreal s = 16.0 / 20.0;
    painter.translate(width() / 2.0 - 10 * s, height() / 2.0 - 10 * s);
    painter.scale(s, s);
    QPainterPath path;
    path.moveTo(10, 10);
    path.cubicTo(12, 6.5, 17, 6.5, 17, 10);
    path.cubicTo(17, 13.5, 12, 13.5, 10, 10);
    path.moveTo(10, 10);
    path.cubicTo(8, 6.5, 3, 6.5, 3, 10);
    path.cubicTo(3, 13.5, 8, 13.5, 10, 10);
    painter.setPen(QPen(on ? p.textAccent : p.textPrimary, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);
    painter.resetTransform();

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);
    }
}

SliderControl::SliderControl(UiContext& context, const Config& config, QWidget* parent)
    : QWidget(parent), m_context(context), m_config(config), m_slider(new PaintedSlider(context, this)), m_label(new QLabel(this)) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(ui::tokens::kSpace2);
    layout->addWidget(m_slider, 1);
    layout->addWidget(m_label);

    const int steps = (config.max - config.min) / config.step;
    m_slider->setRange(0, steps);
    m_slider->setSingleStep(1);
    m_slider->setPageStep(config.unit == Unit::Seconds ? 4 : 5);

    // Sliders sit under their title and use the row's full width.
    if (!config.infinity) {
        // Same slider length as a row that has the ∞ button.
        layout->addSpacing(kInfinityWidth + ui::tokens::kSpace2);
    }
    // Numbers are always left-to-right, whatever the app direction.
    m_label->setLayoutDirection(Qt::LeftToRight);

    if (config.infinity) {
        m_infinity = new InfinityButton(context, this);
        layout->addWidget(m_infinity);
        connect(m_infinity, &QAbstractButton::toggled, this, [this](bool on) {
            m_slider->setEnabled(!on);
            updateLabel();
            emit valueEdited(value());
        });
        m_infinity->setToolTip(text(Str::InfinityHint, m_context.language()));
        m_infinity->setAccessibleName(text(Str::UntilClosed, m_context.language()));
    }

    connect(m_slider, &QSlider::valueChanged, this, [this]() {
        updateLabel();
        emit valueEdited(value());
    });
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        applyStyle();
        updateLabel();
        if (m_infinity) {
            m_infinity->setToolTip(text(Str::InfinityHint, m_context.language()));
            m_infinity->setAccessibleName(text(Str::UntilClosed, m_context.language()));
        }
    });
    connect(&m_context, &UiContext::themeChanged, this, &SliderControl::applyStyle);

    setFocusProxy(m_slider);
    applyStyle();
    updateLabel();
}

int SliderControl::valueLabelWidth() const {
    // Wide enough for the whole "Until closed" text, which used to be cut
    // off. Every slider gets the same width, so the tracks of the sliders
    // in different rows end at the same place.
    const QFontMetrics metrics(m_label->font());
    return qMax(kValueWidth, metrics.horizontalAdvance(text(Str::UntilClosed, m_context.language())) + 8);
}

void SliderControl::applyStyle() {
    m_label->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::SemiBold, m_context.language()));
    m_label->setFixedWidth(valueLabelWidth());
    QPalette palette = m_label->palette();
    palette.setColor(QPalette::WindowText, m_context.palette().textPrimary);
    m_label->setPalette(palette);
    // Value sits next to the slider, on the side toward it.
    m_label->setAlignment(Qt::AlignVCenter | Qt::AlignAbsolute | Qt::AlignLeft);
}

int SliderControl::value() const {
    if (m_infinity && m_infinity->isChecked()) {
        return -1;
    }
    return m_config.min + m_slider->value() * m_config.step;
}

void SliderControl::setValue(int value) {
    const QSignalBlocker sliderBlock(m_slider);
    if (m_infinity) {
        const QSignalBlocker infinityBlock(m_infinity);
        m_infinity->setChecked(value < 0);
        m_slider->setEnabled(value >= 0);
    }
    if (value >= 0) {
        const int clamped = qBound(m_config.min, value, m_config.max);
        m_slider->setValue((clamped - m_config.min + m_config.step / 2) / m_config.step);
    }
    updateLabel();
}

void SliderControl::updateLabel() {
    if (m_infinity && m_infinity->isChecked()) {
        m_label->setFixedWidth(valueLabelWidth());
        m_label->setText(text(Str::UntilClosed, m_context.language()));
        m_label->setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
        return;
    }
    // English numbers read left to right in any app direction; the Persian
    // number-and-unit reads right to left like the sentence around it.
    const i18n::AppLanguage lang = m_context.language();
    m_label->setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    const int v = m_config.min + m_slider->value() * m_config.step;
    m_label->setText(m_config.unit == Unit::Seconds ? formatSeconds(v, lang) : formatPercent(v, lang));
}

} // namespace lancue::settings_ui
