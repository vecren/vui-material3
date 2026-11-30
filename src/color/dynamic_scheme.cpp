// Adapted from Material Color Utilities (0f07b68), Copyright 2025 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module vui.material3.color;
import :blend;
import :contrast;
import :dynamic_scheme;
import :palettes;
import :scheme;
import :spaces;
import vui;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
using enum ColorRole;

struct ContrastCurve {
    f64 low;
    f64 standard;
    f64 medium;
    f64 high;

    auto at(f64 level) const -> f64 {
        const auto interpolate = [](f64 first, f64 last, f64 fraction) {
            return (1_f64 - fraction) * first + fraction * last;
        };
        if (level <= -1_f64)
            return low;
        if (level < 0_f64)
            return interpolate(low, standard, level + 1_f64);
        if (level < 0.5_f64)
            return interpolate(standard, medium, level / 0.5_f64);
        if (level < 1_f64)
            return interpolate(medium, high, (level - 0.5_f64) / 0.5_f64);
        return high;
    }
};

constexpr ContrastCurve high_emphasis{4.5_f64, 7_f64, 11_f64, 21_f64};
constexpr ContrastCurve medium_emphasis{3_f64, 4.5_f64, 7_f64, 11_f64};
constexpr ContrastCurve accent_contrast{3_f64, 4.5_f64, 7_f64, 7_f64};
constexpr ContrastCurve container_contrast{1_f64, 1_f64, 3_f64, 4.5_f64};

auto prefers_light_foreground(f64 tone) -> bool { return tone.round() < 60_f64; }

auto foreground_tone(f64 background, f64 ratio) -> f64 {
    const auto light = lighter_unsafe(background, ratio);
    const auto dark = darker_unsafe(background, ratio);
    const auto light_ratio = ratio_of_tones(light, background);
    const auto dark_ratio = ratio_of_tones(dark, background);
    if (prefers_light_foreground(background)) {
        const bool negligible_difference =
            (light_ratio - dark_ratio).abs() < 0.1_f64 && light_ratio < ratio && dark_ratio < ratio;
        return light_ratio >= ratio || light_ratio >= dark_ratio || negligible_difference ? light : dark;
    }
    return dark_ratio >= ratio || dark_ratio >= light_ratio ? dark : light;
}

auto foreground_tone(f64 answer, f64 background, f64 other_background, f64 ratio) -> f64 {
    if (ratio_of_tones(background, answer) >= ratio && ratio_of_tones(other_background, answer) >= ratio)
        return answer;

    auto light = lighter(rstd::cmp::max(background, other_background), ratio);
    if (prefers_light_foreground(background) || prefers_light_foreground(other_background))
        return light.unwrap_or(100._f64);
    return darker(rstd::cmp::min(background, other_background), ratio).unwrap_or(light.unwrap_or(0._f64));
}

auto chroma_tone(const TonalPalette &palette, f64 tone, bool decreasing_tone) -> f64 {
    const auto hue = palette.hue();
    const auto chroma = palette.chroma();
    auto closest = Hct::from(hue, chroma, tone).chroma();
    auto peak = closest;
    while (closest < chroma) {
        tone += decreasing_tone ? -1_f64 : 1_f64;
        const auto candidate = Hct::from(hue, chroma, tone).chroma();
        if (candidate < peak || (candidate - chroma).abs() < 0.4_f64)
            break;
        if ((candidate - chroma).abs() < (closest - chroma).abs())
            closest = candidate;
        peak = rstd::cmp::max(peak, candidate);
    }
    return tone;
}

struct TonePair {
    f64 nearer;
    f64 farther;
};

auto resolve_pair(TonePair tones, bool dark, bool stay_together) -> TonePair {
    constexpr f64 delta = 10_f64;
    const auto direction = dark ? 1._f64 : -1._f64;
    if ((tones.farther - tones.nearer) * direction < delta) {
        tones.farther = rstd::cmp::min(100._f64, rstd::cmp::max(0._f64, tones.nearer + delta * direction));
        if ((tones.farther - tones.nearer) * direction < delta)
            tones.nearer = rstd::cmp::min(100._f64, rstd::cmp::max(0._f64, tones.farther - delta * direction));
    }

    const auto should_adjust_tone = [](f64 tone) { return 50_f64 <= tone && tone < 60_f64; };
    if (should_adjust_tone(tones.nearer) || (stay_together && should_adjust_tone(tones.farther))) {
        tones.nearer = dark ? 60_f64 : 49_f64;
        tones.farther = dark ? rstd::cmp::max(tones.farther, tones.nearer + delta)
                             : rstd::cmp::min(tones.farther, tones.nearer - delta);
    } else if (should_adjust_tone(tones.farther)) {
        tones.farther = dark ? 60_f64 : 49_f64;
    }
    return tones;
}

struct AccentRoles {
    ColorRole accent;
    ColorRole on_accent;
    ColorRole container;
    ColorRole on_container;
};

struct AccentTones {
    f64 accent;
    f64 on_accent;
    f64 container;
    f64 on_container;
};

struct FixedRoles {
    ColorRole fixed;
    ColorRole dim;
    ColorRole on_fixed;
    ColorRole on_fixed_variant;
};

struct FixedTones {
    f64 fixed;
    f64 dim;
    f64 on_fixed;
    f64 on_fixed_variant;
};

struct SchemeResolver {
    const Hct &seed;
    const SchemePalettes &palettes;
    SeedColorSchemeOptions options;
    DynamicSchemeColors colors{};

    auto set_color(ColorRole role, const TonalPalette &palette, f64 tone) -> void {
        colors.roles[unsigned(role)] = palette.tone(tone);
    }

    auto adjust_tone(f64 tone, f64 background, f64 ratio) const -> f64 {
        if (options.contrast_level < 0_f64 || ratio_of_tones(background, tone) < ratio)
            return foreground_tone(background, ratio);
        return tone;
    }

    auto set_foreground(ColorRole role, const TonalPalette &palette, f64 tone, f64 background, ContrastCurve contrast)
        -> void {
        set_color(role, palette, adjust_tone(tone, background, contrast.at(options.contrast_level)));
    }

    auto set_surfaces() -> f64 {
        const auto &neutral = palettes.neutral;
        const auto &variant = palettes.neutral_variant;
        const auto level = options.contrast_level;
        const auto dark = options.dark;
        const auto background = dark ? 6._f64 : 98._f64;
        const auto dim = dark ? 6._f64 : ContrastCurve{87_f64, 87_f64, 80_f64, 75_f64}.at(level);
        const auto bright = dark ? ContrastCurve{24_f64, 24_f64, 29_f64, 34_f64}.at(level) : 98._f64;
        const auto highest_surface = dark ? bright : dim;
        const auto inverse = dark ? 90._f64 : 20._f64;

        set_color(Background, neutral, background);
        set_foreground(OnBackground, neutral, dark ? 90_f64 : 10_f64, background, {3_f64, 3_f64, 4.5_f64, 7_f64});
        set_color(Surface, neutral, background);
        set_color(SurfaceDim, neutral, dim);
        set_color(SurfaceBright, neutral, bright);
        set_color(SurfaceContainerLowest, neutral,
                  dark ? ContrastCurve{4_f64, 4_f64, 2_f64, 0_f64}.at(level) : 100._f64);
        set_color(SurfaceContainerLow, neutral,
                  (dark ? ContrastCurve{10_f64, 10_f64, 11_f64, 12_f64} : ContrastCurve{96_f64, 96_f64, 96_f64, 95_f64})
                      .at(level));
        set_color(SurfaceContainer, neutral,
                  (dark ? ContrastCurve{12_f64, 12_f64, 16_f64, 20_f64} : ContrastCurve{94_f64, 94_f64, 92_f64, 90_f64})
                      .at(level));
        set_color(SurfaceContainerHigh, neutral,
                  (dark ? ContrastCurve{17_f64, 17_f64, 21_f64, 25_f64} : ContrastCurve{92_f64, 92_f64, 88_f64, 85_f64})
                      .at(level));
        set_color(SurfaceContainerHighest, neutral,
                  (dark ? ContrastCurve{22_f64, 22_f64, 26_f64, 30_f64} : ContrastCurve{90_f64, 90_f64, 84_f64, 80_f64})
                      .at(level));
        set_foreground(OnSurface, neutral, dark ? 90_f64 : 10_f64, highest_surface, high_emphasis);
        set_color(SurfaceVariant, variant, dark ? 30_f64 : 90_f64);
        set_foreground(OnSurfaceVariant, variant, dark ? 80_f64 : 30_f64, highest_surface, medium_emphasis);
        set_foreground(Outline, variant, dark ? 60_f64 : 50_f64, highest_surface, {1.5_f64, 3_f64, 4.5_f64, 7_f64});
        set_foreground(OutlineVariant, variant, dark ? 30_f64 : 80_f64, highest_surface, container_contrast);
        set_color(InverseSurface, neutral, inverse);
        set_foreground(InverseOnSurface, neutral, dark ? 20_f64 : 95_f64, inverse, high_emphasis);
        set_foreground(InversePrimary, palettes.primary, dark ? 40_f64 : 80_f64, inverse, accent_contrast);
        set_color(SurfaceTint, palettes.primary, dark ? 80_f64 : 40_f64);
        set_color(Scrim, neutral, 0_f64);
        colors.shadow = neutral.tone(0_f64);
        return highest_surface;
    }

    auto set_accent(AccentRoles roles, AccentTones tones, const TonalPalette &palette, f64 background) -> void {
        const auto level = options.contrast_level;
        const auto pair = resolve_pair({adjust_tone(tones.container, background, container_contrast.at(level)),
                                        adjust_tone(tones.accent, background, accent_contrast.at(level))},
                                       options.dark, false);
        set_color(roles.accent, palette, pair.farther);
        set_foreground(roles.on_accent, palette, tones.on_accent, pair.farther, high_emphasis);
        set_color(roles.container, palette, pair.nearer);
        set_foreground(roles.on_container, palette, tones.on_container, pair.nearer, medium_emphasis);
    }

    auto set_fixed(FixedRoles roles, FixedTones tones, const TonalPalette &palette, f64 background) -> void {
        const auto dark = options.dark;
        const auto level = options.contrast_level;
        const auto ratio = container_contrast.at(level);
        const auto base_fixed = adjust_tone(tones.fixed, background, ratio);
        const auto base_dim = adjust_tone(tones.dim, background, ratio);
        const auto pair =
            resolve_pair(dark ? TonePair{base_dim, base_fixed} : TonePair{base_fixed, base_dim}, dark, true);
        const auto fixed = dark ? pair.farther : pair.nearer;
        const auto dim = dark ? pair.nearer : pair.farther;

        set_color(roles.fixed, palette, fixed);
        set_color(roles.dim, palette, dim);
        const auto on_fixed_ratio = high_emphasis.at(level);
        const auto on_fixed = adjust_tone(tones.on_fixed, dim, on_fixed_ratio);
        set_color(roles.on_fixed, palette, foreground_tone(on_fixed, dim, fixed, on_fixed_ratio));
        const auto on_variant_ratio = medium_emphasis.at(level);
        const auto on_variant = adjust_tone(tones.on_fixed_variant, dim, on_variant_ratio);
        set_color(roles.on_fixed_variant, palette, foreground_tone(on_variant, dim, fixed, on_variant_ratio));
    }

    auto resolve() -> DynamicSchemeColors {
        const auto background = set_surfaces();
        const auto dark = options.dark;
        const auto variant = options.variant;
        const bool monochrome = variant == ColorSchemeVariant::Monochrome;
        const bool fidelity = variant == ColorSchemeVariant::Fidelity || variant == ColorSchemeVariant::Content;
        const AccentTones base{dark ? 80._f64 : 40._f64, dark ? 20._f64 : 100._f64, dark ? 30._f64 : 90._f64,
                               dark ? 90._f64 : 30._f64};
        auto primary = base;
        auto secondary = base;
        auto tertiary = base;
        auto error = base;
        if (monochrome) {
            primary = {dark ? 100._f64 : 0._f64, dark ? 10._f64 : 90._f64, dark ? 85._f64 : 25._f64,
                       dark ? 0._f64 : 100._f64};
            secondary = {base.accent, dark ? 10._f64 : 100._f64, dark ? 30._f64 : 85._f64, dark ? 90._f64 : 10._f64};
            tertiary = {dark ? 90._f64 : 25._f64, dark ? 10._f64 : 90._f64, dark ? 60._f64 : 49._f64,
                        dark ? 0._f64 : 100._f64};
            error.on_container = dark ? 90._f64 : 10._f64;
        } else if (fidelity) {
            primary.container = seed.tone();
            secondary.container = chroma_tone(palettes.secondary, base.container, !dark);
            tertiary.container = fix_disliked(palettes.tertiary.at(seed.tone())).tone();
            primary.on_container = foreground_tone(primary.container, 4.5_f64);
            secondary.on_container = foreground_tone(secondary.container, 4.5_f64);
            tertiary.on_container = foreground_tone(tertiary.container, 4.5_f64);
        }

        set_accent({Primary, OnPrimary, PrimaryContainer, OnPrimaryContainer}, primary, palettes.primary, background);
        set_accent({Secondary, OnSecondary, SecondaryContainer, OnSecondaryContainer}, secondary, palettes.secondary,
                   background);
        set_accent({Tertiary, OnTertiary, TertiaryContainer, OnTertiaryContainer}, tertiary, palettes.tertiary,
                   background);
        set_accent({Error, OnError, ErrorContainer, OnErrorContainer}, error, palettes.error, background);

        const FixedTones baseline{90_f64, 80_f64, 10_f64, 30_f64};
        const auto fixed_primary = monochrome ? FixedTones{40_f64, 30_f64, 100_f64, 90_f64} : baseline;
        const auto fixed_secondary = monochrome ? FixedTones{80_f64, 70_f64, 10_f64, 25_f64} : baseline;
        set_fixed({PrimaryFixed, PrimaryFixedDim, OnPrimaryFixed, OnPrimaryFixedVariant}, fixed_primary,
                  palettes.primary, background);
        set_fixed({SecondaryFixed, SecondaryFixedDim, OnSecondaryFixed, OnSecondaryFixedVariant}, fixed_secondary,
                  palettes.secondary, background);
        set_fixed({TertiaryFixed, TertiaryFixedDim, OnTertiaryFixed, OnTertiaryFixedVariant}, fixed_primary,
                  palettes.tertiary, background);
        return colors;
    }
};
} // namespace

auto resolve_dynamic_scheme(const Hct &seed, const SchemePalettes &palettes, SeedColorSchemeOptions options)
    -> DynamicSchemeColors {
    return SchemeResolver{seed, palettes, options}.resolve();
}
} // namespace vui::material3
