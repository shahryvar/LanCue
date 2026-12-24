#include "corelib/ui/design_tokens.h"

#include <algorithm>
#include <cmath>

namespace lancue::ui::tokens {

namespace {

double channel(Rgb color, int shift) {
    const double c = static_cast<double>((color >> shift) & 0xFF) / 255.0;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

Rgb mixChannel(Rgb fg, Rgb bg, double opacity, int shift) {
    const double f = static_cast<double>((fg >> shift) & 0xFF);
    const double b = static_cast<double>((bg >> shift) & 0xFF);
    return static_cast<Rgb>(std::lround(f * opacity + b * (1.0 - opacity))) & 0xFF;
}

} // namespace

Density densityForClientHeight(int clientHeight) {
    if (clientHeight >= 700) {
        return Density::Regular;
    }
    if (clientHeight >= 560) {
        return Density::Compact;
    }
    return Density::Tight;
}

double relativeLuminance(Rgb color) {
    return 0.2126 * channel(color, 16) + 0.7152 * channel(color, 8) + 0.0722 * channel(color, 0);
}

double contrastRatio(Rgb a, Rgb b) {
    const double la = relativeLuminance(a);
    const double lb = relativeLuminance(b);
    const double hi = std::max(la, lb);
    const double lo = std::min(la, lb);
    return (hi + 0.05) / (lo + 0.05);
}

Rgb blend(Rgb foreground, Rgb background, double opacity) {
    return (mixChannel(foreground, background, opacity, 16) << 16) | (mixChannel(foreground, background, opacity, 8) << 8) |
           mixChannel(foreground, background, opacity, 0);
}

} // namespace lancue::ui::tokens
