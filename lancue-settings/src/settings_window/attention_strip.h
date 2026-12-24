#pragma once

#include <functional>

#include <QLabel>
#include <QWidget>

#include "app/view_context.h"
#include "settings_window/controls/action_button.h"

namespace lancue::settings_ui {

// A warning band under the header (core not running, save failed) with an
// optional action button. Hidden when there is nothing to say.
class AttentionStrip : public QWidget {
    Q_OBJECT

public:
    explicit AttentionStrip(UiContext& context, QWidget* parent = nullptr);

    // Empty `message` hides the strip.
    void setMessage(const QString& message, const QString& actionText = {}, std::function<void()> action = {});
    QString message() const { return m_label->text(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void applyStyle();

    UiContext& m_context;
    QLabel* m_label;
    ActionButton* m_action;
    std::function<void()> m_callback;
};

} // namespace lancue::settings_ui
