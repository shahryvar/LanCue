#pragma once

#include <optional>

#include <QPoint>
#include <QString>

namespace lancue {

// Where lancue-settings.exe (or the platform's equivalent) lives. Packaged
// builds put it next to lancue-core; a dev build tree keeps every target in
// its own folder, so the path CMake built it at is the fallback. Empty when
// neither exists.
QString resolveSettingsExecutable();

// Starts lancue-settings as an independent process (it outlives the daemon's
// own tray menu, and the daemon outlives it). `anchor` is the global point
// the user clicked — the settings window opens near the taskbar edge closest
// to it. If a settings window is already open, the new process hands the
// anchor to it and exits, so repeated clicks never stack windows.
// Asks a running settings window to save and close. Does nothing if there is
// none.
void requestSettingsQuit();

bool launchSettings(const std::optional<QPoint>& anchor);

} // namespace lancue
