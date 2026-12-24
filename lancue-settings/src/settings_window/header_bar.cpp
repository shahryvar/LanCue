#include "settings_window/header_bar.h"

#include "app/view_strings.h"

#include <QEvent>
#include <QHBoxLayout>

namespace lancue::settings_ui {

namespace {
constexpr int kMagnifierSize = 36;
} // namespace

HeaderBar::HeaderBar(UiContext& context, QWidget* parent)
    : QWidget(parent),
      m_context(context),
      m_breadcrumb(new Breadcrumb(context, this)),
      m_magnifier(new IconButton(context, ui::IconId::Search, kMagnifierSize, false, this)),
      m_search(new SearchBox(context, this)) {
    auto* layout = new QHBoxLayout(this);
    layout->setSpacing(ui::tokens::kSpace1);
    layout->addWidget(m_breadcrumb, 1);
    layout->addWidget(m_magnifier);

    m_search->hide();
    m_grow.setDuration(ui::tokens::kMotionBase);
    m_grow.setStartValue(0.0);
    m_grow.setEndValue(1.0);
    connect(&m_grow, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) { placeSearch(v.toReal()); });

    connect(m_magnifier, &QAbstractButton::clicked, this, &HeaderBar::openSearch);
    connect(m_search, &SearchBox::closeRequested, this, &HeaderBar::closeSearch);
    connect(m_breadcrumb, &Breadcrumb::segmentClicked, this, &HeaderBar::breadcrumbClicked);

    connect(&m_context, &UiContext::densityChanged, this, &HeaderBar::applyMetrics);
    connect(&m_context, &UiContext::languageChanged, this, &HeaderBar::updateLabels);
    applyMetrics();
    updateLabels();
}

void HeaderBar::applyMetrics() {
    setFixedHeight(m_context.metrics().headerHeight);
    const int pad = m_context.metrics().pagePaddingH;
    layout()->setContentsMargins(pad, 0, pad, 0);
    if (m_searchOpen) {
        placeSearch(1.0);
    }
}

void HeaderBar::updateLabels() {
    const i18n::AppLanguage lang = m_context.language();
    m_magnifier->setAccessibleName(text(Str::SearchOpen, lang));
    m_magnifier->setToolTip(text(Str::SearchOpen, lang));
}

QSize HeaderBar::sizeHint() const {
    return QSize(0, m_context.metrics().headerHeight);
}

void HeaderBar::setSegments(const QStringList& segments) {
    m_breadcrumb->setSegments(segments);
}

// The span the open field may use: from the breadcrumb's start edge to the
// magnifier's end edge (Back/Forward stay visible).
QRect HeaderBar::searchSpan() const {
    const QRect crumb = m_breadcrumb->geometry();
    const QRect mag = m_magnifier->geometry();
    const int left = qMin(crumb.left(), mag.left());
    const int right = qMax(crumb.right(), mag.right());
    return QRect(left, (height() - 36) / 2, right - left + 1, 36);
}

void HeaderBar::placeSearch(qreal progress) {
    const QRect span = searchSpan();
    const int closedWidth = kMagnifierSize;
    const int width = closedWidth + static_cast<int>((span.width() - closedWidth) * progress);
    const int x = isRightToLeft() ? span.left() : span.right() + 1 - width;
    m_search->setGeometry(x, span.top(), width, 36);
}

void HeaderBar::openSearch() {
    if (m_searchOpen) {
        m_search->focusField();
        return;
    }
    m_searchOpen = true;
    m_search->show();
    m_search->raise();
    placeSearch(0.0);
    m_grow.stop();
    m_grow.start();
    m_search->focusField();
    emit searchOpened();
}

void HeaderBar::closeSearch() {
    if (!m_searchOpen) {
        return;
    }
    m_searchOpen = false;
    m_grow.stop();
    m_search->clear();
    m_search->hide();
    emit searchClosed();
}

void HeaderBar::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (m_searchOpen) {
        placeSearch(1.0);
    }
}

void HeaderBar::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LayoutDirectionChange && m_searchOpen) {
        placeSearch(1.0);
    }
    QWidget::changeEvent(event);
}

} // namespace lancue::settings_ui
