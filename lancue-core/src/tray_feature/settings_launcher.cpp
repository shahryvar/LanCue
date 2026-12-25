#include "tray_feature/settings_launcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocalSocket>
#include <QProcess>
#include <QStringList>

#include "corelib/ipc/socket_name.h"
#include "corelib/logging/logger.h"

namespace lancue {

QString resolveSettingsExecutable() {
#ifdef _WIN32
    const QString name = QStringLiteral("lancue-settings.exe");
#else
    const QString name = QStringLiteral("lancue-settings");
#endif

    const QString beside = QDir(QCoreApplication::applicationDirPath()).filePath(name);
    if (QFileInfo::exists(beside)) {
        return beside;
    }

#ifdef LANCUE_DEV_SETTINGS_EXECUTABLE
    const QString devPath = QStringLiteral(LANCUE_DEV_SETTINGS_EXECUTABLE);
    if (QFileInfo::exists(devPath)) {
        return devPath;
    }
#endif

    return QString();
}

void requestSettingsQuit() {
    QLocalSocket socket;
    socket.connectToServer(QString::fromUtf8(ipc::kSettingsActivationName));
    if (!socket.waitForConnected(500)) {
        return;
    }
    socket.write(QByteArray(ipc::kSettingsQuitCommand) + '\n');
    socket.waitForBytesWritten(500);
    socket.disconnectFromServer();
}

bool launchSettings(const std::optional<QPoint>& anchor) {
    const QString program = resolveSettingsExecutable();
    if (program.isEmpty()) {
        logError(QStringLiteral("launchSettings: lancue-settings executable not found next to lancue-core."));
        return false;
    }

    QStringList arguments;
    if (anchor) {
        arguments << QStringLiteral("--anchor") << QStringLiteral("%1,%2").arg(anchor->x()).arg(anchor->y());
    }

    if (!QProcess::startDetached(program, arguments)) {
        logError(QStringLiteral("launchSettings: failed to start '%1'.").arg(program));
        return false;
    }
    return true;
}

} // namespace lancue
