// Derived from Material Color Utilities. Copyright Google LLC.
// SPDX-License-Identifier: Apache-2.0

module vui.material3.color;
import :palettes;
import :blend;
import :spaces;
import :hct;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
auto closest_key_color(f64 hue, f64 chroma) -> Hct {
    constexpr auto pivot_tone = 50_i32;
    constexpr f64 epsilon = 0.01_f64;
    constexpr f64 search_chroma = 200_f64;
    auto lower = 0_i32, upper = 100_i32;
    while (lower < upper) {
        const auto middle = (lower + upper) / 2_i32;
        const auto available = Hct::from(hue, search_chroma, middle.into<f64>()).chroma();
        if (available >= chroma - epsilon) {
            if ((lower - pivot_tone).abs() < (upper - pivot_tone).abs()) {
                upper = middle;
            } else {
                if (lower == middle)
                    break;
                lower = middle;
            }
        } else if (available < Hct::from(hue, search_chroma, (middle + 1_i32).into<f64>()).chroma()) {
            lower = middle + 1_i32;
        } else {
            upper = middle;
        }
    }
    return Hct::from(hue, chroma, lower.into<f64>());
}

template <unsigned N>
auto rotate_hue(f64 hue, const f64 (&bounds)[N], const f64 (&rotations)[N - 1]) -> f64 {
    for (unsigned i = 0; i + 1 < N; ++i)
        if (hue >= bounds[i] && hue < bounds[i + 1])
            return hue + rotations[i];
    return hue;
}
} // namespace

TonalPalette::TonalPalette(f64 hue, f64 chroma)
    : hue_(color_math::normalized_hue(hue)), chroma_(chroma.is_finite() && chroma > 0_f64 ? chroma : 0_f64) {}

TonalPalette::TonalPalette(Hct color) : hue_(color.hue()), chroma_(color.chroma()), key_(Some(Hct(color))) {}

auto TonalPalette::tone(f64 level) const -> Argb {
    if (level == 99_f64 && hue_ >= 105_f64 && hue_ < 125_f64) {
        const auto near_white = hct::solve(hue_, chroma_, 98_f64);
        auto average_with_white = [](u8 channel) -> u8 {
            return ((channel.into<u16>() + 256_u16) / 2_u16).as_cast<u8>();
        };
        return argb_from_rgb(average_with_white(red_from_argb(near_white)),
                             average_with_white(green_from_argb(near_white)),
                             average_with_white(blue_from_argb(near_white)));
    }
    return hct::solve(hue_, chroma_, level);
}

auto TonalPalette::at(f64 level) const -> Hct { return Hct::from_argb(tone(level)); }

auto TonalPalette::key_color() const -> Hct { return key_ ? *key_ : closest_key_color(hue_, chroma_); }

auto scheme_palettes(const Hct &seed, ColorSchemeVariant variant) -> SchemePalettes {
    const auto hue = seed.hue();
    const auto chroma = seed.chroma();
    switch (variant) {
    case ColorSchemeVariant::Fidelity:
    case ColorSchemeVariant::Content: {
        const TemperatureCache temperature(seed);
        const auto tertiary = variant == ColorSchemeVariant::Fidelity ? temperature.complement()
                                                                      : temperature.analogous(3_u32, 6_u32)[2_usize];
        return { { hue, chroma },
                 { hue, rstd::cmp::max(chroma - 32_f64, chroma * 0.5_f64) },
                 TonalPalette(fix_disliked(tertiary)),
                 { hue, chroma / 8_f64 },
                 { hue, chroma / 8_f64 + 4_f64 } };
    }
    case ColorSchemeVariant::Neutral:
        return { { hue, 12_f64 }, { hue, 8_f64 }, { hue, 16_f64 }, { hue, 2_f64 }, { hue, 2_f64 } };
    case ColorSchemeVariant::Vibrant: {
        constexpr f64 borders[] { 0_f64, 41_f64, 61_f64, 101_f64, 131_f64, 181_f64, 251_f64, 301_f64, 360_f64 };
        constexpr f64 secondary[] { 18_f64, 15_f64, 10_f64, 12_f64, 15_f64, 18_f64, 15_f64, 12_f64 };
        constexpr f64 tertiary[] { 35_f64, 30_f64, 20_f64, 25_f64, 30_f64, 35_f64, 30_f64, 25_f64 };
        return { { hue, 200_f64 },
                 { rotate_hue(hue, borders, secondary), 24_f64 },
                 { rotate_hue(hue, borders, tertiary), 32_f64 },
                 { hue, 10_f64 },
                 { hue, 12_f64 } };
    }
    case ColorSchemeVariant::Expressive: {
        constexpr f64 borders[] { 0_f64, 21_f64, 51_f64, 121_f64, 151_f64, 191_f64, 271_f64, 321_f64, 360_f64 };
        constexpr f64 secondary[] { 45_f64, 95_f64, 45_f64, 20_f64, 45_f64, 90_f64, 45_f64, 45_f64 };
        constexpr f64 tertiary[] { 120_f64, 120_f64, 20_f64, 45_f64, 20_f64, 15_f64, 20_f64, 120_f64 };
        return { { hue + 240_f64, 40_f64 },
                 { rotate_hue(hue, borders, secondary), 24_f64 },
                 { rotate_hue(hue, borders, tertiary), 32_f64 },
                 { hue + 15_f64, 8_f64 },
                 { hue + 15_f64, 12_f64 } };
    }
    case ColorSchemeVariant::Monochrome:
        return { { hue, 0_f64 }, { hue, 0_f64 }, { hue, 0_f64 }, { hue, 0_f64 }, { hue, 0_f64 } };
    case ColorSchemeVariant::Rainbow:
        return { { hue, 48_f64 }, { hue, 16_f64 }, { hue + 60_f64, 24_f64 }, { hue, 0_f64 }, { hue, 0_f64 } };
    case ColorSchemeVariant::FruitSalad:
        return { { hue - 50_f64, 48_f64 }, { hue - 50_f64, 36_f64 }, { hue, 36_f64 }, { hue, 10_f64 }, { hue, 16_f64 } };
    case ColorSchemeVariant::TonalSpot:
    default:
        return { { hue, 36_f64 }, { hue, 16_f64 }, { hue + 60_f64, 24_f64 }, { hue, 6_f64 }, { hue, 8_f64 } };
    }
}
}
