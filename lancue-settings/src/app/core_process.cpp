#include "app/core_process.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

namespace lancue::settings_ui {

namespace {

QString siblingExecutable(const QString& name) {
#ifdef Q_OS_WIN
    return QCoreApplication::applicationDirPath() + QLatin1Char('/') + name + QStringLiteral(".exe");
#else
    return QCoreApplication::applicationDirPath() + QLatin1Char('/') + name;
#endif
}

} // namespace

QString coreExecutablePath() {
    return siblingExecutable(QStringLiteral("lancue-core"));
}

QString cliExecutablePath() {
    return siblingExecutable(QStringLiteral("lancue-cli"));
}

bool startCoreProcess() {
    const QString path = coreExecutablePath();
    if (!QFile::exists(path)) {
        return false;
    }
    // Start it in its own folder, the way a shortcut would.
    return QProcess::startDetached(path, {}, QFileInfo(path).absolutePath());
}

} // namespace lancue::settings_ui
