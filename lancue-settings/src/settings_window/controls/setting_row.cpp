#include "settings_window/controls/setting_row.h"

#include "settings_window/controls/justified_label.h"

#include <QAbstractButton>
#include <QEnterEvent>
#include <QBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

#include <algorithm>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {

int rowPaddingV(ui::tokens::Density density, bool dense) {
    const int base = [&]() {
        switch (density) {
            case ui::tokens::Density::Regular:
                return 12;
            case ui::tokens::Density::Compact:
                return 8;
            case ui::tokens::Density::Tight:
            default:
                return 4;
        }
    }();
    return dense ? qMax(4, base - 4) : base;
}

Qt::Alignment startAlign(bool rtl) {
    // Qt aligns a QLabel's text by its own paragraph direction; pin it to the
    // start side of the app direction.
    return (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter | Qt::AlignAbsolute;
}

} // namespace

SettingRow::SettingRow(UiContext& context, ControlRegistry& registry, const RowSpec& spec, QWidget* control,
                       QWidget* parent)
    : QWidget(parent),
      m_context(context),
      m_spec(spec),
      m_control(control),
      m_title(new QLabel(this)),
      m_description(new JustifiedLabel(this)) {
    // The text stays together and is centered against the control; with a
    // tall control (the position picker) it does not stretch apart.
    auto* texts = new QWidget(this);
    auto* textLayout = new QVBoxLayout(texts);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(0);
    m_title->setParent(texts);
    m_description->setParent(texts);
    textLayout->addWidget(m_title);
    textLayout->addWidget(m_description);

    QBoxLayout* layout;
    if (spec.stacked) {
        layout = new QVBoxLayout(this);
        layout->setSpacing(ui::tokens::kSpace2);
        layout->addWidget(texts);
        layout->addWidget(control);
    } else {
        layout = new QHBoxLayout(this);
        layout->setSpacing(ui::tokens::kSpace4);
        layout->addWidget(texts, 1, Qt::AlignVCenter);
        layout->addWidget(control, 0, Qt::AlignVCenter);
    }

    m_title->setWordWrap(true);
    m_description->setWordWrap(true);
    m_description->setVisible(spec.description != Str::Count_);
    // The labels pass clicks through so the whole row reacts as one target.
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_description->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_flashTimer.setSingleShot(true);
    m_flashTimer.setInterval(1200);
    connect(&m_flashTimer, &QTimer::timeout, this, [this]() {
        m_flashing = false;
        update();
    });

    registry.add({spec.pageId, spec.controlId, spec.title, spec.description, spec.keywords, this});

    applyPadding();
    applyStyle();
    applyText();
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        applyStyle();
        applyText();
    });
    connect(&m_context, &UiContext::themeChanged, this, &SettingRow::applyStyle);
    connect(&m_context, &UiContext::densityChanged, this, &SettingRow::applyPadding);
}

void SettingRow::applyPadding() {
    const int v = rowPaddingV(m_context.density(), m_spec.dense);
    layout()->setContentsMargins(ui::tokens::kSpace4, v, ui::tokens::kSpace4, v);
    updateGeometry();
}

void SettingRow::applyText() {
    const i18n::AppLanguage lang = m_context.language();
    const QString title = text(m_spec.title, lang);
    m_title->setText(title);
    const QString desc = m_spec.description == Str::Count_ ? QString() : text(m_spec.description, lang);
    m_description->setText(m_descriptionOverride.isEmpty() ? desc : m_descriptionOverride);
    m_control->setAccessibleName(title);
    m_control->setAccessibleDescription(desc);
}

void SettingRow::setDescriptionOverride(const QString& text) {
    m_descriptionOverride = text;
    m_description->setVisible(!text.isEmpty() || m_spec.description != Str::Count_);
    applyText();
}

void SettingRow::applyStyle() {
    const ui::Palette& p = m_context.palette();
    m_title->setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::Medium, m_context.language()));
    m_description->setFont(ui::makeFont(ui::tokens::kCaption, ui::FontWeight::Regular, m_context.language()));
    QPalette titlePalette = m_title->palette();
    titlePalette.setColor(QPalette::WindowText, p.textPrimary);
    m_title->setPalette(titlePalette);
    QPalette descPalette = m_description->palette();
    descPalette.setColor(QPalette::WindowText, p.textSecondary);
    m_description->setPalette(descPalette);
    m_title->setAlignment(startAlign(m_context.isRtl()));
    m_description->setAlignment(startAlign(m_context.isRtl()));
    update();
}

QSize SettingRow::minimumSizeHint() const {
    const int v = rowPaddingV(m_context.density(), m_spec.dense);
    return QSize(QWidget::minimumSizeHint().width(), qMax(QWidget::minimumSizeHint().height(), 22 + 2 * v));
}

void SettingRow::flash() {
    m_flashing = true;
    m_flashTimer.start();
    update();
}

bool SettingRow::clickTogglesControl() const {
    const auto* button = qobject_cast<QAbstractButton*>(m_control);
    return button && button->isCheckable() && button->isEnabled();
}

void SettingRow::mousePressEvent(QMouseEvent* event) {
    // A toggle's whole row is its click target.
    if (event->button() == Qt::LeftButton && clickTogglesControl()) {
        m_control->setFocus(Qt::MouseFocusReason);
        static_cast<QAbstractButton*>(m_control)->click();
        return;
    }
    QWidget::mousePressEvent(event);
}

void SettingRow::enterEvent(QEnterEvent* event) {
    m_hover = clickTogglesControl();
    update();
    QWidget::enterEvent(event);
}

void SettingRow::leaveEvent(QEvent* event) {
    m_hover = false;
    update();
    QWidget::leaveEvent(event);
}

void SettingRow::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (m_hover) {
        painter.fillRect(rect(), p.surfaceSunken);
    }
    if (m_flashing) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(2, 2, -2, -2), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
    }
}

SettingsCard::SettingsCard(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(1);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
}

void SettingsCard::addRow(QWidget* row) {
    static_cast<QVBoxLayout*>(layout())->addWidget(row);
}

void SettingsCard::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(p.borderSubtle, 1));
    painter.setBrush(p.surfaceCard);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusLg, ui::tokens::kRadiusLg);

    // Hairlines between the rows that are showing (the layout's 1px spacing).
    painter.setPen(Qt::NoPen);
    painter.setBrush(p.borderSubtle);
    QList<QWidget*> rows;
    for (QObject* child : children()) {
        if (auto* row = qobject_cast<QWidget*>(child); row && !row->isHidden()) {
            rows.append(row);
        }
    }
    std::sort(rows.begin(), rows.end(), [](QWidget* a, QWidget* b) { return a->y() < b->y(); });
    for (int i = 0; i + 1 < rows.size(); ++i) {
        const QRect r = rows.at(i)->geometry();
        painter.drawRect(QRect(r.left() + ui::tokens::kSpace4, r.bottom() + 1, r.width() - 2 * ui::tokens::kSpace4, 1));
    }
}

} // namespace lancue::settings_ui
