#include "corelib/platform/installed_layouts.h"

#include <vector>

#include <windows.h>

namespace lancue::platform {

QStringList installedKeyboardLayouts() {
    QStringList ids;
    const int count = GetKeyboardLayoutList(0, nullptr);
    if (count <= 0) {
        return ids;
    }
    std::vector<HKL> layouts(static_cast<std::size_t>(count));
    const int got = GetKeyboardLayoutList(count, layouts.data());
    for (int i = 0; i < got; ++i) {
        // Same id the watcher builds: locale name of the layout's language, lowercased.
        const LANGID langid = LOWORD(reinterpret_cast<UINT_PTR>(layouts[static_cast<std::size_t>(i)]));
        wchar_t buffer[LOCALE_NAME_MAX_LENGTH] = {};
        if (LCIDToLocaleName(MAKELCID(langid, SORT_DEFAULT), buffer, LOCALE_NAME_MAX_LENGTH, 0) <= 0) {
            continue;
        }
        const QString id = QString::fromWCharArray(buffer).toLower();
        if (!ids.contains(id)) {
            ids.append(id);
        }
    }
    return ids;
}

} // namespace lancue::platform
