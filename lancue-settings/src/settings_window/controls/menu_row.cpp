#include "settings_window/controls/menu_row.h"

#include <QEnterEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "app/view_strings.h"
#include "lancueui/fonts.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

namespace {

int paddingV(ui::tokens::Density density) {
    switch (density) {
        case ui::tokens::Density::Regular:
            return 14;
        case ui::tokens::Density::Compact:
            return 10;
        default:
            return 6;
    }
}

} // namespace

MenuRow::MenuRow(UiContext& context, NavigationController& nav, const QString& targetPageId, Str title, QWidget* parent)
    : QWidget(parent), m_context(context), m_nav(nav), m_target(targetPageId), m_title(title) {
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        updateAccessible();
        update();
    });
    connect(&m_context, &UiContext::densityChanged, this, [this]() {
        updateGeometry();
        update();
    });
    updateAccessible();
}

void MenuRow::setSummary(const QString& summary) {
    m_summary = summary;
    updateAccessible();
    update();
}

void MenuRow::updateAccessible() {
    setAccessibleName(text(m_title, m_context.language()));
    setAccessibleDescription(m_summary);
}

QSize MenuRow::sizeHint() const {
    return QSize(200, 22 + 2 * paddingV(m_context.density()));
}

void MenuRow::open() {
    m_nav.navigate(m_target);
}

void MenuRow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_pressed = true;
        update();
    }
}

void MenuRow::mouseReleaseEvent(QMouseEvent* event) {
    const bool fire = m_pressed && rect().contains(event->position().toPoint()) && event->button() == Qt::LeftButton;
    m_pressed = false;
    update();
    if (fire) {
        open();
    }
}

void MenuRow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
        open();
        return;
    }
    QWidget::keyPressEvent(event);
}

void MenuRow::enterEvent(QEnterEvent* event) {
    m_hover = true;
    update();
    QWidget::enterEvent(event);
}

void MenuRow::leaveEvent(QEvent* event) {
    m_hover = false;
    m_pressed = false;
    update();
    QWidget::leaveEvent(event);
}

void MenuRow::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    const i18n::AppLanguage lang = m_context.language();
    const bool rtl = m_context.isRtl();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (m_pressed || m_hover) {
        painter.fillRect(rect(), m_pressed ? p.borderSubtle : p.surfaceSunken);
    }

    const int pad = ui::tokens::kSpace4;
    const Qt::Alignment startAlign = Qt::AlignAbsolute | Qt::AlignVCenter | (rtl ? Qt::AlignRight : Qt::AlignLeft);
    const Qt::Alignment endAlign = Qt::AlignAbsolute | Qt::AlignVCenter | (rtl ? Qt::AlignLeft : Qt::AlignRight);

    // Chevron on the end edge, pointing the way the reading direction goes.
    constexpr int kChevron = 18;
    const QRectF chevron(rtl ? pad : width() - pad - kChevron, (height() - kChevron) / 2.0, kChevron, kChevron);
    painter.save();
    if (rtl) {
        painter.translate(chevron.center().x() * 2.0, 0);
        painter.scale(-1, 1);
    }
    ui::paintIcon(painter, ui::IconId::Forward, chevron, p.textSecondary);
    painter.restore();

    const int contentLeft = rtl ? pad + kChevron + 8 : pad;
    const int contentRight = rtl ? width() - pad : width() - pad - kChevron - 8;
    const QRect content(contentLeft, 0, qMax(0, contentRight - contentLeft), height());

    painter.setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::Medium, lang));
    painter.setPen(p.textPrimary);
    const QString title = text(m_title, lang);
    const int titleWidth = QFontMetrics(painter.font()).horizontalAdvance(title);
    painter.drawText(content, startAlign, title);

    if (!m_summary.isEmpty()) {
        const QFont summaryFont = ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, lang);
        painter.setFont(summaryFont);
        painter.setPen(p.textSecondary);
        const int room = qMax(0, content.width() - titleWidth - 16);
        const QString summary = QFontMetrics(summaryFont).elidedText(m_summary, rtl ? Qt::ElideLeft : Qt::ElideRight, room);
        painter.drawText(content, endAlign, summary);
    }

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(3, 3, -3, -3), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
    }
}

} // namespace lancue::settings_ui
