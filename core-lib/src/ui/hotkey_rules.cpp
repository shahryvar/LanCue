#include "corelib/ui/hotkey_rules.h"

#include <array>

namespace lancue::ui {

bool isRecordableHotkeyKey(Qt::Key key) {
    return (key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9) ||
           (key >= Qt::Key_F1 && key <= Qt::Key_F24) || key == Qt::Key_Space;
}

HotkeyIssue checkHotkey(const platform::HotkeyCombo& combo) {
    if (!isRecordableHotkeyKey(combo.key)) {
        return HotkeyIssue::UnsupportedKey;
    }
    if (combo.modifiers & Qt::MetaModifier) {
        return HotkeyIssue::WinKeyForbidden;
    }
    const bool ctrl = combo.modifiers & Qt::ControlModifier;
    const bool alt = combo.modifiers & Qt::AltModifier;
    if (!ctrl || !alt) {
        return HotkeyIssue::NeedsModifier;
    }
    // Exactly Ctrl+Alt+F1..F12: virtual-console switching on Linux.
    const bool onlyCtrlAlt = (combo.modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier)) ==
                             (Qt::ControlModifier | Qt::AltModifier);
    if (onlyCtrlAlt && combo.key >= Qt::Key_F1 && combo.key <= Qt::Key_F12) {
        return HotkeyIssue::Reserved;
    }
    return HotkeyIssue::None;
}

QString hotkeyIssueCode(HotkeyIssue issue) {
    switch (issue) {
        case HotkeyIssue::None:
            return QStringLiteral("none");
        case HotkeyIssue::NeedsModifier:
            return QStringLiteral("needs-modifier");
        case HotkeyIssue::WinKeyForbidden:
            return QStringLiteral("win-key");
        case HotkeyIssue::UnsupportedKey:
            return QStringLiteral("unsupported-key");
        case HotkeyIssue::Reserved:
            return QStringLiteral("reserved");
    }
    return QStringLiteral("invalid");
}

QStringList keycapLabels(const platform::HotkeyCombo& combo) {
    return combo.toString().split(QChar(u'+'), Qt::SkipEmptyParts);
}

namespace {

// kVK_ANSI_* from Carbon's Events.h, indexed by Qt::Key_A..Key_Z.
constexpr std::array<int, 26> kMacLetters{0x00, 0x0B, 0x08, 0x02, 0x0E, 0x03, 0x05, 0x04, 0x22, 0x26, 0x28, 0x25, 0x2E,
                                          0x2D, 0x1F, 0x23, 0x0C, 0x0F, 0x01, 0x11, 0x20, 0x09, 0x0D, 0x07, 0x10, 0x06};
// Digits 0..9.
constexpr std::array<int, 10> kMacDigits{0x1D, 0x12, 0x13, 0x14, 0x15, 0x17, 0x16, 0x1A, 0x1C, 0x19};
// F1..F20 (F21-F24 don't exist on a Mac).
constexpr std::array<int, 20> kMacFunction{0x7A, 0x78, 0x63, 0x76, 0x60, 0x61, 0x62, 0x64, 0x65, 0x6D,
                                           0x67, 0x6F, 0x69, 0x6B, 0x71, 0x6A, 0x40, 0x4F, 0x50, 0x5A};

// Linux evdev KEY_* codes, indexed by Qt::Key_A..Key_Z.
constexpr std::array<int, 26> kEvdevLetters{30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
                                            49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
constexpr std::array<int, 10> kEvdevDigits{11, 2, 3, 4, 5, 6, 7, 8, 9, 10};

int evdevFunctionKey(int n) { // n = 1..24
    if (n <= 10) {
        return 58 + n; // KEY_F1 = 59 ... KEY_F10 = 68
    }
    if (n <= 12) {
        return 87 + (n - 11); // KEY_F11 = 87, KEY_F12 = 88
    }
    return 183 + (n - 13); // KEY_F13 = 183 ... KEY_F24 = 194
}

std::optional<Qt::Key> windowsKey(quint32 vk) {
    if ((vk >= 0x41 && vk <= 0x5A) || (vk >= 0x30 && vk <= 0x39)) {
        return static_cast<Qt::Key>(vk); // Qt::Key_A.. and Key_0.. equal the ASCII codes
    }
    if (vk >= 0x70 && vk <= 0x87) {
        return static_cast<Qt::Key>(Qt::Key_F1 + (vk - 0x70));
    }
    if (vk == 0x20) {
        return Qt::Key_Space;
    }
    return std::nullopt;
}

std::optional<Qt::Key> macKey(quint32 code) {
    const int value = static_cast<int>(code);
    for (int i = 0; i < 26; ++i) {
        if (kMacLetters[static_cast<std::size_t>(i)] == value) {
            return static_cast<Qt::Key>(Qt::Key_A + i);
        }
    }
    for (int i = 0; i < 10; ++i) {
        if (kMacDigits[static_cast<std::size_t>(i)] == value) {
            return static_cast<Qt::Key>(Qt::Key_0 + i);
        }
    }
    for (int i = 0; i < 20; ++i) {
        if (kMacFunction[static_cast<std::size_t>(i)] == value) {
            return static_cast<Qt::Key>(Qt::Key_F1 + i);
        }
    }
    return value == 0x31 ? std::optional<Qt::Key>(Qt::Key_Space) : std::nullopt;
}

std::optional<Qt::Key> evdevKey(quint32 scanCode) {
    if (scanCode < 8) {
        return std::nullopt;
    }
    const int value = static_cast<int>(scanCode) - 8;
    for (int i = 0; i < 26; ++i) {
        if (kEvdevLetters[static_cast<std::size_t>(i)] == value) {
            return static_cast<Qt::Key>(Qt::Key_A + i);
        }
    }
    for (int i = 0; i < 10; ++i) {
        if (kEvdevDigits[static_cast<std::size_t>(i)] == value) {
            return static_cast<Qt::Key>(Qt::Key_0 + i);
        }
    }
    for (int n = 1; n <= 24; ++n) {
        if (evdevFunctionKey(n) == value) {
            return static_cast<Qt::Key>(Qt::Key_F1 + (n - 1));
        }
    }
    return value == 57 ? std::optional<Qt::Key>(Qt::Key_Space) : std::nullopt;
}

} // namespace

std::optional<Qt::Key> physicalKeyFromNative(KeyboardNumbering numbering, quint32 nativeVirtualKey,
                                             quint32 nativeScanCode) {
    switch (numbering) {
        case KeyboardNumbering::WindowsVirtualKey:
            return windowsKey(nativeVirtualKey);
        case KeyboardNumbering::MacVirtualKey:
            return macKey(nativeVirtualKey);
        case KeyboardNumbering::EvdevPlusEight:
            return evdevKey(nativeScanCode);
    }
    return std::nullopt;
}

KeyboardNumbering nativeKeyboardNumbering() {
#if defined(Q_OS_WIN)
    return KeyboardNumbering::WindowsVirtualKey;
#elif defined(Q_OS_MACOS)
    return KeyboardNumbering::MacVirtualKey;
#else
    return KeyboardNumbering::EvdevPlusEight;
#endif
}

} // namespace lancue::ui
