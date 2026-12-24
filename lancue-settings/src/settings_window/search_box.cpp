#include "settings_window/search_box.h"

#include "app/view_strings.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kHeight = 36;
constexpr int kIcon = 20;
} // namespace

SearchBox::SearchBox(UiContext& context, QWidget* parent)
    : QWidget(parent), m_context(context), m_edit(new QLineEdit(this)), m_close(new IconButton(context, ui::IconId::Close, 28, false, this)) {
    setFixedHeight(kHeight);
    auto* layout = new QHBoxLayout(this);
    layout->setSpacing(4);
    layout->addWidget(m_edit, 1);
    layout->addWidget(m_close, 0, Qt::AlignVCenter);

    m_edit->setFrame(false);
    m_edit->setClearButtonEnabled(false);
    m_edit->installEventFilter(this);
    connect(m_edit, &QLineEdit::textChanged, this, &SearchBox::textChanged);
    connect(m_close, &QAbstractButton::clicked, this, &SearchBox::closeRequested);

    connect(&m_context, &UiContext::themeChanged, this, &SearchBox::applyStyle);
    connect(&m_context, &UiContext::languageChanged, this, &SearchBox::applyStyle);
    applyStyle();
}

void SearchBox::applyStyle() {
    const ui::Palette& p = m_context.palette();
    m_edit->setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::Regular, m_context.language()));
    QPalette palette = m_edit->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    palette.setColor(QPalette::Text, p.textPrimary);
    palette.setColor(QPalette::PlaceholderText, p.textSecondary);
    palette.setColor(QPalette::Highlight, p.accent);
    palette.setColor(QPalette::HighlightedText, p.textOnAction);
    m_edit->setPalette(palette);
    m_edit->setPlaceholderText(text(Str::SearchPlaceholder, m_context.language()));
    m_edit->setAccessibleName(text(Str::SearchPlaceholder, m_context.language()));
    m_close->setAccessibleName(text(Str::SearchClose, m_context.language()));
    // Text and the layout follow the app language, not the typed script.
    setLayoutDirection(m_context.isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    // An empty QLineEdit puts its caret on the left even when it is
    // right-to-left (checked); an explicit alignment moves it to the start side.
    m_edit->setAlignment(m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft);
    // Room for the painted magnifier on the start side; layout margins are
    // physical (left/right), so they swap with the direction.
    const int iconRoom = 12 + kIcon + 8;
    layout()->setContentsMargins(m_context.isRtl() ? 4 : iconRoom, 0, m_context.isRtl() ? iconRoom : 4, 0);
    update();
}

void SearchBox::focusField() {
    m_edit->setFocus(Qt::ShortcutFocusReason);
    m_edit->selectAll();
}

void SearchBox::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(p.accent, 2));
    painter.setBrush(p.surfaceField);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), height() / 2.0 - 1, height() / 2.0 - 1);

    const qreal iconX = isRightToLeft() ? width() - 12 - kIcon : 12;
    ui::paintIcon(painter, ui::IconId::Search, QRectF(iconX, (height() - kIcon) / 2.0, kIcon, kIcon), p.textSecondary);
}

bool SearchBox::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_edit && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Escape) {
            emit navigationKey(key);
            return true;
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            emit navigationKey(Qt::Key_Return);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace lancue::settings_ui
