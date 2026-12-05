// Derived from Material Color Utilities. Copyright Google LLC.
// SPDX-License-Identifier: Apache-2.0

module vui.material3.color;
import :blend;
import :spaces;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
constexpr auto radians_per_degree = 0.0174532925199432957692_f64;
constexpr auto degrees_per_radian = 57.2957795130823208768_f64;
constexpr auto hue_count = 360_u32;
constexpr auto source_index = (hue_count + 1_u32).into<usize>();

auto between_hues(f64 hue, f64 start, f64 end) -> bool {
    return start < end ? start <= hue && hue <= end : start <= hue || hue <= end;
}
}

auto harmonize(Argb design, Argb source) -> Argb {
    const auto original = Hct::from_argb(design);
    const auto reference = Hct::from_argb(source);
    const auto increasing = color_math::normalized_hue(reference.hue() - original.hue());
    const auto separation = rstd::cmp::min(increasing, 360_f64 - increasing);
    const auto step = rstd::cmp::min(separation / 2_f64, 15_f64);
    const auto hue = original.hue() + (increasing <= 180_f64 ? step : -step);
    return Hct::from(hue, original.chroma(), original.tone()).argb();
}

auto blend_cam16_ucs(Argb from, Argb to, f64 amount) -> Argb {
    const auto first = Cam16::from_argb(from);
    const auto last = Cam16::from_argb(to);
    const auto fraction = amount.is_finite() ? rstd::cmp::min(1_f64, rstd::cmp::max(0_f64, amount)) : 0_f64;
    const auto mix = [fraction](f64 a, f64 b) {
        return (1_f64 - fraction) * a + fraction * b;
    };
    return Cam16::from_ucs(mix(first.jstar, last.jstar), mix(first.astar, last.astar), mix(first.bstar, last.bstar))
        .argb();
}

auto blend_hct_hue(Argb from, Argb to, f64 amount) -> Argb {
    const auto mixed = Cam16::from_argb(blend_cam16_ucs(from, to, amount));
    const auto original = Hct::from_argb(from);
    return Hct::from(mixed.hue, original.chroma(), original.tone()).argb();
}

auto is_disliked(Hct color) -> bool {
    const auto hue = color.hue().round();
    return hue >= 90_f64 && hue <= 111_f64 && color.chroma().round() > 16_f64 && color.tone().round() < 65_f64;
}

auto fix_disliked(Hct color) -> Hct {
    return is_disliked(color) ? Hct::from(color.hue(), color.chroma(), 70_f64) : color;
}

auto raw_temperature(Hct color) -> f64 {
    const auto lab = lab_from_argb(color.argb());
    const auto hue = color_math::normalized_hue(lab.b.atan2(lab.a) * degrees_per_radian);
    const auto chroma = lab.a.hypot(lab.b);
    const auto warmth = (color_math::normalized_hue(hue - 50_f64) * radians_per_degree).cos();
    return -0.5_f64 + 0.02_f64 * chroma.powf(1.07_f64) * warmth;
}

TemperatureCache::TemperatureCache(Hct source) {
    samples_.reserve(source_index + 1_usize);
    const auto add = [this](Hct color) {
        const auto index = samples_.len();
        const auto temperature = raw_temperature(color);
        samples_.push(Sample { color, temperature });
        if (temperature < samples_[coldest_].temperature)
            coldest_ = index;
        if (temperature >= samples_[warmest_].temperature)
            warmest_ = index;
    };
    for (auto hue = 0_u32; hue <= hue_count; ++hue)
        add(Hct::from(hue.into<f64>(), source.chroma(), source.tone()));
    add(source);
}

auto TemperatureCache::coldest() const -> Hct { return samples_[coldest_].color; }
auto TemperatureCache::warmest() const -> Hct { return samples_[warmest_].color; }

auto TemperatureCache::relative(f64 temperature) const -> f64 {
    const auto cold = samples_[coldest_].temperature;
    const auto range = samples_[warmest_].temperature - cold;
    return range == 0_f64 ? 0.5_f64 : (temperature - cold) / range;
}

auto TemperatureCache::relative_temperature(Hct color) const -> f64 { return relative(raw_temperature(color)); }

auto TemperatureCache::complement() const -> Hct {
    const auto &source = samples_[source_index];
    const auto cold = coldest().hue();
    const auto warm = warmest().hue();
    const auto forward = between_hues(source.color.hue(), cold, warm);
    const auto start = forward ? warm : cold;
    const auto end = forward ? cold : warm;
    auto best = samples_[source.color.hue().round().as_cast<usize>()].color;
    if (samples_[coldest_].temperature == samples_[warmest_].temperature)
        return best;
    const auto target = 1_f64 - relative(source.temperature);
    auto best_error = 1000_f64;
    for (auto offset = 0_u32; offset <= hue_count; ++offset) {
        const auto hue = color_math::normalized_hue(start + offset.into<f64>());
        if (!between_hues(hue, start, end))
            continue;
        const auto &candidate = samples_[hue.round().as_cast<usize>()];
        const auto error = (target - relative(candidate.temperature)).abs();
        if (error < best_error) {
            best_error = error;
            best = candidate.color;
        }
    }
    return best;
}

auto TemperatureCache::analogous(u32 count, u32 divisions) const -> Vec<Hct> {
    Vec<Hct> colors;
    if (count == 0_u32 || divisions == 0_u32)
        return colors;

    const auto source = samples_[source_index].color;
    const auto start = source.hue().round().as_cast<u32>();
    const auto temperature = [this](u32 hue) {
        return relative(samples_[hue.into<usize>()].temperature);
    };
    auto previous = temperature(start);
    auto total = 0_f64;
    for (auto offset = 0_u32; offset < hue_count; ++offset) {
        const auto current = temperature((start + offset) % hue_count);
        total += (current - previous).abs();
        previous = current;
    }

    Vec<u32> adjacent;
    const auto division_count = divisions.into<usize>();
    adjacent.reserve(division_count);
    adjacent.push(u32(start));
    const auto step = total / divisions.into<f64>();
    auto passed = 0_f64;
    previous = temperature(start);
    for (auto offset = 1_u32; offset <= hue_count && adjacent.len() < division_count; ++offset) {
        const auto hue = (start + offset) % hue_count;
        const auto current = temperature(hue);
        passed += (current - previous).abs();
        for (auto add = 0_u32;
             adjacent.len() < division_count && passed >= (adjacent.len().as_cast<f64>() + add.into<f64>()) * step;
             ++add)
            adjacent.push(u32(hue));
        previous = current;
    }
    while (adjacent.len() < division_count)
        adjacent.push(start % hue_count);

    const auto pick = [&](u32 i) {
        return Hct(samples_[adjacent[i.into<usize>()].into<usize>()].color);
    };
    colors.reserve(count.into<usize>());
    const auto counterclockwise = (count - 1_u32) / 2_u32;
    for (auto distance = counterclockwise; distance > 0_u32; --distance)
        colors.push(pick((divisions - distance % divisions) % divisions));
    colors.push(Hct(source));
    for (auto distance = 1_u32; distance < count - counterclockwise; ++distance)
        colors.push(pick(distance % divisions));
    return colors;
}
}
