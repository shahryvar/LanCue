#include "corelib/platform/autostart.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

namespace lancue::platform {

namespace {

QString plistPath() {
    return QDir::homePath() + QStringLiteral("/Library/LaunchAgents/com.lancue.core.plist");
}

QString xmlEscaped(QString text) {
    return text.replace(QLatin1Char('&'), QStringLiteral("&amp;"))
        .replace(QLatin1Char('<'), QStringLiteral("&lt;"))
        .replace(QLatin1Char('>'), QStringLiteral("&gt;"));
}

} // namespace

bool isAutostartEnabled() {
    return QFile::exists(plistPath());
}

bool setAutostartEnabled(bool enabled, const QString& executablePath) {
    const QString path = plistPath();
    if (!enabled) {
        return !QFile::exists(path) || QFile::remove(path);
    }
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    // A LaunchAgent in ~/Library/LaunchAgents is loaded at the user's next
    // sign-in; RunAtLoad starts it then.
    file.write(QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                              "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
                              "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                              "<plist version=\"1.0\">\n<dict>\n"
                              "  <key>Label</key><string>com.lancue.core</string>\n"
                              "  <key>ProgramArguments</key><array><string>%1</string></array>\n"
                              "  <key>RunAtLoad</key><true/>\n"
                              "</dict>\n</plist>\n")
                   .arg(xmlEscaped(executablePath))
                   .toUtf8());
    return file.commit();
}

} // namespace lancue::platform
