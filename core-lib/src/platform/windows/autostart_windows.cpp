#include "corelib/platform/autostart.h"

#include <QDir>
#include <QSettings>

namespace lancue::platform {

namespace {

// The per-user Run key: programs listed here start when this user signs in.
// QSettings::NativeFormat on a registry path is Qt's own, documented way to
// reach it.
const QString kRunKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString kValueName = QStringLiteral("LanCue");

} // namespace

bool isAutostartEnabled() {
    const QSettings run(kRunKey, QSettings::NativeFormat);
    return run.contains(kValueName);
}

bool setAutostartEnabled(bool enabled, const QString& executablePath) {
    QSettings run(kRunKey, QSettings::NativeFormat);
    if (enabled) {
        // Quoted: the install folder may contain spaces.
        run.setValue(kValueName, QStringLiteral("\"%1\"").arg(QDir::toNativeSeparators(executablePath)));
    } else {
        run.remove(kValueName);
    }
    run.sync();
    return run.status() == QSettings::NoError && run.contains(kValueName) == enabled;
}

} // namespace lancue::platform
