#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QStandardPaths>

#include "corelib/platform/autostart.h"

#if defined(Q_OS_LINUX)
// Only the Linux implementation is exercised here: it writes a plain file
// under the (test-mode) config folder. The Windows (registry) and macOS
// (plist) ones need those systems.
TEST_CASE("autostart on Linux writes and removes the .desktop file", "[autostart]") {
    QStandardPaths::setTestModeEnabled(true);
    const QString exe = QStringLiteral("/opt/Lan Cue/lancue-core");
    lancue::platform::setAutostartEnabled(false, exe);
    CHECK_FALSE(lancue::platform::isAutostartEnabled());

    CHECK(lancue::platform::setAutostartEnabled(true, exe));
    CHECK(lancue::platform::isAutostartEnabled());
    QFile file(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
               QStringLiteral("/autostart/lancue.desktop"));
    REQUIRE(file.open(QIODevice::ReadOnly));
    const QString text = QString::fromUtf8(file.readAll());
    CHECK(text.contains(QStringLiteral("Exec=\"/opt/Lan Cue/lancue-core\"")));
    CHECK(text.contains(QStringLiteral("[Desktop Entry]")));

    CHECK(lancue::platform::setAutostartEnabled(false, exe));
    CHECK_FALSE(lancue::platform::isAutostartEnabled());
    // Removing something that isn't there is fine.
    CHECK(lancue::platform::setAutostartEnabled(false, exe));
}
#endif
