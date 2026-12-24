#include "settings_window/controls/info_banner.h"

#include "settings_window/controls/justified_label.h"

#include <QHBoxLayout>
#include <QPainter>

#include "lancueui/fonts.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

namespace {
constexpr int kIcon = 22;
constexpr int kPad = 14;
} // namespace

InfoBanner::InfoBanner(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context), m_label(new JustifiedLabel(this)) {
    auto* layout = new QHBoxLayout(this);
    layout->setSpacing(0);
    layout->addWidget(m_label, 1);
    m_label->setWordWrap(true);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    connect(&m_context, &UiContext::themeChanged, this, &InfoBanner::applyStyle);
    connect(&m_context, &UiContext::languageChanged, this, &InfoBanner::applyStyle);
    applyStyle();
}

void InfoBanner::setText(const QString& message) {
    m_label->setText(message);
    setAccessibleName(message);
    updateGeometry();
}

void InfoBanner::applyStyle() {
    const ui::Palette& p = m_context.palette();
    m_label->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::SemiBold, m_context.language()));
    QPalette palette = m_label->palette();
    palette.setColor(QPalette::WindowText, p.textPrimary);
    m_label->setPalette(palette);
    m_label->setAlignment((m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter | Qt::AlignAbsolute);
    // Room for the painted icon on the start side (margins are physical).
    const int iconRoom = kPad + kIcon + 10;
    layout()->setContentsMargins(m_context.isRtl() ? kPad : iconRoom, 10, m_context.isRtl() ? iconRoom : kPad, 10);
    update();
}

void InfoBanner::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(p.accent, 2));
    painter.setBrush(p.accentSoft);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusLg, ui::tokens::kRadiusLg);
    const qreal iconX = m_context.isRtl() ? width() - kPad - kIcon : kPad;
    ui::paintIcon(painter, ui::IconId::Info, QRectF(iconX, (height() - kIcon) / 2.0, kIcon, kIcon), p.textAccent);
}

} // namespace lancue::settings_ui
