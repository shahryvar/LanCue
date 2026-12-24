#pragma once

#include <QStringList>

namespace lancue::platform {

// Keyboard layouts installed on this machine, as the same normalized ids
// IKeyboardLayoutWatcher reports (e.g. "en-us", "fa-ir"), without repeats.
// Windows only for now: the Linux and macOS layout watchers are still stubs,
// so those builds return an empty list ("can't tell").
QStringList installedKeyboardLayouts();

} // namespace lancue::platform
