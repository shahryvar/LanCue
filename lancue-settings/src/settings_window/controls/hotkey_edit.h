#pragma once

#include <optional>

#include <QTimer>
#include <QWidget>

#include "app/view_context.h"
#include "corelib/platform/IGlobalHotkeyManager.h"
#include "corelib/ui/hotkey_rules.h"

namespace lancue::settings_ui {

// Shows a shortcut as keycaps and records a new one. Idle -> Recording on
// click/Enter/Space; Esc cancels, a non-modifier key ends
// the recording. The keys come from the physical position (see
// ui::physicalKeyFromNative), so a Persian layout records the Latin letter.
// It only reports what was pressed; the page decides whether it is allowed.
class HotkeyEdit : public QWidget {
    Q_OBJECT

public:
    explicit HotkeyEdit(UiContext& context, QWidget* parent = nullptr);

    void setCombo(const std::optional<platform::HotkeyCombo>& combo);
    // While the daemon is asked whether it can register the new shortcut.
    void setChecking(bool checking);
    // Red outline until the next recording starts or the shortcut changes.
    void setRejected(bool rejected);
    bool isRecording() const { return m_recording; }
    void startRecording();
    void cancelRecording();

    // The row's description shows this while recording.
    QString recordingHint() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void recordingChanged(bool recording);
    void captured(const lancue::platform::HotkeyCombo& combo);
    // A key the app can't register (arrows, Enter, punctuation...).
    void keyRejected(lancue::ui::HotkeyIssue issue);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    void stopRecording();
    QStringList heldLabels() const;
    int capHeight() const;
    void drawCaps(class QPainter& painter, const QStringList& labels, const QRect& area) const;

    UiContext& m_context;
    std::optional<platform::HotkeyCombo> m_combo;
    bool m_recording = false;
    bool m_checking = false;
    bool m_rejected = false;
    Qt::KeyboardModifiers m_held = Qt::NoModifier;
    QTimer m_idleTimer;
};

} // namespace lancue::settings_ui
