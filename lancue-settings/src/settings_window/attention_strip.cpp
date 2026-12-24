#include "settings_window/attention_strip.h"

#include <QHBoxLayout>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

AttentionStrip::AttentionStrip(UiContext& context, QWidget* parent)
    : QWidget(parent), m_context(context), m_label(new QLabel(this)), m_action(new ActionButton(context, ActionButton::Kind::Secondary, this)) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(ui::tokens::kSpace4, ui::tokens::kSpace2, ui::tokens::kSpace4, ui::tokens::kSpace2);
    layout->setSpacing(ui::tokens::kSpace3);
    layout->addWidget(m_label, 1);
    layout->addWidget(m_action, 0, Qt::AlignVCenter);
    m_label->setWordWrap(true);
    connect(m_action, &QAbstractButton::clicked, this, [this]() {
        if (m_callback) {
            m_callback();
        }
    });
    connect(&m_context, &UiContext::themeChanged, this, &AttentionStrip::applyStyle);
    connect(&m_context, &UiContext::languageChanged, this, &AttentionStrip::applyStyle);
    applyStyle();
    hide();
}

void AttentionStrip::applyStyle() {
    m_label->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language()));
    QPalette palette = m_label->palette();
    palette.setColor(QPalette::WindowText, m_context.palette().textPrimary);
    m_label->setPalette(palette);
    m_label->setAlignment((m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute | Qt::AlignVCenter);
    setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    update();
}

void AttentionStrip::setMessage(const QString& message, const QString& actionText, std::function<void()> action) {
    m_label->setText(message);
    m_action->setText(actionText);
    m_action->setVisible(!actionText.isEmpty());
    m_callback = std::move(action);
    setVisible(!message.isEmpty());
    // Screen readers announce a strip that appears.
    setAccessibleName(message);
}

void AttentionStrip::paintEvent(QPaintEvent*) {
    // The spec names a warning-soft tint but never defines it; derive one.
    const ui::Palette& p = m_context.palette();
    const QColor tint = ui::toQColor(
        ui::tokens::blend(static_cast<ui::tokens::Rgb>(p.statusWarning.rgb() & 0xFFFFFF),
                          static_cast<ui::tokens::Rgb>(p.surfacePage.rgb() & 0xFFFFFF), 0.14));
    QPainter painter(this);
    painter.fillRect(rect(), tint);
}

} // namespace lancue::settings_ui
