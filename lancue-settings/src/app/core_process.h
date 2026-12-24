#pragma once

#include <QString>

namespace lancue::settings_ui {

// Where lancue-core is expected: next to this executable.
QString coreExecutablePath();
// Where lancue-cli is expected: next to this executable.
QString cliExecutablePath();

// Starts lancue-core detached (it keeps running after this window closes).
// False when the executable isn't there or couldn't be started.
bool startCoreProcess();

} // namespace lancue::settings_ui
