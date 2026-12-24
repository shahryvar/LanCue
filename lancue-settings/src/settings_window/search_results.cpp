#include "settings_window/search_results.h"

#include "app/view_strings.h"

#include <QEvent>
#include <QMouseEvent>
#include <QPainter>

#include "lancueui/fonts.h"

namespace lancue::settings_ui {

namespace {
constexpr int kRowHeight = 48;
constexpr int kEmptyHeight = 56;
constexpr int kSideMargin = 12;
constexpr int kMaxWidth = 560;
} // namespace

SearchResults::SearchResults(UiContext& context, QWidget* host) : QWidget(host), m_context(context), m_host(host) {
    setMouseTracking(true);
    host->installEventFilter(this);
    connect(&m_context, &UiContext::themeChanged, this, qOverload<>(&QWidget::update));
    connect(&m_context, &UiContext::languageChanged, this, qOverload<>(&QWidget::update));
    hide();
}

void SearchResults::setHits(std::vector<SearchHit> hits, const QString& query) {
    m_hits = std::move(hits);
    m_query = query;
    m_current = 0;
    if (query.trimmed().isEmpty()) {
        hide();
        return;
    }
    resizeToContent();
    show();
    raise();
    update();
    const QString summary = m_hits.empty() ? text(Str::SearchEmpty, m_context.language()).arg(query)
                                           : text(Str::SearchCount, m_context.language()).arg(count());
    setAccessibleName(summary);
}

void SearchResults::moveSelection(int delta) {
    if (m_hits.empty()) {
        return;
    }
    m_current = (m_current + delta + count()) % count();
    update();
}

void SearchResults::activateCurrent() {
    if (!m_hits.empty()) {
        // A copy: the receiver clears this list while handling the signal.
        const SearchHit chosen = m_hits.at(static_cast<std::size_t>(m_current));
        emit hitChosen(chosen);
    }
}

void SearchResults::reposition(int headerBottom) {
    m_headerBottom = headerBottom;
    resizeToContent();
}

void SearchResults::resizeToContent() {
    const int width = qMin(kMaxWidth, m_host->width() - 2 * kSideMargin);
    const int height = m_hits.empty() ? kEmptyHeight : count() * kRowHeight + 8;
    setGeometry((m_host->width() - width) / 2, m_headerBottom + 4, qMax(0, width), height);
}

bool SearchResults::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_host && event->type() == QEvent::Resize && isVisible()) {
        resizeToContent();
    }
    return QWidget::eventFilter(watched, event);
}

int SearchResults::rowAt(const QPoint& pos) const {
    if (m_hits.empty()) {
        return -1;
    }
    const int row = (pos.y() - 4) / kRowHeight;
    return row >= 0 && row < count() ? row : -1;
}

void SearchResults::mouseMoveEvent(QMouseEvent* event) {
    const int row = rowAt(event->position().toPoint());
    if (row >= 0 && row != m_current) {
        m_current = row;
        update();
    }
}

void SearchResults::mousePressEvent(QMouseEvent* event) {
    const int row = rowAt(event->position().toPoint());
    if (row >= 0) {
        m_current = row;
        activateCurrent();
    }
}

void SearchResults::paintEvent(QPaintEvent*) {
    const ui::Palette& p = m_context.palette();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(p.borderControl, 1));
    painter.setBrush(p.surfaceCard);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ui::tokens::kRadiusLg, ui::tokens::kRadiusLg);

    const Qt::Alignment start = Qt::AlignAbsolute | (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft);
    const i18n::AppLanguage lang = m_context.language();

    if (m_hits.empty()) {
        painter.setFont(ui::makeFont(ui::tokens::kValue, ui::FontWeight::Regular, lang));
        painter.setPen(p.textSecondary);
        painter.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignVCenter | start | Qt::TextWordWrap,
                         text(Str::SearchEmpty, lang).arg(m_query));
        return;
    }

    for (int i = 0; i < count(); ++i) {
        const QRect row(4, 4 + i * kRowHeight, width() - 8, kRowHeight);
        if (i == m_current) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(p.accentSoft);
            painter.drawRoundedRect(row, ui::tokens::kRadiusMd, ui::tokens::kRadiusMd);
        }
        const SearchHit& hit = m_hits.at(static_cast<std::size_t>(i));
        const QRect inner = row.adjusted(12, 4, -12, -4);
        painter.setFont(ui::makeFont(ui::tokens::kBody, ui::FontWeight::SemiBold, lang));
        painter.setPen(p.textPrimary);
        painter.drawText(QRect(inner.left(), inner.top(), inner.width(), 22), start | Qt::AlignVCenter, hit.title);
        if (!hit.path.isEmpty()) {
            painter.setFont(ui::makeFont(ui::tokens::kCaption, ui::FontWeight::Regular, lang));
            painter.setPen(p.textSecondary);
            painter.drawText(QRect(inner.left(), inner.top() + 22, inner.width(), 18), start | Qt::AlignVCenter, hit.path);
        }
    }
}

} // namespace lancue::settings_ui
