#pragma once

#include <QPropertyAnimation>
#include <QStringList>
#include <QWidget>

#include "app/view_context.h"
#include "settings_window/controls/breadcrumb.h"
#include "settings_window/controls/icon_button.h"
#include "settings_window/search_box.h"

namespace lancue::settings_ui {

// The strip above the page: the breadcrumb and the search magnifier. Opening search lays the field over the breadcrumb (it grows from
// the end edge toward the start) so the window never changes size.
class HeaderBar : public QWidget {
    Q_OBJECT

public:
    HeaderBar(UiContext& context, QWidget* parent = nullptr);

    void setSegments(const QStringList& segments);
    void openSearch();
    void closeSearch();
    bool isSearchOpen() const { return m_searchOpen; }
    SearchBox* searchBox() const { return m_search; }
    QSize sizeHint() const override;

signals:
    void breadcrumbClicked(int index);
    void searchOpened();
    void searchClosed();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void applyMetrics();
    void updateLabels();
    void placeSearch(qreal progress);
    QRect searchSpan() const;

    UiContext& m_context;
    Breadcrumb* m_breadcrumb;
    IconButton* m_magnifier;
    SearchBox* m_search;
    QVariantAnimation m_grow;
    bool m_searchOpen = false;
};

} // namespace lancue::settings_ui
