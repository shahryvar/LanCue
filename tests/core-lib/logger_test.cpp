#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include "corelib/logging/logger.h"

using namespace lancue;

TEST_CASE("the log rotates at the size limit and keeps at most three files", "[logger]") {
    QStandardPaths::setTestModeEnabled(true);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
    QDir(dir).removeRecursively();

    Logger::init(QStringLiteral("rotation-test"));
    Logger::setMaxFileBytes(300);
    for (int i = 0; i < 60; ++i) {
        logInfo(QStringLiteral("line number %1 with some padding text").arg(i));
    }

    const QString base = dir + QStringLiteral("/rotation-test");
    CHECK(QFile::exists(base + QStringLiteral(".log")));
    CHECK(QFile::exists(base + QStringLiteral(".1.log")));
    CHECK(QFile::exists(base + QStringLiteral(".2.log")));
    CHECK_FALSE(QFile::exists(base + QStringLiteral(".3.log")));
    // A file can overshoot the limit by at most one line.
    for (const char* name : {".log", ".1.log", ".2.log"}) {
        CHECK(QFile(base + QString::fromLatin1(name)).size() < 300 + 120);
    }

    // The newest line survives: in the live file, or in .1.log if the very
    // last line triggered a rotation.
    QString newest;
    for (const char* name : {".log", ".1.log"}) {
        QFile file(base + QString::fromLatin1(name));
        REQUIRE(file.open(QIODevice::ReadOnly));
        newest += QString::fromUtf8(file.readAll());
    }
    CHECK(newest.contains(QStringLiteral("line number 59")));

    Logger::setMaxFileBytes(Logger::kDefaultMaxFileBytes);
    QDir(dir).removeRecursively();
}

TEST_CASE("a full log left by an earlier run is rotated at start", "[logger]") {
    QStandardPaths::setTestModeEnabled(true);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);

    QFile old(dir + QStringLiteral("/leftover.log"));
    REQUIRE(old.open(QIODevice::WriteOnly));
    old.write(QByteArray(500, 'x'));
    old.close();

    Logger::setMaxFileBytes(300);
    Logger::init(QStringLiteral("leftover"));
    CHECK(QFile::exists(dir + QStringLiteral("/leftover.1.log")));
    CHECK(QFile(dir + QStringLiteral("/leftover.log")).size() == 0);

    Logger::setMaxFileBytes(Logger::kDefaultMaxFileBytes);
    QDir(dir).removeRecursively();
}
