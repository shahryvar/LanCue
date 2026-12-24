#pragma once

#include <QString>

namespace lancue::platform {

// "Start LanCue when I sign in", in the way each OS expects: the current
// user's Run registry key (Windows), a LaunchAgent plist (macOS), an XDG
// autostart .desktop file (Linux). Nothing here needs administrator rights.

// True when LanCue is registered to start at sign-in for this user.
bool isAutostartEnabled();

// Registers `executablePath` (the lancue-core executable) or removes the
// registration. Returns false when the OS refused or the file couldn't be
// written; the previous state is then unchanged.
bool setAutostartEnabled(bool enabled, const QString& executablePath);

} // namespace lancue::platform
