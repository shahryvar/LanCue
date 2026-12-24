#include "corelib/platform/installed_layouts.h"

namespace lancue::platform {

// The Linux/macOS layout watchers aren't implemented yet, so there is no
// trustworthy way to list layouts there either.
QStringList installedKeyboardLayouts() {
    return {};
}

} // namespace lancue::platform
