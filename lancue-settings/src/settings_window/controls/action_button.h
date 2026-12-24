#pragma once

#include <QAbstractButton>

#include "app/view_context.h"

namespace lancue::settings_ui {

// A text button drawn in the settings look: one filled style for the main
// action of a surface, one outlined style for everything else.
class ActionButton : public QAbstractButton {
    Q_OBJECT

public:
    enum class Kind { Secondary, Primary };

    explicit ActionButton(UiContext& context, Kind kind = Kind::Secondary, QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    UiContext& m_context;
    Kind m_kind;
    bool m_hover = false;
};

} // namespace lancue::settings_ui
