#include <catch2/catch_test_macros.hpp>

#include <QSet>

#include "corelib/ui/hotkey_rules.h"
#include "corelib/ui/search_text.h"
#include "corelib/ui/undo_history.h"

using namespace lancue::ui;
using lancue::platform::HotkeyCombo;

TEST_CASE("normalizeSearchText folds Persian and Arabic variants", "[search]") {
    // Arabic yeh/kaf match the Persian letters.
    CHECK(normalizeSearchText(QString::fromUtf8("\xD9\x83\xD8\xAA\xD8\xA7\xD8\xA8")) ==
          normalizeSearchText(QString::fromUtf8("\xDA\xA9\xD8\xAA\xD8\xA7\xD8\xA8")));
    CHECK(normalizeSearchText(QString::fromUtf8("\xD9\x8A")) == QString::fromUtf8("\xDB\x8C"));
    // Persian and Arabic-Indic digits become ASCII.
    CHECK(normalizeSearchText(QString::fromUtf8("\xDB\xB1\xDB\xB2 \xD9\xA3")) == QStringLiteral("12 3"));
    // Tatweel, ZWNJ and diacritics vanish; case folds; spaces collapse.
    CHECK(normalizeSearchText(QString::fromUtf8("\xD8\xAA\xD9\x80\xD8\xA7")) == QString::fromUtf8("\xD8\xAA\xD8\xA7"));
    CHECK(normalizeSearchText(QStringLiteral("  Toast   DURATION ")) == QStringLiteral("toast duration"));
    CHECK(normalizeSearchText(QString(u'a') + QChar(0x200C) + QChar(u'b')) == QStringLiteral("ab"));
}

TEST_CASE("searchScore needs every token and prefers word starts", "[search]") {
    const QString hay = normalizeSearchText(QStringLiteral("Toast duration how long it stays"));
    CHECK(searchScore(hay, searchTokens(QStringLiteral("toast dur"))) > 0);
    CHECK(searchScore(hay, searchTokens(QStringLiteral("toast missing"))) == 0);
    CHECK(searchScore(hay, {}) == 0);
    // A token must start a word: "ura" sits inside "duration" and doesn't count.
    CHECK(searchScore(hay, searchTokens(QStringLiteral("ura"))) == 0);
    CHECK(searchScore(hay, searchTokens(QStringLiteral("stays"))) > 0);
}

TEST_CASE("UndoHistory merges quick changes to one key", "[undo]") {
    int value = 0;
    UndoHistory h;
    auto change = [&](int from, int to, qint64 now) {
        value = to;
        h.record(QStringLiteral("v"), [&value, from] { value = from; }, [&value, to] { value = to; }, now);
    };
    change(0, 1, 0);
    change(1, 2, 500);
    change(2, 3, 1000); // all within 1.5 s of the previous change: one step
    CHECK(h.undo());
    CHECK(value == 0);
    CHECK_FALSE(h.canUndo());
    CHECK(h.redo());
    CHECK(value == 3);

    change(3, 4, 10000); // far later: a separate step
    change(4, 5, 20000);
    CHECK(h.undo());
    CHECK(value == 4);
    CHECK(h.undo());
    CHECK(value == 3);
}

TEST_CASE("UndoHistory new change clears redo; different key doesn't merge", "[undo]") {
    int a = 0, b = 0;
    UndoHistory h;
    h.record(QStringLiteral("a"), [&] { a = 0; }, [&] { a = 1; }, 0);
    a = 1;
    h.record(QStringLiteral("b"), [&] { b = 0; }, [&] { b = 1; }, 10);
    b = 1;
    h.undo();
    CHECK(b == 0);
    CHECK(h.canRedo());
    a = 2;
    h.record(QStringLiteral("a"), [&] { a = 1; }, [&] { a = 2; }, 5000);
    CHECK_FALSE(h.canRedo());
    h.undo();
    CHECK(a == 1); // not merged with the earlier "a" step
    CHECK(h.canUndo());
}

TEST_CASE("UndoHistory does not merge into a step that was just undone and redone", "[undo]") {
    int v = 0;
    UndoHistory h;
    h.record(QStringLiteral("v"), [&] { v = 0; }, [&] { v = 1; }, 0);
    v = 1;
    h.undo();
    h.redo();
    v = 2;
    h.record(QStringLiteral("v"), [&] { v = 1; }, [&] { v = 2; }, 100);
    h.undo();
    CHECK(v == 1); // second step, not merged
}

TEST_CASE("checkHotkey enforces the shortcut rules", "[hotkey]") {
    const auto issue = [](Qt::KeyboardModifiers m, Qt::Key k) { return checkHotkey(HotkeyCombo{m, k}); };
    constexpr auto kCtrl = Qt::ControlModifier;
    constexpr auto kAlt = Qt::AltModifier;
    constexpr auto kShift = Qt::ShiftModifier;

    // Fine: Ctrl and Alt together, with or without Shift (the shipped defaults).
    CHECK(issue(kCtrl | kAlt, Qt::Key_F) == HotkeyIssue::None);
    CHECK(issue(kCtrl | kAlt | kShift, Qt::Key_L) == HotkeyIssue::None);
    CHECK(issue(kCtrl | kAlt, Qt::Key_1) == HotkeyIssue::None);
    CHECK(issue(kCtrl | kAlt, Qt::Key_Space) == HotkeyIssue::None);
    CHECK(issue(kCtrl | kAlt, Qt::Key_F13) == HotkeyIssue::None);
    CHECK(issue(kCtrl | kAlt, Qt::Key_F5) == HotkeyIssue::Reserved); // Ctrl+Alt+F1..F12: Linux consoles
    CHECK(issue(kCtrl | kAlt | kShift, Qt::Key_F1) == HotkeyIssue::None);

    // The shortcuts every app already uses are all refused: copy, paste, cut,
    // undo, select all, save, print, find... with Ctrl alone or with Shift.
    for (const Qt::Key key : {Qt::Key_C, Qt::Key_V, Qt::Key_X, Qt::Key_Z, Qt::Key_Y, Qt::Key_A, Qt::Key_S, Qt::Key_P, Qt::Key_F,
                              Qt::Key_N, Qt::Key_O, Qt::Key_W, Qt::Key_T, Qt::Key_Q}) {
        CHECK(issue(kCtrl, key) == HotkeyIssue::NeedsModifier);
        CHECK(issue(kCtrl | kShift, key) == HotkeyIssue::NeedsModifier); // Ctrl+Shift+V, Ctrl+Shift+T...
        CHECK(issue(kAlt, key) == HotkeyIssue::NeedsModifier);
        CHECK(issue(kAlt | kShift, key) == HotkeyIssue::NeedsModifier); // Alt+Shift switches the input language
    }
    CHECK(issue(Qt::NoModifier, Qt::Key_F) == HotkeyIssue::NeedsModifier);
    CHECK(issue(kShift, Qt::Key_F) == HotkeyIssue::NeedsModifier);
    // Function keys: Alt+F4, Ctrl+F4, F5, Shift+F10 and friends.
    CHECK(issue(Qt::NoModifier, Qt::Key_F9) == HotkeyIssue::NeedsModifier);
    CHECK(issue(kAlt, Qt::Key_F4) == HotkeyIssue::NeedsModifier);
    CHECK(issue(kCtrl, Qt::Key_F4) == HotkeyIssue::NeedsModifier);
    CHECK(issue(kCtrl, Qt::Key_F5) == HotkeyIssue::NeedsModifier);
    CHECK(issue(kShift, Qt::Key_F10) == HotkeyIssue::NeedsModifier);

    // The OS owns the Windows key and Ctrl+Alt+F1..F12 (console switching).
    CHECK(issue(kCtrl | kAlt | Qt::MetaModifier, Qt::Key_F) == HotkeyIssue::WinKeyForbidden);
    CHECK(issue(kCtrl | kAlt, Qt::Key_F1) == HotkeyIssue::Reserved);
    CHECK(issue(kCtrl | kAlt, Qt::Key_F12) == HotkeyIssue::Reserved);
    // Keys the managers can't register.
    CHECK(issue(kCtrl | kAlt, Qt::Key_Escape) == HotkeyIssue::UnsupportedKey);
    CHECK(issue(kCtrl | kAlt, Qt::Key_Left) == HotkeyIssue::UnsupportedKey);
    CHECK(hotkeyIssueCode(HotkeyIssue::Reserved) == QStringLiteral("reserved"));
    CHECK(hotkeyIssueCode(HotkeyIssue::NeedsModifier) == QStringLiteral("needs-modifier"));
}

TEST_CASE("physicalKeyFromNative maps every recordable key on each OS", "[hotkey]") {
    // Windows: VK codes.
    CHECK(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x41, 0) == Qt::Key_A);
    CHECK(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x39, 0) == Qt::Key_9);
    CHECK(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x7B, 0) == Qt::Key_F12);
    CHECK(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x87, 0) == Qt::Key_F24);
    CHECK(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x20, 0) == Qt::Key_Space);
    CHECK_FALSE(physicalKeyFromNative(KeyboardNumbering::WindowsVirtualKey, 0x1B, 0).has_value()); // Esc

    // Linux: scancode = evdev + 8.
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 38) == Qt::Key_A);   // KEY_A = 30
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 10) == Qt::Key_1);   // KEY_1 = 2
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 19) == Qt::Key_0);   // KEY_0 = 11
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 67) == Qt::Key_F1);  // KEY_F1 = 59
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 95) == Qt::Key_F11); // KEY_F11 = 87
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 191) == Qt::Key_F13); // KEY_F13 = 183
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 202) == Qt::Key_F24); // KEY_F24 = 194
    CHECK(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 65) == Qt::Key_Space);
    CHECK_FALSE(physicalKeyFromNative(KeyboardNumbering::EvdevPlusEight, 0, 9).has_value()); // Esc

    // macOS: kVK_ANSI_* codes.
    CHECK(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x00, 0) == Qt::Key_A);
    CHECK(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x06, 0) == Qt::Key_Z);
    CHECK(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x1D, 0) == Qt::Key_0);
    CHECK(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x7A, 0) == Qt::Key_F1);
    CHECK(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x31, 0) == Qt::Key_Space);
    CHECK_FALSE(physicalKeyFromNative(KeyboardNumbering::MacVirtualKey, 0x35, 0).has_value()); // Esc
}

TEST_CASE("physical key tables are one-to-one", "[hotkey]") {
    for (const auto numbering : {KeyboardNumbering::MacVirtualKey, KeyboardNumbering::EvdevPlusEight}) {
        QSet<int> seen;
        for (quint32 code = 0; code < 260; ++code) {
            const auto key = physicalKeyFromNative(numbering, code, code);
            if (key) {
                CHECK_FALSE(seen.contains(static_cast<int>(*key))); // no key reachable from two codes
                seen.insert(static_cast<int>(*key));
                CHECK(isRecordableHotkeyKey(*key));
            }
        }
        // A-Z (26) + 0-9 (10) + Space + F-keys: 20 on Mac, 24 elsewhere.
        CHECK(seen.size() == (numbering == KeyboardNumbering::MacVirtualKey ? 57 : 61));
    }
}
