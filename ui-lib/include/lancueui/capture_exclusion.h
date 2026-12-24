#pragma once

#include <cstdint>

namespace lancue::ui {

enum class CaptureExclusion {
    Applied,      // the OS leaves the window out of screenshots and recordings
    NotSupported, // this OS/session has no such switch (Linux)
    Failed,       // the OS refused (older Windows with a per-pixel-alpha window)
    Disabled,     // LANCUE_ALLOW_CAPTURE is set: the window stays capturable
};

// Asks the OS to leave this window out of screenshots and screen recordings,
// using the OS's own switch (Windows: SetWindowDisplayAffinity with
// WDA_EXCLUDEFROMCAPTURE; macOS: NSWindow sharingType). The window must
// already have a native handle (call from showEvent). Safe to call again.
// Setting the environment variable LANCUE_ALLOW_CAPTURE turns it off, so a
// developer can screenshot the toast and the cursor label.
CaptureExclusion excludeWindowFromCapture(std::uintptr_t nativeWindowId);

// Same call, and the first result of the process is written to the log once.
CaptureExclusion excludeWindowFromCaptureLogged(std::uintptr_t nativeWindowId, const char* windowName);

} // namespace lancue::ui
