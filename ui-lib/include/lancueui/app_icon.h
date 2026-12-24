#pragma once

#include <QIcon>

namespace lancue::ui {

// LanCue's icon (tray and window), painted at several sizes so every DPI
// scale gets a crisp one. No bitmap asset: Phase 10 swaps in the final
// artwork.
QIcon makeAppIcon();

} // namespace lancue::ui
