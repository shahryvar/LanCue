#include <catch2/catch_test_macros.hpp>

#include "corelib/ui/window_placement.h"

using lancue::ui::clampIntoArea;
using lancue::ui::detectTaskbarEdge;
using lancue::ui::placeNearTaskbar;
using lancue::ui::ScreenEdge;
using lancue::ui::settingsWindowSizeFor;

namespace {

constexpr int kTaskbar = 40;

// 1920x1080 at 100%, taskbar on each edge, in DIP.
const QRect kScreen(0, 0, 1920, 1080);
const QRect kBottomBar(0, 0, 1920, 1080 - kTaskbar);
const QRect kTopBar(0, kTaskbar, 1920, 1080 - kTaskbar);
const QRect kLeftBar(kTaskbar, 0, 1920 - kTaskbar, 1080);
const QRect kRightBar(0, 0, 1920 - kTaskbar, 1080);

} // namespace

TEST_CASE("settingsWindowSizeFor matches the design spec's display table", "[window_placement]") {
    struct Row {
        int screenW;
        int screenH;
        int expectedW;
        int expectedH;
    };
    // Screen sizes are physical size / scale, taskbar assumed 40 DIP tall.
    const Row rows[] = {
        {1920, 1080, 605, 840}, // 1920x1080 @100%
        {1536, 864, 570, 792},  // 1920x1080 @125%
        {1280, 720, 520, 648},  // 1920x1080 @150%
        {1093, 614, 520, 542},  // 1366x768 @125%
        {960, 540, 520, 468},   // 1920x1080 @200%
        {911, 512, 520, 440},   // 1366x768 @150%
        {853, 480, 520, 432},   // 1280x720 @150%
    };

    for (const auto& row : rows) {
        const QRect available(0, 0, row.screenW, row.screenH - kTaskbar);
        const QSize size = settingsWindowSizeFor(available);
        INFO("screen " << row.screenW << "x" << row.screenH);
        CHECK(size.width() == row.expectedW);
        CHECK(size.height() == row.expectedH);
    }
}

TEST_CASE("the window never exceeds a tiny available area", "[window_placement]") {
    const QRect tiny(0, 0, 400, 300);
    const QSize size = settingsWindowSizeFor(tiny);
    CHECK(size.width() <= tiny.width() - 8);
    CHECK(size.height() <= tiny.height() - 8);

}

TEST_CASE("detectTaskbarEdge reads the reserved strip on each side", "[window_placement]") {
    CHECK(detectTaskbarEdge(kScreen, kBottomBar, std::nullopt) == ScreenEdge::Bottom);
    CHECK(detectTaskbarEdge(kScreen, kTopBar, std::nullopt) == ScreenEdge::Top);
    CHECK(detectTaskbarEdge(kScreen, kLeftBar, std::nullopt) == ScreenEdge::Left);
    CHECK(detectTaskbarEdge(kScreen, kRightBar, std::nullopt) == ScreenEdge::Right);
}

TEST_CASE("a reserved strip wins over the anchor", "[window_placement]") {
    // Taskbar on top, but the click landed near the bottom of the screen
    // (e.g. the window was opened by a hotkey with the cursor elsewhere).
    CHECK(detectTaskbarEdge(kScreen, kTopBar, QPoint(960, 1070)) == ScreenEdge::Top);
}

TEST_CASE("with no reserved strip the nearest edge to the anchor is used", "[window_placement]") {
    // Auto-hide taskbar: available == screen.
    CHECK(detectTaskbarEdge(kScreen, kScreen, QPoint(1800, 1060)) == ScreenEdge::Bottom);
    CHECK(detectTaskbarEdge(kScreen, kScreen, QPoint(1800, 15)) == ScreenEdge::Top);
    CHECK(detectTaskbarEdge(kScreen, kScreen, QPoint(10, 500)) == ScreenEdge::Left);
    CHECK(detectTaskbarEdge(kScreen, kScreen, QPoint(1915, 900)) == ScreenEdge::Right);
}

TEST_CASE("no strip and no anchor gives no edge", "[window_placement]") {
    CHECK(detectTaskbarEdge(kScreen, kScreen, std::nullopt) == ScreenEdge::None);
}

TEST_CASE("two reserved strips: the one nearest the anchor wins, else the larger", "[window_placement]") {
    // macOS-like: 37px menu bar on top, 70px Dock at the bottom.
    const QRect available(0, 37, 1920, 1080 - 37 - 70);
    CHECK(detectTaskbarEdge(kScreen, available, QPoint(1800, 12)) == ScreenEdge::Top);
    CHECK(detectTaskbarEdge(kScreen, available, QPoint(900, 1070)) == ScreenEdge::Bottom);
    CHECK(detectTaskbarEdge(kScreen, available, std::nullopt) == ScreenEdge::Bottom);
}

TEST_CASE("an auto-hide taskbar that reserves a 2px strip is still found", "[window_placement]") {
    const QRect available(0, 2, 1920, 1078);
    CHECK(detectTaskbarEdge(kScreen, available, std::nullopt) == ScreenEdge::Top);
}

TEST_CASE("bottom taskbar: window sits above it, centered on the anchor", "[window_placement]") {
    const QSize size(605, 840);
    const QPoint p = placeNearTaskbar(kScreen, kBottomBar, size, QPoint(1000, 1050));
    CHECK(p.y() == kBottomBar.height() - size.height() - 16);
    CHECK(p.x() == 1000 - size.width() / 2);
}

TEST_CASE("top taskbar: window opens below it, on the top side", "[window_placement]") {
    // The user's own setup: taskbar at the top of the screen.
    const QSize size(605, 840);
    const QPoint p = placeNearTaskbar(kScreen, kTopBar, size, QPoint(1000, 20));
    CHECK(p.y() == kTopBar.y() + 16);
    CHECK(p.x() == 1000 - size.width() / 2);
}

TEST_CASE("left taskbar: window opens beside it", "[window_placement]") {
    const QSize size(605, 840);
    const QPoint p = placeNearTaskbar(kScreen, kLeftBar, size, QPoint(20, 600));
    CHECK(p.x() == kLeftBar.x() + 16);
    CHECK(p.y() == 600 - size.height() / 2);
}

TEST_CASE("right taskbar: window opens beside it", "[window_placement]") {
    const QSize size(605, 840);
    const QPoint p = placeNearTaskbar(kScreen, kRightBar, size, QPoint(1900, 600));
    CHECK(p.x() == kRightBar.x() + kRightBar.width() - size.width() - 16);
    CHECK(p.y() == 600 - size.height() / 2);
}

TEST_CASE("an anchor near the corner is clamped inside the available area", "[window_placement]") {
    const QSize size(605, 840);
    const QPoint p = placeNearTaskbar(kScreen, kTopBar, size, QPoint(1915, 10));
    CHECK(p.x() == kTopBar.width() - size.width() - 16);
    CHECK(p.x() + size.width() <= kTopBar.x() + kTopBar.width());
}

TEST_CASE("without an anchor the window is right-aligned on a horizontal bar", "[window_placement]") {
    const QSize size(605, 840);
    const QPoint top = placeNearTaskbar(kScreen, kTopBar, size, std::nullopt);
    CHECK(top.x() == kTopBar.width() - size.width() - 16);
    CHECK(top.y() == kTopBar.y() + 16);

    const QPoint bottom = placeNearTaskbar(kScreen, kBottomBar, size, std::nullopt);
    CHECK(bottom.x() == kBottomBar.width() - size.width() - 16);
    CHECK(bottom.y() == kBottomBar.height() - size.height() - 16);
}

TEST_CASE("without a strip or anchor the window is centered", "[window_placement]") {
    const QSize size(600, 800);
    const QPoint p = placeNearTaskbar(kScreen, kScreen, size, std::nullopt);
    CHECK(p == QPoint((1920 - 600) / 2, (1080 - 800) / 2));
}

TEST_CASE("placement honors a screen that doesn't start at the origin", "[window_placement]") {
    // Second monitor to the right of the first, taskbar on its top.
    const QRect screen(1920, 0, 1280, 1024);
    const QRect available(1920, 40, 1280, 984);
    const QSize size(520, 648);
    const QPoint p = placeNearTaskbar(screen, available, size, QPoint(3000, 20));
    CHECK(p.y() == 40 + 16);
    CHECK(p.x() >= 1920);
    CHECK(p.x() + size.width() <= 1920 + 1280);
}

TEST_CASE("a window larger than the available area is pinned to its top-left", "[window_placement]") {
    const QRect screen(0, 0, 500, 400);
    const QRect available(0, 40, 500, 360);
    const QSize size(520, 440);
    const QPoint p = placeNearTaskbar(screen, available, size, QPoint(450, 10));
    CHECK(p.x() == 0);
    CHECK(p.y() == 40);
}

TEST_CASE("clampIntoArea keeps a window that already fits where it is", "[window_placement]") {
    const QRect area(0, 40, 1920, 1040);
    CHECK(clampIntoArea(area, QSize(600, 800), QPoint(300, 100)) == QPoint(300, 100));
}

TEST_CASE("clampIntoArea pulls a window back inside on each side", "[window_placement]") {
    const QRect area(1920, 40, 1280, 984);
    const QSize size(520, 648);
    CHECK(clampIntoArea(area, size, QPoint(1800, 100)) == QPoint(1920, 100));
    CHECK(clampIntoArea(area, size, QPoint(3000, 100)) == QPoint(1920 + 1280 - 520, 100));
    CHECK(clampIntoArea(area, size, QPoint(2000, 0)) == QPoint(2000, 40));
    CHECK(clampIntoArea(area, size, QPoint(2000, 900)) == QPoint(2000, 40 + 984 - 648));
}

TEST_CASE("clampIntoArea pins an oversized window to the top-left", "[window_placement]") {
    const QRect area(0, 40, 500, 360);
    CHECK(clampIntoArea(area, QSize(520, 440), QPoint(100, 100)) == QPoint(0, 40));
}
