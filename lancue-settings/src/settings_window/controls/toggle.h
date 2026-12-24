#pragma once

#include <QAbstractButton>
#include <QVariantAnimation>

#include "app/view_context.h"

namespace lancue::settings_ui {

// An on/off switch, 40x24 plus a 3px margin for the focus ring. Being a checkable QAbstractButton it gets Space,
// focus and screen-reader support from Qt; only the drawing is ours. The
// knob sits on the end side of the app direction when on (mirrored in RTL).
class Toggle : public QAbstractButton {
    Q_OBJECT

public:
    explicit Toggle(UiContext& context, QWidget* parent = nullptr);

    // Sets the state without animating (used when settings arrive).
    void setCheckedSilently(bool checked);

    QSize sizeHint() const override { return QSize(46, 30); }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    UiContext& m_context;
    QVariantAnimation m_slide;
    qreal m_position = 0.0; // 0 = off side, 1 = on side
};

} // namespace lancue::settings_ui
