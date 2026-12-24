#pragma once

#include <QLabel>
#include <QTimer>
#include <QWidget>

#include "app/view_context.h"
#include "settings_window/control_registry.h"

namespace lancue::settings_ui {

class JustifiedLabel;

// What a row is, for the registry: its permanent address and its words.
struct RowSpec {
    QString pageId;
    QString controlId;
    Str title;
    Str description = Str::Count_;
    QStringList keywords;
    // The control goes under the text, across the full width (wide controls).
    bool stacked = false;
    // One step less vertical padding, for pages with many rows (Shortcuts).
    bool dense = false;
};

// One setting: title and one-line description on the start side, the control
// on the end side. Registers itself so search and navigation can find it.
class SettingRow : public QWidget {
    Q_OBJECT

public:
    SettingRow(UiContext& context, ControlRegistry& registry, const RowSpec& spec, QWidget* control,
               QWidget* parent = nullptr);

    QWidget* control() const { return m_control; }

    // Replaces the description for a moment (the hotkey hint); an empty text
    // brings the normal one back.
    void setDescriptionOverride(const QString& text);

    // The 1.2s outline that shows where a search result landed.
    void flash();

    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void applyStyle();
    void applyText();
    void applyPadding();
    bool clickTogglesControl() const;

    UiContext& m_context;
    RowSpec m_spec;
    QWidget* m_control;
    QLabel* m_title;
    JustifiedLabel* m_description;
    QString m_descriptionOverride;
    QTimer m_flashTimer;
    bool m_flashing = false;
    bool m_hover = false;
};

// A rounded surface that stacks SettingRows with hairline separators.
class SettingsCard : public QWidget {
    Q_OBJECT

public:
    explicit SettingsCard(UiContext& context, QWidget* parent = nullptr);

    void addRow(QWidget* row);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    UiContext& m_context;
};

} // namespace lancue::settings_ui
