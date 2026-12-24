#pragma once

#include <optional>

#include <QPoint>
#include <QRect>
#include <QSize>

namespace lancue::ui {

// Which screen edge a docked bar (taskbar, menu bar, panel) sits on.
enum class ScreenEdge {
    None,
    Top,
    Bottom,
    Left,
    Right,
};

// Space kept between the window and the taskbar edge, and between it and
// the other screen edges.
inline constexpr int kWindowPlacementGap = 16;

// Outer (frame included) size of the settings window in device-independent
// pixels, from the available area of the screen it will open on. Worked out
// once per launch: the window has a fixed size afterwards. See the
// design spec's "Window size" section for the formula and the display table
// the unit tests are built from.
QSize settingsWindowSizeFor(const QRect& availableGeometry);

// Works out which edge the taskbar is on. The reserved strip between the
// full screen rect and the available rect is the primary signal (Qt reads it
// from the OS work area on every platform). When that gives nothing — an
// auto-hide taskbar that reserves no space, or a taskbar replacement that
// doesn't — the screen edge closest to `anchor` is used, since the tray icon
// the user just clicked always sits on the taskbar. With neither signal the
// result is ScreenEdge::None.
ScreenEdge detectTaskbarEdge(const QRect& screenGeometry,
                             const QRect& availableGeometry,
                             const std::optional<QPoint>& anchor);

// Top-left of a window of `outerSize` (frame included), docked against the
// taskbar edge and, along that edge, centered on `anchor` when there is one
// (right/bottom aligned otherwise, where trays usually live). Always fully
// inside `availableGeometry` when the window fits.
QPoint placeNearTaskbar(const QRect& screenGeometry,
                        const QRect& availableGeometry,
                        const QSize& outerSize,
                        const std::optional<QPoint>& anchor,
                        int gap = kWindowPlacementGap);

// Moves a window of `outerSize` that sits at `topLeft` the least it takes to
// lie fully inside `availableGeometry` (pinned to its top-left corner when it
// is larger than the area). Used after the window is resized for a new
// monitor, so it keeps the spot the user dropped it on instead of snapping
// back beside the taskbar.
QPoint clampIntoArea(const QRect& availableGeometry, const QSize& outerSize, const QPoint& topLeft);

} // namespace lancue::ui
