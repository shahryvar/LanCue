#pragma once

#include <cstdint>

namespace lancue::ui::tokens {

// 0xRRGGBB. Plain integers instead of QColor so this header (and the
// contrast test built on it) stays QtGui-free, like the rest of core-lib/ui.
using Rgb = std::uint32_t;

// One complete color set. Every window resolves its colors from one of
// these, never from a literal, so light/dark and later themes stay a single
// source of truth.
struct Colors {
    Rgb surfacePage;
    Rgb surfaceRail;
    Rgb surfaceCard;
    Rgb surfaceSunken;
    Rgb surfaceField;
    Rgb surfaceKeycap;

    Rgb textPrimary;
    Rgb textSecondary;
    Rgb textAccent;
    Rgb textOnAction;

    Rgb borderSubtle;
    Rgb borderControl;

    Rgb accent;
    Rgb accentSoft;
    Rgb actionPrimary;

    Rgb statusSuccess;
    Rgb statusWarning;
    Rgb statusDanger;
    Rgb statusDangerSoft;

    // The unfilled part of a slider. The spec's #C7CED8 / #3A4A68 were 1.6:1 /
    // 1.9:1 on the card, under the 3:1 non-text minimum; it now reuses the
    // border-control color, which passes in both themes.
    Rgb sliderTrack;
};

inline constexpr Colors kLight{
    0xF8F9FB, 0xEEF1F5, 0xFFFFFF, 0xE4E8EE, 0xFFFFFF, 0xF3F4F6, //
    0x111827, 0x5B6472, 0x1D4ED8, 0xFFFFFF,                     //
    0xE5E7EB, 0x7C8697,                                         //
    0x2563EB, 0xE3ECFD, 0x2563EB,                               //
    0x047857, 0xB45309, 0xB91C1C, 0xFDECEC, //
    0x7C8697,
};

inline constexpr Colors kDark{
    0x0B1220, 0x0F172A, 0x131C31, 0x1A2540, 0x0F172A, 0x1B2640, //
    0xE5E7EB, 0x9AA6B8, 0x60A5FA, 0xFFFFFF,                     //
    0x243049, 0x66758F,                                         //
    0x3B82F6, 0x1B2B4D, 0x2563EB,                               //
    0x34D399, 0xFBBF24, 0xF87171, 0x3A1A1E, //
    0x66758F,
};

// The toast and the cursor label float over other apps' content, so they have
// their own small color set. Opacities are separate because Rgb has no alpha.
struct TransientColors {
    Rgb cardBackground;
    Rgb cardBorder;
    double cardBorderOpacity;
    Rgb text;
    double secondaryTextOpacity;
    double closeGlyphOpacity;
    Rgb closeHover;
    double closeHoverOpacity;
    // Used when a layout has no color of its own.
    Rgb defaultAccent;
};

inline constexpr TransientColors kTransientLight{0xF5F7FA, 0xE5E7EB, 1.0,  0x111827, 0.62,
                                                 0.45,     0x000000, 0.07, 0x2563EB};
inline constexpr TransientColors kTransientDark{0x0F172A, 0xFFFFFF, 0.08, 0xE5E7EB, 0.68,
                                                0.55,     0xFFFFFF, 0.086, 0x047857};

// Disabled controls draw at this opacity (text at 55% is about 3:1 or
// better on the card in both themes; 40% was measured at 2.53).
inline constexpr double kDisabledOpacity = 0.55;

// 4/8 grid. 2px is allowed only inside a control.
inline constexpr int kSpace1 = 4;
inline constexpr int kSpace2 = 8;
inline constexpr int kSpace3 = 12;
inline constexpr int kSpace4 = 16;
inline constexpr int kSpace5 = 20;
inline constexpr int kSpace6 = 24;

inline constexpr int kRadiusSm = 6;
inline constexpr int kRadiusMd = 8;
inline constexpr int kRadiusLg = 12;
inline constexpr int kRadiusPill = 999;

// Motion durations in milliseconds. Reduce Motion forces all of them to 0.
inline constexpr int kMotionInstant = 0;
inline constexpr int kMotionFast = 100;
inline constexpr int kMotionBase = 150;
inline constexpr int kMotionSlow = 250;

// Line heights come from Persian, the taller script, so a page doesn't
// change height when the language changes.
struct TextStyle {
    int pixelSize;
    int lineHeight;
};

inline constexpr TextStyle kCaption{12, 18};
inline constexpr TextStyle kValue{13, 20};
inline constexpr TextStyle kBody{14, 22};
inline constexpr TextStyle kTitle{16, 26};
inline constexpr TextStyle kHeading{20, 32};

// Everything on the screen is drawn at one of three densities; only spacing
// changes between them, never text size.
enum class Density {
    Regular,
    Compact,
    Tight,
};

struct DensityMetrics {
    int headerHeight;
    int railItemHeight;
    int railItemSpacing;
    int pagePaddingH;
    int pagePaddingV;
    int blockSpacing;
};

inline constexpr DensityMetrics kRegular{64, 56, 4, 24, 20, 16};
inline constexpr DensityMetrics kCompact{52, 52, 2, 20, 12, 12};
inline constexpr DensityMetrics kTightMetrics{48, 48, 2, 16, 8, 8};

constexpr const DensityMetrics& metricsFor(Density density) {
    return density == Density::Regular ? kRegular : (density == Density::Compact ? kCompact : kTightMetrics);
}

// Window-level density from the page viewport's client height. Thresholds
// come from the design spec's measurements: Regular fits the Overview at
// client 761 and up, Compact at 617, Tight below that. Replaced by the
// per-page rule ("roomiest density that fits without scrolling") once the
// pages exist to measure.
Density densityForClientHeight(int clientHeight);

// WCAG relative luminance and contrast ratio, used by the contrast test and
// available to any code that needs to check a pair at runtime.
double relativeLuminance(Rgb color);
double contrastRatio(Rgb a, Rgb b);

// `foreground` drawn at `opacity` over `background`.
Rgb blend(Rgb foreground, Rgb background, double opacity);

} // namespace lancue::ui::tokens
