#include <catch2/catch_test_macros.hpp>

#include "corelib/ui/behavior_options.h"

using namespace lancue::ui;

TEST_CASE("CloseAction codes round-trip and unknown text falls back", "[ui]") {
    CHECK(closeActionFromCode(toCode(CloseAction::Quit)) == CloseAction::Quit);
    CHECK(closeActionFromCode(toCode(CloseAction::Tray)) == CloseAction::Tray);
    CHECK(closeActionFromCode(QStringLiteral("QUIT")) == CloseAction::Quit);
    CHECK(closeActionFromCode(QStringLiteral("exit")) == CloseAction::Tray);
    CHECK(closeActionFromCode(QStringLiteral(""), CloseAction::Quit) == CloseAction::Quit);
}

TEST_CASE("UpdateCheckInterval codes round-trip and map to seconds", "[ui]") {
    for (const auto interval : {UpdateCheckInterval::Never, UpdateCheckInterval::Daily, UpdateCheckInterval::Weekly,
                                UpdateCheckInterval::Monthly}) {
        CHECK(updateIntervalFromCode(toCode(interval)) == interval);
    }
    CHECK(updateIntervalFromCode(QStringLiteral("hourly")) == UpdateCheckInterval::Weekly);
    CHECK(updateIntervalSeconds(UpdateCheckInterval::Never) == 0);
    CHECK(updateIntervalSeconds(UpdateCheckInterval::Daily) == 86400);
    CHECK(updateIntervalSeconds(UpdateCheckInterval::Weekly) == 7 * 86400);
    CHECK(updateIntervalSeconds(UpdateCheckInterval::Monthly) == 30 * 86400);
}
