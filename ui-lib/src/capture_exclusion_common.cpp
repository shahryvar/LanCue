#include "lancueui/capture_exclusion.h"

#include <atomic>

#include <QString>

#include "corelib/logging/logger.h"

namespace lancue::ui {

CaptureExclusion excludeWindowFromCaptureLogged(std::uintptr_t nativeWindowId, const char* windowName) {
    const CaptureExclusion result = excludeWindowFromCapture(nativeWindowId);
    static std::atomic<bool> logged{false};
    if (!logged.exchange(true)) {
        const QString name = QString::fromLatin1(windowName);
        switch (result) {
            case CaptureExclusion::Applied:
                logInfo(QStringLiteral("Capture exclusion: %1 is hidden from screenshots.").arg(name));
                break;
            case CaptureExclusion::Disabled:
                logInfo(QStringLiteral("Capture exclusion: off (LANCUE_ALLOW_CAPTURE is set)."));
                break;
            case CaptureExclusion::NotSupported:
                logInfo(QStringLiteral("Capture exclusion: this system has no such switch; %1 can appear in screenshots.").arg(name));
                break;
            case CaptureExclusion::Failed:
                logWarning(QStringLiteral("Capture exclusion: the OS refused for %1; it can appear in screenshots.").arg(name));
                break;
        }
    }
    return result;
}

} // namespace lancue::ui
