// Adapted from Material Color Utilities, Copyright 2022 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module;
#include <rstd/macro.hpp>

module vui.material3.color;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::collections::HashMap;

namespace vui::material3 {
namespace {
constexpr auto bins = 33_usize;
constexpr auto max_palette_size = 256_u32;

struct PointPopulation {
    Argb argb;
    u32 count;
    Lab point;
    usize cluster {};
};

struct Moments {
    f64 weight {}, red {}, green {}, blue {}, squares {};

    void add(const Moments &other, f64 scale = 1_f64) {
        weight += other.weight * scale;
        red += other.red * scale;
        green += other.green * scale;
        blue += other.blue * scale;
        squares += other.squares * scale;
    }

    auto energy() const -> f64 { return weight > 0_f64 ? (red * red + green * green + blue * blue) / weight : 0_f64; }
};

struct Cell {
    array<usize, 3> channel;
};
struct ColorBox {
    Cell first, last;
    f64 variance {};
};

class Histogram {
    Vec<Moments> moments_ = Vec<Moments>::with_capacity(bins * bins * bins);

    auto at(usize red, usize green, usize blue) -> Moments & { return moments_[(red * bins + green) * bins + blue]; }

  public:
    explicit Histogram(const Vec<PointPopulation> &points) {
        for (auto i = 0_usize; i < bins * bins * bins; ++i)
            moments_.push(Moments {});

        const auto bin = [](u8 channel) {
            return (channel >> 3_u64).into<usize>() + 1_usize;
        };
        for (const auto &point : points) {
            const auto weight = point.count.into<f64>();
            const auto red = red_from_argb(point.argb);
            const auto green = green_from_argb(point.argb);
            const auto blue = blue_from_argb(point.argb);
            const auto r = red.into<f64>();
            const auto g = green.into<f64>();
            const auto b = blue.into<f64>();
            at(bin(red), bin(green), bin(blue))
                .add({ weight, r * weight, g * weight, b * weight, (r * r + g * g + b * b) * weight });
        }

        // Prefix sums make each box's moments independent of its volume.
        for (auto red = 1_usize; red < bins; ++red) {
            array<Moments, bins.to_primitive()> area {};
            for (auto green = 1_usize; green < bins; ++green) {
                Moments line;
                for (auto blue = 1_usize; blue < bins; ++blue) {
                    auto &current = at(red, green, blue);
                    line.add(current);
                    area[blue].add(line);
                    current = at(red - 1_usize, green, blue);
                    current.add(area[blue]);
                }
            }
        }
    }

    auto sum(const ColorBox &box) const -> Moments {
        Moments result;
        for (auto corner = 0_u32; corner < 8_u32; ++corner) {
            const auto r = ((corner & 4_u32) != 0_u32 ? box.first : box.last).channel[0_usize];
            const auto g = ((corner & 2_u32) != 0_u32 ? box.first : box.last).channel[1_usize];
            const auto b = ((corner & 1_u32) != 0_u32 ? box.first : box.last).channel[2_usize];
            const auto odd_corner = (corner.count_ones() & 1_u32) != 0_u32;
            result.add(moments_[(r * bins + g) * bins + b], odd_corner ? -1_f64 : 1_f64);
        }
        return result;
    }

    auto split(ColorBox &left, ColorBox &right) const -> bool {
        const auto whole = sum(left);
        auto best = 0_f64;
        auto best_axis = 0_usize;
        auto best_boundary = 0_usize;
        for (auto axis = 0_usize; axis < 3_usize; ++axis) {
            auto candidate = left;
            for (auto cut = left.first.channel[axis] + 1_usize; cut < left.last.channel[axis]; ++cut) {
                candidate.last.channel[axis] = cut;
                const auto first = sum(candidate);
                auto second = whole;
                second.add(first, -1_f64);
                if (first.weight == 0_f64 || second.weight == 0_f64)
                    continue;
                const auto score = first.energy() + second.energy();
                if (score > best) {
                    best = score;
                    best_axis = axis;
                    best_boundary = cut;
                }
            }
        }
        if (best_boundary == 0_usize)
            return false;
        right = left;
        left.last.channel[best_axis] = right.first.channel[best_axis] = best_boundary;
        for (auto *box : { &left, &right }) {
            const auto moments = sum(*box);
            box->variance = moments.squares - moments.energy();
        }
        return true;
    }
};

auto wu_centers(const Vec<PointPopulation> &points, usize limit) -> Vec<Lab> {
    const Histogram histogram { points };
    array<ColorBox, max_palette_size.to_primitive()> boxes {};
    const auto last = bins - 1_usize;
    boxes[0_usize] = ColorBox { Cell { { 0_usize, 0_usize, 0_usize } }, Cell { { last, last, last } }, 1_f64 };
    auto count = 1_usize;
    while (count < limit) {
        auto next = 0_usize;
        for (auto i = 1_usize; i < count; ++i)
            if (boxes[i].variance > boxes[next].variance)
                next = i;
        if (boxes[next].variance <= 0_f64)
            break;
        if (histogram.split(boxes[next], boxes[count]))
            ++count;
        else
            boxes[next].variance = 0_f64;
    }

    auto centers = Vec<Lab>::with_capacity(count);
    for (auto i = 0_usize; i < count; ++i) {
        const auto moments = histogram.sum(boxes[i]);
        centers.push(lab_from_argb(argb_from_rgb((moments.red / moments.weight).as_cast<u8>(),
                                                 (moments.green / moments.weight).as_cast<u8>(),
                                                 (moments.blue / moments.weight).as_cast<u8>())));
    }
    return centers;
}

auto distance_squared(Lab first, Lab second) -> f64 {
    const auto l = first.l - second.l;
    const auto a = first.a - second.a;
    const auto b = first.b - second.b;
    return l * l + a * a + b * b;
}

auto closest_center(Lab point, slice<Lab> centers) -> usize {
    auto nearest = 0_usize;
    auto best = distance_squared(point, centers[0_usize]);
    for (auto i = 1_usize; i < centers.len(); ++i) {
        const auto distance = distance_squared(point, centers[i]);
        if (distance < best) {
            best = distance;
            nearest = i;
        }
    }
    return nearest;
}

struct ClusterSum {
    Lab weighted {};
    u32 count {};
};

auto refine(Vec<PointPopulation> &points, Vec<Lab> centers) -> Vec<ColorPopulation> {
    const auto count = centers.len();
    // Nearest Wu centers make initialization deterministic across runtimes.
    for (auto &point : points)
        point.cluster = closest_center(point.point, centers.as_slice());

    array<ClusterSum, max_palette_size.to_primitive()> sums {};
    auto distances = Vec<f64>::with_capacity(count * count);
    for (auto i = 0_usize; i < count * count; ++i)
        distances.push(0_f64);
    for (auto iteration = 0_u32; iteration < 100_u32; ++iteration) {
        if (iteration > 0_u32) {
            for (auto i = 0_usize; i < count; ++i)
                for (auto j = 0_usize; j < i; ++j)
                    distances[i * count + j] = distances[j * count + i] = distance_squared(centers[i], centers[j]);
            bool moved = false;
            for (auto &point : points) {
                const auto cluster = point.cluster;
                const auto previous = distance_squared(point.point, centers[cluster]);
                auto nearest = cluster;
                auto best = previous;
                for (auto i = 0_usize; i < count; ++i) {
                    if (i == cluster || sums[i].count == 0_u32 || distances[cluster * count + i] >= 4_f64 * previous)
                        continue;
                    const auto distance = distance_squared(point.point, centers[i]);
                    if (distance < best) {
                        best = distance;
                        nearest = i;
                    }
                }
                if (nearest != cluster && previous.sqrt() - best.sqrt() > 3_f64) {
                    point.cluster = nearest;
                    moved = true;
                }
            }
            if (!moved)
                break;
        }

        for (auto i = 0_usize; i < count; ++i)
            sums[i] = {};
        for (const auto &point : points) {
            auto &sum = sums[point.cluster];
            const auto weight = point.count.into<f64>();
            sum.count += point.count;
            sum.weighted.l += weight * point.point.l;
            sum.weighted.a += weight * point.point.a;
            sum.weighted.b += weight * point.point.b;
        }
        for (auto i = 0_usize; i < count; ++i) {
            const auto &sum = sums[i];
            if (sum.count > 0_u32) {
                const auto weight = sum.count.into<f64>();
                centers[i] = { sum.weighted.l / weight, sum.weighted.a / weight, sum.weighted.b / weight };
            }
        }
    }

    Vec<ColorPopulation> palette;
    for (auto i = 0_usize; i < count; ++i) {
        if (sums[i].count == 0_u32)
            continue;
        const auto argb = argb_from_lab(centers[i]);
        auto found = false;
        for (auto &color : palette) {
            if (color.argb == argb) {
                color.population += sums[i].count;
                found = true;
                break;
            }
        }
        if (!found)
            palette.push(ColorPopulation { argb, sums[i].count });
    }
    return palette;
}

struct ScoredColor {
    Argb argb;
    f64 hue, chroma, score {};
};

auto hue_bin(i32 hue) -> usize { return ((hue + 360_i32) % 360_i32).as_cast<usize>(); }

auto hue_difference(f64 first, f64 second) -> f64 { return 180_f64 - ((first - second).abs() - 180_f64).abs(); }
} // namespace

auto quantize_colors(slice<Argb> pixels, u32 max_colors) -> Result<Vec<ColorPopulation>, UiError> {
    if (max_colors == 0_u32 || max_colors > max_palette_size)
        return Err(UiError::InvalidValue);
    if (pixels.len() > u32::MAX.into<usize>())
        return Err(UiError::Limit);

    Vec<PointPopulation> points;
    auto indices = HashMap<Argb, usize>::make();
    for (const auto pixel : pixels) {
        if (alpha_from_argb(pixel) != 255_u8)
            continue;
        if (auto index = indices.get(pixel)) {
            ++points[**index].count;
        } else {
            indices.insert(pixel, points.len());
            points.push(PointPopulation { pixel, 1_u32, lab_from_argb(pixel) });
        }
    }

    const auto limit = max_colors.into<usize>();
    if (points.len() > limit)
        return Ok(refine(points, wu_centers(points, limit)));

    auto palette = Vec<ColorPopulation>::with_capacity(points.len());
    for (const auto &point : points)
        palette.push(ColorPopulation { point.argb, point.count });
    return Ok(rstd::move(palette));
}

auto score_colors(slice<ColorPopulation> colors, SeedScoreOptions options) -> Vec<Argb> {
    Vec<Argb> result;
    array<f64, 360> hue_populations {};
    auto total = 0_f64;
    Vec<ScoredColor> candidates;
    for (const auto &color : colors) {
        if (color.population == 0_u32 || alpha_from_argb(color.argb) != 255_u8)
            continue;
        const auto hct = Hct::from_argb(color.argb);
        const auto population = color.population.into<f64>();
        hue_populations[hue_bin(hct.hue().as_cast<i32>())] += population;
        total += population;
        if (!options.filter || hct.chroma() >= 5_f64)
            candidates.push(ScoredColor { color.argb, hct.hue(), hct.chroma() });
    }
    if (candidates.is_empty()) {
        result.push(Argb(options.fallback));
        return result;
    }

    array<f64, 360> excited_proportions {};
    for (auto hue = 0_usize; hue < 360_usize; ++hue) {
        const auto proportion = hue_populations[hue] / total;
        const auto center = hue.as_cast<i32>();
        for (auto neighbor = center - 14_i32; neighbor < center + 16_i32; neighbor += 1_i32)
            excited_proportions[hue_bin(neighbor)] += proportion;
    }
    for (auto &candidate : candidates) {
        const auto proportion = excited_proportions[hue_bin(candidate.hue.round().as_cast<i32>())];
        const auto chroma = candidate.chroma;
        candidate.score = proportion * 70_f64 + (chroma - 48_f64) * (chroma < 48_f64 ? 0.1_f64 : 0.3_f64);
        if (options.filter && proportion <= 0.01_f64)
            candidate.score = f64::NEG_INFINITY;
    }
    rstd::slice_::sort_unstable_by(candidates.as_mut_slice().as_mut_ref(),
                                   [](const ScoredColor &a, const ScoredColor &b) {
                                       return a.score == b.score ? a.argb < b.argb : a.score > b.score;
                                   });

    const auto desired = rstd::cmp::max(1_u32, options.desired).into<usize>();
    Vec<ScoredColor> selected;
    for (auto separation = 90_f64; separation >= 15_f64; separation -= 1_f64) {
        selected.clear();
        for (const auto &candidate : candidates) {
            if (!candidate.score.is_finite())
                break;
            bool distinct = true;
            for (const auto &color : selected) {
                if (hue_difference(candidate.hue, color.hue) < separation) {
                    distinct = false;
                    break;
                }
            }
            if (distinct)
                selected.push(ScoredColor(candidate));
            if (selected.len() >= desired)
                break;
        }
        if (selected.len() >= desired)
            break;
    }

    for (const auto &color : selected)
        result.push(Argb(color.argb));
    if (result.is_empty())
        result.push(Argb(options.fallback));
    return result;
}

auto seed_color_from_pixels(slice<Argb> pixels, u32 max_colors, SeedScoreOptions options) -> Result<Argb, UiError> {
    const auto palette = rstd_try(quantize_colors(pixels, max_colors));
    options.desired = 1_u32;
    return Ok(Argb(score_colors(palette.as_slice(), options)[0_usize]));
}
} // namespace vui::material3
