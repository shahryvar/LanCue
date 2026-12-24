#include "corelib/logging/logger.h"

#include <cstdio>
#include <mutex>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace lancue {

namespace {
// Lines can arrive from several threads (the OS hooks run on their own), and
// rotation closes and reopens the file, so everything below holds this lock.
std::mutex g_mutex;
QFile* g_logFile = nullptr;
QString g_logPath;
qint64 g_bytesInFile = 0;
qint64 g_maxFileBytes = Logger::kDefaultMaxFileBytes;

QString backupPath(int number) {
    // <dir>/name.log -> <dir>/name.1.log
    return g_logPath.left(g_logPath.size() - 4) + QLatin1Char('.') + QString::number(number) + QStringLiteral(".log");
}

bool openLogFile() {
    g_logFile = new QFile(g_logPath);
    if (!g_logFile->open(QIODevice::Append | QIODevice::Text)) {
        // Nothing else to fall back to here — writeLine() already checks
        // isOpen() before writing, so a failed open just means log lines
        // silently only go to stderr (debug builds) instead of a file.
        delete g_logFile;
        g_logFile = nullptr;
        return false;
    }
    g_bytesInFile = g_logFile->size();
    return true;
}

void rotateLocked() {
    delete g_logFile;
    g_logFile = nullptr;
    // Windows won't rename onto an existing file, so clear the way first.
    QFile::remove(backupPath(2));
    QFile::rename(backupPath(1), backupPath(2));
    QFile::rename(g_logPath, backupPath(1));
    openLogFile();
}

void writeLine(const QString& level, const QString& message) {
    const QString line = QStringLiteral("[%1] %2 %3")
                              .arg(QDateTime::currentDateTime().toString(Qt::ISODate), level, message);

    {
        const std::lock_guard<std::mutex> lock(g_mutex);
        if (g_logFile && g_logFile->isOpen()) {
            const QByteArray bytes = line.toUtf8() + '\n';
            g_logFile->write(bytes);
            g_logFile->flush();
            g_bytesInFile += bytes.size();
            if (g_bytesInFile >= g_maxFileBytes) {
                rotateLocked();
            }
        }
    }
#ifndef NDEBUG
    // Debug builds keep stderr output too, since a developer running
    // lancue-core directly from a terminal during development shouldn't
    // have to go find the log file for every message.
    std::fprintf(stderr, "%s\n", qUtf8Printable(line));
#endif
}
} // namespace

namespace Logger {

void init(const QString& componentName) {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
    QDir().mkpath(dir);

    const std::lock_guard<std::mutex> lock(g_mutex);
    delete g_logFile;
    g_logFile = nullptr;
    g_logPath = dir + QLatin1Char('/') + componentName + QStringLiteral(".log");
    if (openLogFile() && g_bytesInFile >= g_maxFileBytes) {
        // A file left over from an earlier run that was already full.
        rotateLocked();
    }
}

void setMaxFileBytes(qint64 bytes) {
    const std::lock_guard<std::mutex> lock(g_mutex);
    g_maxFileBytes = bytes;
}

} // namespace Logger

void logInfo(const QString& message) { writeLine(QStringLiteral("INFO "), message); }
void logWarning(const QString& message) { writeLine(QStringLiteral("WARN "), message); }
void logError(const QString& message) { writeLine(QStringLiteral("ERROR"), message); }

} // namespace lancue
