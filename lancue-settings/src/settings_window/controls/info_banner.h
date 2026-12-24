#pragma once

#include <QLabel>
#include <QWidget>

#include "app/view_context.h"
#include "app/view_strings.h"

namespace lancue::settings_ui {

// A message the user must not miss: tinted, outlined in the accent color, with
// an icon and bold text. Used for "select the text first" above the shortcuts.
class InfoBanner : public QWidget {
    Q_OBJECT

public:
    explicit InfoBanner(UiContext& context, QWidget* parent = nullptr);

    void setText(const QString& message);
    QString message() const { return m_label->text(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void applyStyle();

    UiContext& m_context;
    QLabel* m_label;
};

} // namespace lancue::settings_ui
