#pragma once

#include <functional>

#include <QLabel>
#include <QTimer>
#include <QWidget>

#include "app/view_context.h"
#include "settings_window/controls/action_button.h"

namespace lancue::settings_ui {

// A message that floats over the bottom of the page without changing the
// page's height: "Defaults restored · Undo", or why a shortcut was refused.
class OverlayFlyout : public QWidget {
    Q_OBJECT

public:
    enum class Kind { Info, Error };

    // `host` is the widget it floats over (it follows the host's size).
    OverlayFlyout(UiContext& context, QWidget* host);

    // `actionText` empty = no button. A second call replaces the first.
    void showMessage(const QString& message, Kind kind, int durationMs = 8000, const QString& actionText = {},
                     std::function<void()> action = {});
    void dismiss();

    QString message() const { return m_message->text(); }
    bool isShowing() const { return !isHidden(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void reposition();
    void applyStyle();

    UiContext& m_context;
    QWidget* m_host;
    QLabel* m_message;
    ActionButton* m_action;
    QTimer m_timer;
    Kind m_kind = Kind::Info;
    std::function<void()> m_callback;
};

} // namespace lancue::settings_ui
