#pragma once

#include <vector>

#include <QWidget>

#include "app/view_context.h"
#include "settings_window/search_index.h"

namespace lancue::settings_ui {

// The floating list under the header: up to 6 rows of title + page name, or
// a one-line "nothing found" message. It floats, so the page never moves.
class SearchResults : public QWidget {
    Q_OBJECT

public:
    SearchResults(UiContext& context, QWidget* host);

    // `query` is shown in the empty message.
    void setHits(std::vector<SearchHit> hits, const QString& query);
    void moveSelection(int delta);
    // Emits hitChosen for the highlighted row (nothing when empty).
    void activateCurrent();
    int count() const { return static_cast<int>(m_hits.size()); }
    // Positions the panel under `headerBottom` inside the host.
    void reposition(int headerBottom);

signals:
    void hitChosen(const lancue::settings_ui::SearchHit& hit);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    int rowAt(const QPoint& pos) const;
    void resizeToContent();

    UiContext& m_context;
    QWidget* m_host;
    std::vector<SearchHit> m_hits;
    QString m_query;
    int m_current = 0;
    int m_headerBottom = 0;
};

} // namespace lancue::settings_ui
