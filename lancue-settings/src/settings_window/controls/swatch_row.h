#pragma once

#include <QWidget>

#include "app/view_context.h"

namespace lancue::settings_ui {

// Eight colored circles to pick one layout color from; 0 = none picked.
class SwatchRow : public QWidget {
    Q_OBJECT

public:
    explicit SwatchRow(UiContext& context, QWidget* parent = nullptr);

    // 0..8; does not emit.
    void setSelected(int swatch);
    int selected() const { return m_selected; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    // 1..8, only for choices the user made.
    void swatchChosen(int swatch);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;

private:
    QRectF swatchRect(int swatch) const; // swatch 1..8
    int swatchAt(const QPoint& pos) const;
    void choose(int swatch);

    UiContext& m_context;
    int m_selected = 0;
    int m_cursor = 1;
};

} // namespace lancue::settings_ui
