#include "corelib/ui/window_placement.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace lancue::ui {

namespace {

constexpr int kMargin = 16;
constexpr int kMinHeight = 440;
constexpr int kMaxHeight = 840;
constexpr int kMinPreferredWidth = 520;
constexpr int kMaxPreferredWidth = 620;
constexpr int kScreenSlack = 8;
constexpr double kWidthToHeightRatio = 0.72;

struct EdgeInset {
    ScreenEdge edge;
    int size;
};

// Rect edges as exclusive coordinates, so a 1920x1080 screen's right edge is
// 1920 and not QRect::right()'s 1919.
int rightOf(const QRect& r) {
    return r.x() + r.width();
}
int bottomOf(const QRect& r) {
    return r.y() + r.height();
}

int distanceToEdge(const QRect& screen, ScreenEdge edge, const QPoint& p) {
    switch (edge) {
        case ScreenEdge::Top:
            return std::abs(p.y() - screen.y());
        case ScreenEdge::Bottom:
            return std::abs(bottomOf(screen) - p.y());
        case ScreenEdge::Left:
            return std::abs(p.x() - screen.x());
        case ScreenEdge::Right:
            return std::abs(rightOf(screen) - p.x());
        case ScreenEdge::None:
            break;
    }
    return 0;
}

ScreenEdge nearestEdge(const QRect& screen, const std::vector<ScreenEdge>& candidates, const QPoint& p) {
    ScreenEdge best = candidates.front();
    int bestDistance = distanceToEdge(screen, best, p);
    for (std::size_t i = 1; i < candidates.size(); ++i) {
        const int d = distanceToEdge(screen, candidates[i], p);
        if (d < bestDistance) {
            best = candidates[i];
            bestDistance = d;
        }
    }
    return best;
}

} // namespace

QSize settingsWindowSizeFor(const QRect& availableGeometry) {
    const int availableHeight = availableGeometry.height();
    const int availableWidth = availableGeometry.width();

    const int preferredHeight = std::max(std::min(availableHeight - 2 * kMargin, kMaxHeight), kMinHeight);
    const int height = std::min(preferredHeight, availableHeight - kScreenSlack);

    const int preferredWidth =
        std::clamp(static_cast<int>(std::lround(kWidthToHeightRatio * height)), kMinPreferredWidth, kMaxPreferredWidth);
    const int width = std::min(preferredWidth, availableWidth - kScreenSlack);

    return QSize(width, height);
}

ScreenEdge detectTaskbarEdge(const QRect& screenGeometry,
                             const QRect& availableGeometry,
                             const std::optional<QPoint>& anchor) {
    const EdgeInset insets[] = {
        {ScreenEdge::Bottom, bottomOf(screenGeometry) - bottomOf(availableGeometry)},
        {ScreenEdge::Top, availableGeometry.y() - screenGeometry.y()},
        {ScreenEdge::Right, rightOf(screenGeometry) - rightOf(availableGeometry)},
        {ScreenEdge::Left, availableGeometry.x() - screenGeometry.x()},
    };

    std::vector<ScreenEdge> reserved;
    const EdgeInset* largest = nullptr;
    for (const auto& inset : insets) {
        if (inset.size <= 0) {
            continue;
        }
        reserved.push_back(inset.edge);
        if (largest == nullptr || inset.size > largest->size) {
            largest = &inset;
        }
    }

    if (reserved.size() == 1) {
        return reserved.front();
    }
    if (reserved.size() > 1) {
        // Two bars at once (macOS menu bar plus Dock): the one nearest the
        // tray icon is the one the user is working with.
        return anchor ? nearestEdge(screenGeometry, reserved, *anchor) : largest->edge;
    }

    if (anchor) {
        return nearestEdge(
            screenGeometry, {ScreenEdge::Bottom, ScreenEdge::Top, ScreenEdge::Right, ScreenEdge::Left}, *anchor);
    }
    return ScreenEdge::None;
}

QPoint placeNearTaskbar(const QRect& screenGeometry,
                        const QRect& availableGeometry,
                        const QSize& outerSize,
                        const std::optional<QPoint>& anchor,
                        int gap) {
    const ScreenEdge edge = detectTaskbarEdge(screenGeometry, availableGeometry, anchor);

    const int left = availableGeometry.x();
    const int top = availableGeometry.y();
    const int right = rightOf(availableGeometry);
    const int bottom = bottomOf(availableGeometry);
    const int w = outerSize.width();
    const int h = outerSize.height();

    // Positions at the start of the along-edge axis a window would have if
    // it were right/bottom aligned — where the tray sits on Windows, and the
    // status area on macOS — used when there is no anchor to center on.
    const int alignedRight = right - w - gap;
    const int alignedBottom = bottom - h - gap;

    int x = 0;
    int y = 0;
    switch (edge) {
        case ScreenEdge::Bottom:
            y = alignedBottom;
            x = anchor ? anchor->x() - w / 2 : alignedRight;
            break;
        case ScreenEdge::Top:
            y = top + gap;
            x = anchor ? anchor->x() - w / 2 : alignedRight;
            break;
        case ScreenEdge::Left:
            x = left + gap;
            y = anchor ? anchor->y() - h / 2 : alignedBottom;
            break;
        case ScreenEdge::Right:
            x = alignedRight;
            y = anchor ? anchor->y() - h / 2 : alignedBottom;
            break;
        case ScreenEdge::None:
            x = left + (availableGeometry.width() - w) / 2;
            y = top + (availableGeometry.height() - h) / 2;
            break;
    }

    // Keep a margin from the screen sides the window isn't docked to, but
    // never push it off a screen too small to hold the window plus margin.
    const int minX = std::min(left + gap, std::max(left, right - w));
    const int maxX = std::max(minX, std::max(left, right - w - gap));
    const int minY = std::min(top + gap, std::max(top, bottom - h));
    const int maxY = std::max(minY, std::max(top, bottom - h - gap));

    // The docked axis keeps its exact value (already inside by construction
    // unless the window is larger than the area); only clamp what's left.
    if (edge == ScreenEdge::Bottom || edge == ScreenEdge::Top) {
        x = std::clamp(x, minX, maxX);
        y = std::clamp(y, std::max(top, std::min(top, bottom - h)), std::max(top, bottom - h));
    } else if (edge == ScreenEdge::Left || edge == ScreenEdge::Right) {
        y = std::clamp(y, minY, maxY);
        x = std::clamp(x, std::max(left, std::min(left, right - w)), std::max(left, right - w));
    } else {
        x = std::clamp(x, left, std::max(left, right - w));
        y = std::clamp(y, top, std::max(top, bottom - h));
    }

    return QPoint(x, y);
}

QPoint clampIntoArea(const QRect& availableGeometry, const QSize& outerSize, const QPoint& topLeft) {
    const int maxX = std::max(availableGeometry.x(), rightOf(availableGeometry) - outerSize.width());
    const int maxY = std::max(availableGeometry.y(), bottomOf(availableGeometry) - outerSize.height());
    return QPoint(std::clamp(topLeft.x(), availableGeometry.x(), maxX), std::clamp(topLeft.y(), availableGeometry.y(), maxY));
}

} // namespace lancue::ui
