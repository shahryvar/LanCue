#include "settings_window/controls/breadcrumb.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>

#include "lancueui/fonts.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

namespace {
constexpr int kChevron = 16;
constexpr int kChevronGap = 4;
} // namespace

Breadcrumb::Breadcrumb(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    setMouseTracking(true);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        updateGeometry();
        update();
    });
    connect(&m_context, &UiContext::densityChanged, this, [this]() {
        updateGeometry();
        update();
    });
}

QFont Breadcrumb::font() const {
    const bool roomy = m_context.density() == ui::tokens::Density::Regular;
    return ui::makeFont(roomy ? ui::tokens::kHeading : ui::tokens::kTitle, ui::FontWeight::SemiBold, m_context.language());
}

void Breadcrumb::setSegments(const QStringList& segments) {
    m_segments = segments;
    setAccessibleName(accessibleText());
    updateGeometry();
    update();
}

QString Breadcrumb::accessibleText() const {
    return m_segments.join(QStringLiteral(", "));
}

QSize Breadcrumb::sizeHint() const {
    const QFontMetrics metrics(font());
    int width = 0;
    for (int i = 0; i < m_segments.size(); ++i) {
        width += metrics.horizontalAdvance(m_segments.at(i)) + (i > 0 ? kChevron + 2 * kChevronGap : 0);
    }
    return QSize(width, metrics.height());
}

std::vector<Breadcrumb::Part> Breadcrumb::layoutParts() const {
    // Parts are laid out from the start edge; the last one is shortened with
    // an ellipsis when the strip is too narrow.
    const QFontMetrics metrics(font());
    std::vector<Part> parts;
    int offset = 0;
    for (int i = 0; i < m_segments.size(); ++i) {
        if (i > 0) {
            offset += kChevronGap + kChevron + kChevronGap;
        }
        const int wanted = metrics.horizontalAdvance(m_segments.at(i));
        const int available = qMax(0, width() - offset);
        const int w = qMin(wanted, available);
        const QString text = w < wanted ? metrics.elidedText(m_segments.at(i), Qt::ElideRight, w) : m_segments.at(i);
        QRect r(offset, 0, w, height());
        if (isRightToLeft()) {
            r.moveLeft(width() - offset - w);
        }
        parts.push_back({r, text});
        offset += w;
    }
    return parts;
}

void Breadcrumb::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setFont(font());

    const auto parts = layoutParts();
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const bool last = i + 1 == parts.size();
        painter.setPen(last ? p.textPrimary : p.textSecondary);
        painter.drawText(parts[i].rect, Qt::AlignVCenter | Qt::AlignAbsolute | (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft),
                         parts[i].text);
        if (i > 0) {
            const QRect& prev = parts[i - 1].rect;
            const qreal cx = isRightToLeft() ? prev.left() - kChevronGap - kChevron / 2.0 : prev.right() + kChevronGap + kChevron / 2.0;
            painter.save();
            if (isRightToLeft()) {
                painter.translate(2 * cx, 0);
                painter.scale(-1, 1);
            }
            ui::paintIcon(painter, ui::IconId::Forward, QRectF(cx - kChevron / 2.0, (height() - kChevron) / 2.0, kChevron, kChevron),
                          p.textSecondary);
            painter.restore();
        }
    }
}

void Breadcrumb::mousePressEvent(QMouseEvent* event) {
    const auto parts = layoutParts();
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        if (parts[i].rect.contains(event->position().toPoint())) {
            emit segmentClicked(static_cast<int>(i));
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void Breadcrumb::mouseMoveEvent(QMouseEvent* event) {
    const auto parts = layoutParts();
    bool overLink = false;
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        overLink = overLink || parts[i].rect.contains(event->position().toPoint());
    }
    setCursor(overLink ? Qt::PointingHandCursor : Qt::ArrowCursor);
    QWidget::mouseMoveEvent(event);
}

} // namespace lancue::settings_ui
