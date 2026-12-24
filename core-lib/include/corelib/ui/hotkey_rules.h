#pragma once

#include <optional>

#include <QStringList>

#include "corelib/platform/IGlobalHotkeyManager.h"

namespace lancue::ui {

// Why a recorded combination can't be used. Duplicate/Conflict are decided
// by the caller (it knows the other shortcuts / the OS answer).
enum class HotkeyIssue {
    None,
    // Not Ctrl and Alt together. Every ordinary shortcut apps use (Ctrl+C,
    // Ctrl+V, Ctrl+Shift+V, Alt+F4, Ctrl+F5...) uses fewer modifiers or Shift
    // instead of Alt, so requiring Ctrl+Alt keeps LanCue out of their way.
    NeedsModifier,
    WinKeyForbidden,
    UnsupportedKey,
    // A Ctrl+Alt combination the system itself uses (Linux console switching).
    Reserved,
};

// Keys every platform's hotkey manager can register: A-Z, 0-9, F1-F24, Space.
bool isRecordableHotkeyKey(Qt::Key key);

// Every shortcut must hold Ctrl and Alt together (Shift is optional). The
// Windows/Command key belongs to the OS. Ctrl+Alt+F1..F12 is refused (Linux
// switches consoles with it).
HotkeyIssue checkHotkey(const platform::HotkeyCombo& combo);

// Stable name for an issue, used as the IPC error code ("needs-modifier"...).
QString hotkeyIssueCode(HotkeyIssue issue);

// "Ctrl", "Alt", "Shift", "F" ... one entry per keycap, in display order.
QStringList keycapLabels(const platform::HotkeyCombo& combo);

enum class KeyboardNumbering {
    WindowsVirtualKey,
    MacVirtualKey,
    EvdevPlusEight, // X11 and Wayland: evdev scancode + 8
};

// The key at a physical position, ignoring the active keyboard layout, from
// what QKeyEvent::nativeVirtualKey()/nativeScanCode() report. Needed because
// QKeyEvent::key() is a Persian letter (or unreliable) under a Persian layout.
// Only the keys isRecordableHotkeyKey() allows are known; others give nullopt.
std::optional<Qt::Key> physicalKeyFromNative(KeyboardNumbering numbering, quint32 nativeVirtualKey,
                                             quint32 nativeScanCode);

// The numbering for the OS this binary was built for.
KeyboardNumbering nativeKeyboardNumbering();

} // namespace lancue::ui
