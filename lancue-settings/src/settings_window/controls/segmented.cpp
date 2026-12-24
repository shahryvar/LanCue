#include "settings_window/controls/segmented.h"

#include <QEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kPad = 3;
constexpr int kOptionHeight = 28;
constexpr int kOptionPadH = 14;
constexpr int kGap = 2;
constexpr int kMinOptionWidth = 44;
} // namespace

Segmented::Segmented(UiContext& context, QWidget* parent) : QWidget(parent), m_context(context) {
    setFocusPolicy(Qt::StrongFocus);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, [this]() {
        updateGeometry();
        update();
    });
}

void Segmented::setOptions(const QStringList& labels) {
    m_labels = labels;
    m_current = qBound(0, m_current, qMax(0, static_cast<int>(labels.size()) - 1));
    updateGeometry();
    update();
}

void Segmented::setCurrentIndex(int index) {
    if (index == m_current || index < 0 || index >= m_labels.size()) {
        return;
    }
    m_current = index;
    update();
}

int Segmented::naturalWidth(int index) const {
    const QFontMetrics metrics(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language()));
    return metrics.horizontalAdvance(m_labels.at(index)) + 2 * kOptionPadH;
}

QSize Segmented::sizeHint() const {
    int width = 2 * kPad;
    for (int i = 0; i < m_labels.size(); ++i) {
        width += naturalWidth(i) + (i > 0 ? kGap : 0);
    }
    return QSize(width, kOptionHeight + 2 * kPad);
}

QSize Segmented::minimumSizeHint() const {
    const int n = static_cast<int>(m_labels.size());
    return QSize(2 * kPad + n * kMinOptionWidth + qMax(0, n - 1) * kGap, kOptionHeight + 2 * kPad);
}

std::vector<int> Segmented::optionWidths() const {
    const int n = static_cast<int>(m_labels.size());
    std::vector<int> widths(static_cast<std::size_t>(n), 0);
    if (n == 0) {
        return widths;
    }
    const int available = qMax(0, width() - 2 * kPad - (n - 1) * kGap);
    int natural = 0;
    for (int i = 0; i < n; ++i) {
        widths[static_cast<std::size_t>(i)] = naturalWidth(i);
        natural += widths[static_cast<std::size_t>(i)];
    }
    if (natural <= available) {
        const int extra = (available - natural) / n;
        for (int& w : widths) {
            w += extra;
        }
    } else if (natural > 0) {
        for (int& w : widths) {
            w = qMax(kMinOptionWidth, w * available / natural);
        }
    }
    return widths;
}

QRect Segmented::optionRect(int index) const {
    const std::vector<int> widths = optionWidths();
    int offset = kPad;
    for (int i = 0; i < index; ++i) {
        offset += widths[static_cast<std::size_t>(i)] + kGap;
    }
    QRect rect(offset, kPad, widths[static_cast<std::size_t>(index)], kOptionHeight);
    return isRightToLeft() ? QRect(width() - rect.right() - 1, rect.y(), rect.width(), rect.height()) : rect;
}

int Segmented::optionAt(const QPoint& pos) const {
    for (int i = 0; i < m_labels.size(); ++i) {
        if (optionRect(i).contains(pos)) {
            return i;
        }
    }
    return -1;
}

void Segmented::select(int index) {
    if (index < 0 || index >= m_labels.size() || index == m_current) {
        return;
    }
    m_current = index;
    update();
    emit indexChanged(index);
}

void Segmented::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal opacity = isEnabled() ? 1.0 : ui::tokens::kDisabledOpacity;
    painter.setOpacity(opacity);

    painter.setPen(Qt::NoPen);
    painter.setBrush(p.surfaceSunken);
    painter.drawRoundedRect(rect(), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);

    const QFont font = ui::makeFont(ui::tokens::kValue, ui::FontWeight::Medium, m_context.language());
    painter.setFont(font);
    const QFontMetrics metrics(font);

    for (int i = 0; i < m_labels.size(); ++i) {
        const QRect r = optionRect(i);
        const bool selected = i == m_current;
        if (selected) {
            painter.setPen(QPen(p.borderControl, 1));
            painter.setBrush(p.surfaceCard);
            painter.drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusSm, ui::tokens::kRadiusSm);
        }
        painter.setPen(selected ? p.textPrimary : p.textSecondary);
        const QString label = metrics.elidedText(m_labels.at(i), Qt::ElideRight, r.width() - 8);
        painter.drawText(r, Qt::AlignCenter, label);
    }

    if (hasFocus()) {
        painter.setPen(QPen(p.accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
    }
}

void Segmented::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        select(optionAt(event->position().toPoint()));
    }
}

void Segmented::keyPressEvent(QKeyEvent* event) {
    // Left/Right mean "previous/next in reading order", so they swap in RTL.
    const int step = isRightToLeft() ? -1 : 1;
    switch (event->key()) {
        case Qt::Key_Right:
            select(m_current + step);
            break;
        case Qt::Key_Left:
            select(m_current - step);
            break;
        case Qt::Key_Home:
            select(0);
            break;
        case Qt::Key_End:
            select(static_cast<int>(m_labels.size()) - 1);
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

void Segmented::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LayoutDirectionChange || event->type() == QEvent::EnabledChange) {
        update();
    }
    QWidget::changeEvent(event);
}

} // namespace lancue::settings_ui
