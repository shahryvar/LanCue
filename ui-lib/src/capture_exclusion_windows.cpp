#include "lancueui/capture_exclusion.h"

#include <windows.h>

// Windows 10 2004 and newer; older headers don't define it.
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

namespace lancue::ui {

CaptureExclusion excludeWindowFromCapture(std::uintptr_t nativeWindowId) {
    if (!nativeWindowId) {
        return CaptureExclusion::Failed;
    }
    // The Win32 call instead of getenv(): MSVC marks getenv as unsafe.
    if (GetEnvironmentVariableW(L"LANCUE_ALLOW_CAPTURE", nullptr, 0) != 0) {
        return CaptureExclusion::Disabled;
    }
    const HWND hwnd = reinterpret_cast<HWND>(nativeWindowId);
    return SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE) ? CaptureExclusion::Applied : CaptureExclusion::Failed;
}

} // namespace lancue::ui
