#include "settings_window/title_bar.h"

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QWindow>

#include "app/view_strings.h"
#include "lancueui/app_icon.h"
#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kCapsuleMargin = 10;  // from the window's end edge
constexpr int kCapsulePad = 2;      // inside the capsule, around the two buttons
} // namespace

CaptionButton::CaptionButton(UiContext& context, ui::IconId icon, bool isClose, QWidget* parent)
    : QAbstractButton(parent), m_context(context), m_icon(icon), m_isClose(isClose) {
    // Like the system's own caption buttons: reached with the mouse, not Tab.
    setFocusPolicy(Qt::NoFocus);
    setFixedSize(sizeHint());
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

void CaptionButton::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QColor icon = p.textPrimary;
    if (m_hover || isDown()) {
        // A pill-shaped highlight inside the capsule; Close turns red.
        painter.setPen(Qt::NoPen);
        if (m_isClose) {
            painter.setBrush(isDown() ? QColor(0xB8, 0x1B, 0x2A) : QColor(0xE8, 0x11, 0x23));
            icon = Qt::white;
        } else {
            // Clearly lighter/darker than the capsule in both themes: the
            // text color at a low alpha (float: MSVC rejects double).
            QColor hover = p.textPrimary;
            hover.setAlphaF(isDown() ? 0.26f : 0.16f);
            painter.setBrush(hover);
        }
        painter.drawRoundedRect(QRectF(rect()).adjusted(2, 2, -2, -2), 12, 12);
    }
    ui::paintIcon(painter, m_icon, QRectF((width() - 16) / 2.0, (height() - 16) / 2.0, 16, 16), icon);
}

void CaptionButton::enterEvent(QEnterEvent* event) {
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void CaptionButton::leaveEvent(QEvent* event) {
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

TitleBar::TitleBar(UiContext& context, QWidget* parent)
    : QWidget(parent),
      m_context(context),
      m_minimize(new CaptionButton(context, ui::IconId::Minimize, false, this)),
      m_close(new CaptionButton(context, ui::IconId::Close, true, this)) {
    setFixedHeight(kHeight);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, kCapsuleMargin + kCapsulePad, 0);
    layout->setSpacing(0);
    layout->addStretch(1);
    layout->addWidget(m_minimize);
    layout->addWidget(m_close);

    connect(m_minimize, &QAbstractButton::clicked, this, &TitleBar::minimizeRequested);
    connect(m_close, &QAbstractButton::clicked, this, &TitleBar::closeRequested);
    connect(&m_context, &UiContext::languageChanged, this, &TitleBar::updateLabels);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    updateLabels();
}

void TitleBar::updateLabels() {
    const i18n::AppLanguage lang = m_context.language();
    m_minimize->setAccessibleName(text(Str::TitleMinimize, lang));
    m_minimize->setToolTip(text(Str::TitleMinimize, lang));
    m_close->setAccessibleName(text(Str::TitleClose, lang));
    m_close->setToolTip(text(Str::TitleClose, lang));
    setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    // Layout margins are physical, not mirrored: the gap goes on the side the
    // buttons are on (right in English, left in Persian).
    const int gap = kCapsuleMargin + kCapsulePad;
    layout()->setContentsMargins(m_context.isRtl() ? gap : 0, 0, m_context.isRtl() ? 0 : gap, 0);
    update();
}

void TitleBar::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const bool rtl = isRightToLeft();

    // The capsule behind Minimize and Close.
    const QRect buttons = m_minimize->geometry().united(m_close->geometry());
    const QRectF capsule = QRectF(buttons).adjusted(-kCapsulePad, -kCapsulePad, kCapsulePad, kCapsulePad);
    painter.setPen(QPen(p.borderSubtle, 1));
    painter.setBrush(p.surfaceSunken);
    painter.drawRoundedRect(capsule.adjusted(0.5, 0.5, -0.5, -0.5), capsule.height() / 2.0, capsule.height() / 2.0);

    // Logo and name on the start side.
    const int logo = 24;
    const int pad = 14;
    const QRect logoRect(rtl ? width() - pad - logo : pad, (height() - logo) / 2, logo, logo);
    painter.drawPixmap(logoRect, ui::makeAppIcon().pixmap(48, 48));

    painter.setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::SemiBold, m_context.language()));
    painter.setPen(p.textPrimary);
    const int textLeft = rtl ? static_cast<int>(capsule.right()) + 12 : logoRect.right() + 10;
    const int textRight = rtl ? logoRect.left() - 10 : static_cast<int>(capsule.left()) - 12;
    painter.drawText(QRect(textLeft, 0, qMax(0, textRight - textLeft), height()),
                     Qt::AlignVCenter | Qt::AlignAbsolute | (rtl ? Qt::AlignRight : Qt::AlignLeft), text(Str::AppName, m_context.language()));

    // A hairline under the strip, like the sketch's dashed line.
    painter.setPen(QPen(p.borderSubtle, 1));
    painter.drawLine(0, height() - 1, width(), height() - 1);
}

void TitleBar::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (QWindow* handle = window()->windowHandle()) {
            // The OS moves the window: no manual drag math, and it keeps
            // working across monitors with different scales.
            handle->startSystemMove();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void TitleBar::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LayoutDirectionChange) {
        update();
    }
    QWidget::changeEvent(event);
}

} // namespace lancue::settings_ui
