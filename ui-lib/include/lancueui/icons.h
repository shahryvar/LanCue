#pragma once

#include <QColor>
#include <QPainter>
#include <QRectF>

namespace lancue::ui {

// Icons are drawn as vector paths with QPainter instead of text glyphs or
// emoji: the symbols a settings window needs (magnifier, check, cross) don't
// exist in Manrope or Vazirmatn, and the system fallback font looks different
// on every OS.
enum class IconId {
    Home,
    Gear,
    Bell,
    Cursor,
    Palette,
    Key,
    Info,
    Back,
    Forward,
    Search,
    Close,
    Check,
    Menu,
    Minimize,
    Copy,
    External,
};

// Draws `id` filling `rect` (square; the shorter side wins). The artwork is
// designed on a 20x20 grid with a 2px safe margin and a 1.75px stroke.
void paintIcon(QPainter& painter, IconId id, const QRectF& rect, const QColor& color);

} // namespace lancue::ui
