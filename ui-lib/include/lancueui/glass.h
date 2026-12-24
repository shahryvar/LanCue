#pragma once

#include <cstdint>

namespace lancue::ui {

// What the operating system's compositor gave a window as a backdrop.
enum class GlassBackdrop {
    None,       // nothing: the caller paints an ordinary translucent tint
    BlurBehind, // a plain blur of what is behind the window
    Acrylic,    // the system's acrylic material (blur plus tint and noise)
};

// Asks the compositor to draw a blurred backdrop behind the whole window
// (the window must be frameless and translucent, and must leave the places it
// wants glass in unpainted). The blur is done by the compositor itself; the
// app does no pixel work for it. `nativeWindowId` is QWidget::winId().
//
// Windows only for now: Acrylic on Windows 11 22H2+, plain blur-behind on
// older versions. Everywhere else, and when the environment variable
// LANCUE_NO_GLASS is set, this returns None. (macOS needs an NSVisualEffectView
// and KDE needs KWindowSystem; both are Phase 10 work.)
GlassBackdrop enableWindowGlass(std::uintptr_t nativeWindowId, bool darkTheme);

} // namespace lancue::ui
