#pragma once

#include <QAbstractButton>
#include <QWidget>

#include "app/view_context.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

// A caption button of the custom title bar (minimize, close).
class CaptionButton : public QAbstractButton {
    Q_OBJECT

public:
    CaptionButton(UiContext& context, ui::IconId icon, bool isClose, QWidget* parent = nullptr);
    QSize sizeHint() const override { return QSize(38, 28); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    UiContext& m_context;
    ui::IconId m_icon;
    bool m_isClose;
    bool m_hover = false;
};

// The window has no system frame. This strip is its title bar: the logo and
// the name on the start side, and on the end side a small capsule holding
// Minimize and Close (mirrored in right-to-left, as Windows does). Dragging it moves the window through the
// OS's own move loop, so snapping and multi-monitor behavior stay native.
class TitleBar : public QWidget {
    Q_OBJECT

public:
    static constexpr int kHeight = 44;

    explicit TitleBar(UiContext& context, QWidget* parent = nullptr);

signals:
    void minimizeRequested();
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void updateLabels();

    UiContext& m_context;
    CaptionButton* m_minimize;
    CaptionButton* m_close;
};

} // namespace lancue::settings_ui
