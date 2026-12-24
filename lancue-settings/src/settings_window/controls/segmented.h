#pragma once

#include <vector>

#include <QStringList>
#include <QWidget>

#include "app/view_context.h"

namespace lancue::settings_ui {

// A row of mutually exclusive options drawn as one pill (language, theme).
// Left/Right arrows move the choice (mirrored in RTL), Home/End jump.
class Segmented : public QWidget {
    Q_OBJECT

public:
    Segmented(UiContext& context, QWidget* parent = nullptr);

    void setOptions(const QStringList& labels);
    void setCurrentIndex(int index);
    int currentIndex() const { return m_current; }

    QSize sizeHint() const override;
    // Narrow enough to squeeze: labels are elided when there is no room.
    QSize minimumSizeHint() const override;

signals:
    // Only for changes the user made, not for setCurrentIndex().
    void indexChanged(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QRect optionRect(int index) const;
    int optionAt(const QPoint& pos) const;
    int naturalWidth(int index) const;
    // Width of every option for the current widget width: natural, grown
    // evenly to fill a wider row, or shrunk in proportion when too narrow.
    std::vector<int> optionWidths() const;
    void select(int index);

    UiContext& m_context;
    QStringList m_labels;
    int m_current = 0;
};

} // namespace lancue::settings_ui
