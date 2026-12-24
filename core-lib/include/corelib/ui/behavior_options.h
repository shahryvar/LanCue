#pragma once

#include <QString>

namespace lancue::ui {

// What the settings window's close button does. "tray": only the window goes
// away and LanCue keeps running in the tray. "quit": LanCue ends completely
// (the daemon is asked to shut down too).
enum class CloseAction {
    Tray,
    Quit,
};

QString toCode(CloseAction action);
// Unknown or empty text gives `fallback`.
CloseAction closeActionFromCode(const QString& code, CloseAction fallback = CloseAction::Tray);

// How often the update service looks for a new version on its own.
enum class UpdateCheckInterval {
    Never,
    Daily,
    Weekly,
    Monthly,
};

QString toCode(UpdateCheckInterval interval);
UpdateCheckInterval updateIntervalFromCode(const QString& code, UpdateCheckInterval fallback = UpdateCheckInterval::Weekly);

// Seconds between two automatic checks; 0 for Never.
qint64 updateIntervalSeconds(UpdateCheckInterval interval);

} // namespace lancue::ui
