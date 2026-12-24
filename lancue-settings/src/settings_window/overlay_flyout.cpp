#include "settings_window/overlay_flyout.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kMargin = 16;
constexpr int kMaxWidth = 560;
} // namespace

OverlayFlyout::OverlayFlyout(UiContext& context, QWidget* host)
    : QWidget(host), m_context(context), m_host(host), m_message(new QLabel(this)), m_action(new ActionButton(context, ActionButton::Kind::Secondary, this)) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(ui::tokens::kSpace4, ui::tokens::kSpace3, ui::tokens::kSpace3, ui::tokens::kSpace3);
    layout->setSpacing(ui::tokens::kSpace3);
    layout->addWidget(m_message, 1);
    layout->addWidget(m_action, 0, Qt::AlignVCenter);
    m_message->setWordWrap(true);

    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &OverlayFlyout::dismiss);
    connect(m_action, &QAbstractButton::clicked, this, [this]() {
        const auto callback = std::move(m_callback);
        dismiss();
        if (callback) {
            callback();
        }
    });
    connect(&m_context, &UiContext::themeChanged, this, &OverlayFlyout::applyStyle);
    connect(&m_context, &UiContext::languageChanged, this, &OverlayFlyout::applyStyle);

    host->installEventFilter(this);
    setAttribute(Qt::WA_StyledBackground, false);
    applyStyle();
    hide();
}

void OverlayFlyout::applyStyle() {
    const ui::Palette& p = m_context.palette();
    m_message->setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language()));
    QPalette palette = m_message->palette();
    palette.setColor(QPalette::WindowText, p.textPrimary);
    m_message->setPalette(palette);
    m_message->setAlignment((m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter | Qt::AlignAbsolute);
    setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    update();
}

void OverlayFlyout::showMessage(const QString& message, Kind kind, int durationMs, const QString& actionText,
                                std::function<void()> action) {
    m_kind = kind;
    m_message->setText(message);
    m_action->setText(actionText);
    m_action->setVisible(!actionText.isEmpty());
    m_callback = std::move(action);
    m_timer.stop();
    if (durationMs > 0) {
        m_timer.start(durationMs);
    }
    applyStyle();
    reposition();
    show();
    raise();
}

void OverlayFlyout::dismiss() {
    m_timer.stop();
    m_callback = {};
    hide();
}

void OverlayFlyout::reposition() {
    const int width = qMin(kMaxWidth, m_host->width() - 2 * kMargin);
    if (width <= 0) {
        return;
    }
    setFixedWidth(width);
    layout()->activate();
    setFixedHeight(layout()->heightForWidth(width) > 0 ? layout()->heightForWidth(width) : sizeHint().height());
    move((m_host->width() - width) / 2, m_host->height() - height() - kMargin);
}

bool OverlayFlyout::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_host && event->type() == QEvent::Resize && !isHidden()) {
        reposition();
    }
    return QWidget::eventFilter(watched, event);
}

void OverlayFlyout::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(m_kind == Kind::Error ? p.statusDanger : p.borderControl, m_kind == Kind::Error ? 2 : 1));
    painter.setBrush(m_kind == Kind::Error ? p.statusDangerSoft : p.surfaceCard);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusLg, ui::tokens::kRadiusLg);
}

} // namespace lancue::settings_ui
