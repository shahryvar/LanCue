#include "corelib/platform/autostart.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

namespace lancue::platform {

namespace {

QString desktopFilePath() {
    // XDG autostart: ~/.config/autostart/<name>.desktop
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
           QStringLiteral("/autostart/lancue.desktop");
}

} // namespace

bool isAutostartEnabled() {
    return QFile::exists(desktopFilePath());
}

bool setAutostartEnabled(bool enabled, const QString& executablePath) {
    const QString path = desktopFilePath();
    if (!enabled) {
        return !QFile::exists(path) || QFile::remove(path);
    }
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }
    // Exec values are quoted when they hold spaces; `"` and `\` are escaped.
    QString quoted = executablePath;
    quoted.replace(QLatin1Char('\\'), QStringLiteral("\\\\")).replace(QLatin1Char('"'), QStringLiteral("\\\""));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    file.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=LanCue\nExec=\"%1\"\nTerminal=false\n"
                              "X-GNOME-Autostart-enabled=true\n")
                   .arg(quoted)
                   .toUtf8());
    return file.commit();
}

} // namespace lancue::platform
