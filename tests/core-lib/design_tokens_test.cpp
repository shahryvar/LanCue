#include <catch2/catch_test_macros.hpp>

#include "corelib/ui/design_tokens.h"
#include "corelib/ui/layout_color_palette.h"

using namespace lancue::ui::tokens;

namespace {

struct Pair {
    const char* name;
    Rgb fg;
    Rgb bg;
    double minimum;
};

void checkAll(const char* theme, const Colors& c) {
    // Text needs 4.5:1, non-text components (borders, fills a control is
    // recognized by) need 3:1.
    const Pair pairs[] = {
        {"text-primary on page", c.textPrimary, c.surfacePage, 4.5},
        {"text-primary on card", c.textPrimary, c.surfaceCard, 4.5},
        {"text-primary on rail", c.textPrimary, c.surfaceRail, 4.5},
        {"text-primary on sunken", c.textPrimary, c.surfaceSunken, 4.5},
        {"text-secondary on page", c.textSecondary, c.surfacePage, 4.5},
        {"text-secondary on card", c.textSecondary, c.surfaceCard, 4.5},
        {"text-secondary on rail", c.textSecondary, c.surfaceRail, 4.5},
        {"text-secondary on sunken", c.textSecondary, c.surfaceSunken, 4.5},
        {"text-secondary on keycap", c.textSecondary, c.surfaceKeycap, 4.5},
        {"text-accent on page", c.textAccent, c.surfacePage, 4.5},
        {"text-accent on card", c.textAccent, c.surfaceCard, 4.5},
        {"text-accent on rail", c.textAccent, c.surfaceRail, 4.5},
        {"text-accent on accent-soft", c.textAccent, c.accentSoft, 4.5},
        {"text-on-action on action-primary", c.textOnAction, c.actionPrimary, 4.5},
        {"status-success on card", c.statusSuccess, c.surfaceCard, 4.5},
        {"status-warning on card", c.statusWarning, c.surfaceCard, 4.5},
        {"status-danger on card", c.statusDanger, c.surfaceCard, 4.5},
        {"status-danger on danger-soft", c.statusDanger, c.statusDangerSoft, 4.5},
        {"border-control on card", c.borderControl, c.surfaceCard, 3.0},
        {"border-control on page", c.borderControl, c.surfacePage, 3.0},
        {"border-control on field", c.borderControl, c.surfaceField, 3.0},
        {"slider-track on card", c.sliderTrack, c.surfaceCard, 3.0},
        {"accent on card", c.accent, c.surfaceCard, 3.0},
        {"accent on page", c.accent, c.surfacePage, 3.0},
        {"accent on rail", c.accent, c.surfaceRail, 3.0},
    };

    for (const auto& pair : pairs) {
        INFO(theme << ": " << pair.name);
        CHECK(contrastRatio(pair.fg, pair.bg) >= pair.minimum);
    }

    // Disabled text is drawn at kDisabledOpacity of the primary color.
    const Rgb disabledOnCard = blend(c.textPrimary, c.surfaceCard, kDisabledOpacity);
    INFO(theme << ": disabled text on card");
    CHECK(contrastRatio(disabledOnCard, c.surfaceCard) >= 3.0);
}

} // namespace

TEST_CASE("light theme colors meet their contrast minimums", "[design_tokens]") {
    checkAll("light", kLight);
}

TEST_CASE("dark theme colors meet their contrast minimums", "[design_tokens]") {
    checkAll("dark", kDark);
}

TEST_CASE("contrast ratio matches the WCAG reference values", "[design_tokens]") {
    CHECK(contrastRatio(0x000000, 0xFFFFFF) > 20.99);
    CHECK(contrastRatio(0x000000, 0xFFFFFF) < 21.01);
    CHECK(contrastRatio(0x777777, 0x777777) == 1.0);
}

TEST_CASE("blend interpolates per channel", "[design_tokens]") {
    CHECK(blend(0xFFFFFF, 0x000000, 0.5) == 0x808080);
    CHECK(blend(0x112233, 0xFFFFFF, 1.0) == 0x112233);
    CHECK(blend(0x112233, 0xFFFFFF, 0.0) == 0xFFFFFF);
}

TEST_CASE("density metrics follow the spec's table", "[design_tokens]") {
    CHECK(metricsFor(Density::Regular).railItemHeight == 56);
    CHECK(metricsFor(Density::Compact).railItemHeight == 52);
    CHECK(metricsFor(Density::Tight).railItemHeight == 48);
    CHECK(metricsFor(Density::Regular).headerHeight == 64);
}

TEST_CASE("densityForClientHeight picks the spec's density per client height", "[design_tokens]") {
    CHECK(densityForClientHeight(809) == Density::Regular);
    CHECK(densityForClientHeight(761) == Density::Regular);
    CHECK(densityForClientHeight(617) == Density::Compact);
    CHECK(densityForClientHeight(511) == Density::Tight);
    CHECK(densityForClientHeight(401) == Density::Tight);
}

TEST_CASE("toast and cursor label stay readable", "[tokens][contrast]") {
    using namespace lancue::ui;

    // White badge letters on every layout color and both default accents.
    for (int i = kLayoutColorSwatchMin; i <= kLayoutColorSwatchMax; ++i) {
        const auto rgb = static_cast<tokens::Rgb>(layoutColorSwatchHex(i).mid(1).toUInt(nullptr, 16));
        CHECK(tokens::contrastRatio(0xFFFFFF, rgb) >= 4.5);
    }

    // Title text at the lowest allowed opacity, over the worst desktop colors.
    for (const tokens::TransientColors& c : {tokens::kTransientLight, tokens::kTransientDark}) {
        CHECK(tokens::contrastRatio(0xFFFFFF, c.defaultAccent) >= 4.5);
        for (const tokens::Rgb desktop : {tokens::Rgb{0x000000}, tokens::Rgb{0xFFFFFF}}) {
            CHECK(tokens::contrastRatio(c.text, tokens::blend(c.cardBackground, desktop, 0.65)) >= 4.5);
        }
    }
}
