#include "settings_window/controls/code_block.h"

#include <QClipboard>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>

#include "app/view_strings.h"
#include "lancueui/fonts.h"

namespace lancue::settings_ui {

CodeBlock::CodeBlock(UiContext& context, Str caption, const QString& command, QWidget* parent)
    : QWidget(parent),
      m_context(context),
      m_captionId(caption),
      m_command(command),
      m_caption(new QLabel(this)),
      m_code(new QLabel(command, this)),
      m_copy(new IconButton(context, ui::IconId::Copy, 32, false, this)) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(4);
    column->addWidget(m_caption);

    auto* row = new QHBoxLayout;
    row->setContentsMargins(12, 0, 4, 0);
    row->setSpacing(4);
    row->addWidget(m_code, 1);
    row->addWidget(m_copy, 0, Qt::AlignVCenter);
    column->addLayout(row);

    // A command is code, not prose: left-to-right whatever the app language,
    // and selectable so it can also be copied by hand.
    m_code->setLayoutDirection(Qt::LeftToRight);
    m_code->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_code->setWordWrap(true);
    m_code->setMinimumHeight(40);
    m_code->setContentsMargins(0, 8, 0, 8);

    connect(m_copy, &QAbstractButton::clicked, this, [this]() {
        QGuiApplication::clipboard()->setText(m_command);
        emit copied();
    });
    connect(&m_context, &UiContext::themeChanged, this, &CodeBlock::applyStyle);
    connect(&m_context, &UiContext::languageChanged, this, &CodeBlock::applyStyle);
    applyStyle();
}

void CodeBlock::applyStyle() {
    const ui::Palette& p = m_context.palette();
    const i18n::AppLanguage lang = m_context.language();
    m_caption->setText(text(m_captionId, lang));
    m_caption->setFont(ui::makeFont(ui::tokens::kCaption, ui::FontWeight::Medium, lang));
    QPalette captionPalette = m_caption->palette();
    captionPalette.setColor(QPalette::WindowText, p.textSecondary);
    m_caption->setPalette(captionPalette);
    m_caption->setAlignment((m_context.isRtl() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute | Qt::AlignVCenter);

    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPixelSize(13);
    m_code->setFont(mono);
    QPalette codePalette = m_code->palette();
    codePalette.setColor(QPalette::WindowText, p.textPrimary);
    m_code->setPalette(codePalette);
    m_copy->setAccessibleName(text(Str::CliCopy, lang));
    m_copy->setToolTip(text(Str::CliCopy, lang));
    update();
}

void CodeBlock::paintEvent(QPaintEvent*) {
    // The box behind the command and its copy button.
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRect box = QRect(0, m_caption->geometry().bottom() + 4, width(), height() - m_caption->geometry().bottom() - 4);
    painter.setPen(QPen(p.borderSubtle, 1));
    painter.setBrush(p.surfaceSunken);
    painter.drawRoundedRect(QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
}

} // namespace lancue::settings_ui
