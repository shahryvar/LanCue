#include "lancueui/capture_exclusion.h"

#include <cstdlib>

#include <objc/message.h>
#include <objc/runtime.h>

namespace lancue::ui {

CaptureExclusion excludeWindowFromCapture(std::uintptr_t nativeWindowId) {
    if (!nativeWindowId) {
        return CaptureExclusion::Failed;
    }
    if (std::getenv("LANCUE_ALLOW_CAPTURE") != nullptr) {
        return CaptureExclusion::Disabled;
    }
    // Qt's winId() on macOS is the NSView; its NSWindow gets sharingType
    // NSWindowSharingNone (0). Plain Objective-C runtime calls, so this stays
    // a .cpp file.
    void* send = reinterpret_cast<void*>(&objc_msgSend);
    using GetWindow = id (*)(id, SEL);
    using SetSharing = void (*)(id, SEL, unsigned long);
    const id view = reinterpret_cast<id>(nativeWindowId);
    const id window = reinterpret_cast<GetWindow>(send)(view, sel_registerName("window"));
    if (!window) {
        return CaptureExclusion::Failed;
    }
    reinterpret_cast<SetSharing>(send)(window, sel_registerName("setSharingType:"), 0UL);
    return CaptureExclusion::Applied;
}

} // namespace lancue::ui
