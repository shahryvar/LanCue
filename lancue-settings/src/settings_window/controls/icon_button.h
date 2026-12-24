#pragma once

#include <QAbstractButton>

#include "app/view_context.h"
#include "lancueui/icons.h"

namespace lancue::settings_ui {

// A round button with a painted icon: back, forward, search, close.
class IconButton : public QAbstractButton {
    Q_OBJECT

public:
    // `mirrorInRtl` flips the icon in right-to-left (arrows, chevrons).
    IconButton(UiContext& context, ui::IconId icon, int size, bool mirrorInRtl, QWidget* parent = nullptr);

    void setIconId(ui::IconId icon);
    QSize sizeHint() const override { return QSize(m_size, m_size); }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    UiContext& m_context;
    ui::IconId m_icon;
    int m_size;
    bool m_mirror;
    bool m_hover = false;
};

} // namespace lancue::settings_ui
