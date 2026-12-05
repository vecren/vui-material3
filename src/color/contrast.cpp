// Adapted from Material Color Utilities (0f07b68), Copyright 2022 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module vui.material3.color;

import licolor;
import vui;
import :contrast;
import :spaces;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
constexpr f64 contrast_epsilon = .04_f64;
constexpr f64 tone_offset = .4_f64;

auto ratio_of_luminances(f64 first, f64 second) -> f64 {
    return (rstd::cmp::max(first, second) + 5_f64) / (rstd::cmp::min(first, second) + 5_f64);
}

auto linear_srgb(Argb argb) -> licolor::LinearSrgb {
    const auto encoded = licolor::decode_srgba8({ red_from_argb(argb), green_from_argb(argb), blue_from_argb(argb) });
    return licolor::convert<licolor::LinearSrgb>(encoded.color);
}

auto solve_contrast(f64 tone, f64 ratio, bool lighten) -> Option<f64> {
    if (!tone.is_finite() || tone < 0_f64 || tone > 100_f64 || !ratio.is_finite() || ratio < 1_f64 || ratio > 21_f64)
        return None();

    const auto y = y_from_lstar(tone);
    const auto target_y = lighten ? ratio * (y + 5_f64) - 5_f64 : (y + 5_f64) / ratio - 5_f64;
    if (target_y < 0_f64 || target_y > 100_f64)
        return None();
    const auto actual_ratio = ratio_of_luminances(y, target_y);
    if (actual_ratio < ratio && ratio - actual_ratio > contrast_epsilon)
        return None();

    // Reserve enough L* margin for conversion to 8-bit sRGB.
    const auto target_tone = lstar_from_y(target_y) + (lighten ? tone_offset : -tone_offset);
    if (target_tone < 0_f64 || target_tone > 100_f64)
        return None();
    return Some(f64(target_tone));
}
}

auto contrast_ratio(Argb first, Argb second) -> f64 {
    return licolor::contrast_ratio(linear_srgb(first), linear_srgb(second));
}

auto ratio_of_tones(f64 first, f64 second) -> f64 {
    if (!first.is_finite() || !second.is_finite())
        return 1_f64;
    return ratio_of_luminances(y_from_lstar(rstd::cmp::min(100.0_f64, rstd::cmp::max(0.0_f64, first))),
                               y_from_lstar(rstd::cmp::min(100.0_f64, rstd::cmp::max(0.0_f64, second))));
}

auto lighter(f64 tone, f64 ratio) -> Option<f64> { return solve_contrast(tone, ratio, true); }
auto darker(f64 tone, f64 ratio) -> Option<f64> { return solve_contrast(tone, ratio, false); }
auto lighter_unsafe(f64 tone, f64 ratio) -> f64 { return lighter(tone, ratio).unwrap_or(100.0_f64); }
auto darker_unsafe(f64 tone, f64 ratio) -> f64 { return darker(tone, ratio).unwrap_or(0.0_f64); }
}
