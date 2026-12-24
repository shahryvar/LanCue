#pragma once

#include <QWidget>

#include "app/view_context.h"
#include "app/view_strings.h"
#include "settings_window/navigation_controller.h"

namespace lancue::settings_ui {

// A row that opens a submenu: title, a short summary of what is set inside
// (right on the end side), and a chevron. The whole row is the click target.
class MenuRow : public QWidget {
    Q_OBJECT

public:
    MenuRow(UiContext& context, NavigationController& nav, const QString& targetPageId, Str title, QWidget* parent = nullptr);

    void setSummary(const QString& summary);
    QString targetPageId() const { return m_target; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void open();
    void updateAccessible();

    UiContext& m_context;
    NavigationController& m_nav;
    QString m_target;
    Str m_title;
    QString m_summary;
    bool m_hover = false;
    bool m_pressed = false;
};

} // namespace lancue::settings_ui
