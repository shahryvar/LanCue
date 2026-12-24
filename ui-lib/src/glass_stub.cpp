#include "lancueui/glass.h"

namespace lancue::ui {

GlassBackdrop enableWindowGlass(std::uintptr_t, bool) {
    return GlassBackdrop::None;
}

} // namespace lancue::ui
