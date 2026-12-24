#pragma once

#include <QLabel>
#include <QWidget>

#include "app/view_context.h"
#include "app/view_strings.h"
#include "settings_window/controls/icon_button.h"

namespace lancue::settings_ui {

// A command to read and copy: a caption, the command in a monospace box, and a
// copy button. The command is always left-to-right.
class CodeBlock : public QWidget {
    Q_OBJECT

public:
    CodeBlock(UiContext& context, Str caption, const QString& command, QWidget* parent = nullptr);

    QString command() const { return m_command; }

signals:
    // After the command was put on the clipboard.
    void copied();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void applyStyle();

    UiContext& m_context;
    Str m_captionId;
    QString m_command;
    QLabel* m_caption;
    QLabel* m_code;
    IconButton* m_copy;
};

} // namespace lancue::settings_ui
