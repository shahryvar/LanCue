#include "lancueui/capture_exclusion.h"

namespace lancue::ui {

// X11 and Wayland have no way for a client to hide its own window from
// screenshots.
CaptureExclusion excludeWindowFromCapture(std::uintptr_t) {
    return CaptureExclusion::NotSupported;
}

} // namespace lancue::ui
