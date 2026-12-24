#pragma once

#include <QAbstractButton>
#include <QLabel>
#include <QSlider>
#include <QWidget>

#include "app/view_context.h"

namespace lancue::settings_ui {

// The slider itself: a 4px groove and a 20px handle, drawn by us. Mouse and
// keyboard behavior is QSlider's (arrows, PageUp/Down, Home/End; mirrored in
// RTL), except the wheel, which scrolls the page instead of moving a value.
class PaintedSlider : public QSlider {
    Q_OBJECT

public:
    PaintedSlider(UiContext& context, QWidget* parent = nullptr);

    QSize sizeHint() const override { return QSize(160, 28); }
    QSize minimumSizeHint() const override { return QSize(72, 28); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    int valueAt(int x) const;

    UiContext& m_context;
};

// The "∞" toggle button: down = stay until closed.
class InfinityButton : public QAbstractButton {
    Q_OBJECT

public:
    explicit InfinityButton(UiContext& context, QWidget* parent = nullptr);
    QSize sizeHint() const override { return QSize(32, 28); }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    UiContext& m_context;
};

// Slider + value + optional ∞, as one row control.
class SliderControl : public QWidget {
    Q_OBJECT

public:
    enum class Unit { Seconds, Percent };
    struct Config {
        int min;   // ms or percent
        int max;
        int step;  // ms or percent
        Unit unit;
        bool infinity; // offers "until closed" (value -1)
    };

    SliderControl(UiContext& context, const Config& config, QWidget* parent = nullptr);

    // Does not emit. -1 (or any negative) = until closed.
    void setValue(int value);
    int value() const;
    QSlider* slider() const { return m_slider; }

signals:
    // Only for changes the user made.
    void valueEdited(int value);

private:
    void updateLabel();
    void applyStyle();
    int valueLabelWidth() const;

    UiContext& m_context;
    Config m_config;
    PaintedSlider* m_slider;
    QLabel* m_label;
    InfinityButton* m_infinity = nullptr;
};

} // namespace lancue::settings_ui
