#pragma once

#include <QLineEdit>
#include <QWidget>

#include "app/view_context.h"
#include "settings_window/controls/icon_button.h"

namespace lancue::settings_ui {

// The search field: a pill with a magnifier, the text, and a close button.
// Up/Down/Enter/Esc are reported as signals instead of editing the text.
class SearchBox : public QWidget {
    Q_OBJECT

public:
    explicit SearchBox(UiContext& context, QWidget* parent = nullptr);

    QString query() const { return m_edit->text(); }
    void clear() { m_edit->clear(); }
    void focusField();
    QLineEdit* edit() const { return m_edit; }

signals:
    void textChanged(const QString& text);
    // Qt::Key_Up, Key_Down, Key_Return (Enter too) or Key_Escape.
    void navigationKey(int key);
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void applyStyle();

    UiContext& m_context;
    QLineEdit* m_edit;
    IconButton* m_close;
};

} // namespace lancue::settings_ui
