#pragma once

#include <QWidget>

#include "app/view_context.h"

namespace lancue::settings_ui {

// A 3x3 grid of dots standing for the screen; the chosen spot is a capsule.
// It is a picture of the physical screen, so it never mirrors in RTL.
// Cells are numbered row by row, 0 = top left ... 8 = bottom right.
class PositionPicker : public QWidget {
    Q_OBJECT

public:
    explicit PositionPicker(UiContext& context, QWidget* parent = nullptr);

    void setIndex(int index);
    int index() const { return m_index; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    // Only for choices the user made.
    void indexChosen(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    QRect cellRect(int index) const;
    int cellAt(const QPoint& pos) const;
    void choose(int index);

    UiContext& m_context;
    int m_index = 8;
    int m_cursor = 8; // the keyboard's cell
};

} // namespace lancue::settings_ui
