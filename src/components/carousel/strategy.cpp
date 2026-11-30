module vui.material3;
import :components.carousel.strategy;

using namespace rstd::prelude;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using ItemNumber = unsigned long long;

constexpr Scalar anchor_size = 10;

auto bound(Scalar value, Scalar low, Scalar high) -> Scalar { return min(max(value, low), high); }
auto mix(Scalar from, Scalar to, Scalar fraction) -> Scalar { return from + (to - from) * fraction; }
auto item_number(Scalar value, ItemNumber limit) -> ItemNumber {
    return static_cast<ItemNumber>(bound(value, 0, Scalar(limit)));
}

struct Arrangement {
    Scalar large{}, medium{}, small{};
    ItemNumber large_count{};
    unsigned medium_count{}, small_count{};
};

auto fit(Scalar viewport, Scalar spacing, Scalar target, Scalar preferred_small, Scalar min_small, Scalar max_small,
         ItemNumber large_count, unsigned medium_count, unsigned small_count) -> Arrangement {
    const auto large = Scalar(large_count);
    const auto medium = Scalar(medium_count);
    const auto small = Scalar(small_count);
    const auto available = viewport - spacing * (large + medium + small - 1);
    const auto target_medium = (target + preferred_small) / 2;
    const auto leftover = available - target * large - target_medium * medium - preferred_small * small;
    const auto small_size = small_count ? bound(preferred_small + leftover / small, min_small, max_small) : 0;
    auto large_size = (available - (small + medium / 2) * small_size) / (large + medium / 2);
    auto medium_size = (large_size + small_size) / 2;
    if (medium_count) {
        const auto flex = max(Scalar(0), medium_size * medium * .1);
        const auto adjustment = bound((target - large_size) * large, -flex, flex);
        large_size += adjustment / large;
        medium_size -= adjustment / medium;
    }
    return {large_size, medium_size, small_size, large_count, medium_count, small_count};
}

auto arrange_contained(const CarouselOptions &options, Scalar viewport, Scalar spacing, ItemNumber count, Scalar target,
                       bool centered, bool multi) -> Arrangement {
    const auto min_small = options.min_small_item_size;
    const auto max_small = options.max_small_item_size;
    const auto preferred_small = bound(target / 3, min_small, max_small);
    unsigned small = centered ? 2 : 1;
    const auto threshold = min_small * (multi ? 2 : small + 1.25) + spacing * small;
    if (viewport < threshold || count <= small || target <= 0)
        small = 0;
    const auto medium_max = multi && count > 1 && viewport > min_small ? 1u : 0u;
    const auto max_large =
        max(1ull, item_number(f64((viewport + spacing) / (target + spacing)).ceil().to_primitive(), count));
    const auto preview_budget = max_small * small + (target + preferred_small) / 2 * medium_max;
    auto min_large =
        max(1ull, item_number(f64((viewport - preview_budget) / (target + spacing)).floor().to_primitive(), max_large));
    // A wide viewport and tiny preferred items can fit thousands of focal items. Only the few
    // counts nearest the target need probing; the no-preview fallback is evaluated separately.
    if (max_large - min_large > 32)
        min_large = max_large - 32;

    for (unsigned small_count = small;; small_count = 0) {
        Arrangement best;
        auto best_cost = viewport;
        Scalar priority = 0;
        for (auto large = max_large; large >= min_large; --large) {
            for (auto medium = medium_max + 1; medium != 0; --medium) {
                const auto medium_count = medium - 1;
                if (large + medium_count + small_count > count)
                    continue;
                const auto candidate = fit(viewport, spacing, target, preferred_small, min_small, max_small, large,
                                           medium_count, small_count);
                ++priority;
                if (candidate.large <= 0 || (small_count && candidate.large <= candidate.small) ||
                    (medium_count && (candidate.medium <= candidate.small || candidate.medium >= candidate.large)))
                    continue;
                const auto cost = f64(candidate.large - target).abs().to_primitive() * priority;
                if (!best.large_count || cost < best_cost) {
                    best = candidate;
                    best_cost = cost;
                    if (cost == 0)
                        return best;
                }
            }
        }
        if (best.large_count)
            return best;
        if (!small_count)
            break;
    }

    const auto capacity = spacing > 0 ? item_number(f64(viewport / spacing).ceil().to_primitive(), count) : count;
    const auto full_count =
        max(1ull, item_number(f64((viewport + spacing) / (target + spacing) + .5).floor().to_primitive(), capacity));
    return fit(viewport, spacing, target, preferred_small, min_small, max_small, full_count, 0, 0);
}

auto arrange_uncontained(Scalar viewport, Scalar spacing, ItemNumber count, Scalar target) -> Arrangement {
    const auto large =
        max(1ull, item_number(f64((viewport + spacing) / (target + spacing)).floor().to_primitive(), count));
    const auto remainder = viewport - Scalar(large) * (target + spacing);
    if (remainder <= 0 || large == count)
        return {target, 0, 0, large};
    auto medium = max(min(anchor_size, target), remainder * 1.5);
    if (medium > target * .85)
        medium = min(max(target * .85, remainder * 1.2), target);
    return {target, medium, 0, large, 1};
}
}

auto CarouselGeometry::Track::keyline(ItemNumber index, Scalar spacing, Scalar viewport) const -> Keyline {
    if (index == 0)
        return {min(start, Scalar(0)) - spacing - leading_anchor / 2, leading_anchor};

    auto edge = start;
    for (unsigned i = 0; i < before; ++i) {
        if (index == ItemNumber(i) + 1)
            return {edge + leading[i] / 2, leading[i]};
        edge += leading[i] + spacing;
    }
    if (index <= last_focal())
        return {edge + Scalar(index - first_focal()) * (focal_extent + spacing) + focal_extent / 2, focal_extent};
    edge += Scalar(focal_count) * (focal_extent + spacing);

    for (unsigned i = 0; i < after; ++i) {
        if (index == last_focal() + i + 1)
            return {edge + trailing[i] / 2, trailing[i]};
        edge += trailing[i] + spacing;
    }
    return {max(edge - spacing, viewport) + spacing + trailing_anchor / 2, trailing_anchor};
}

auto CarouselGeometry::blend(Scalar position) const -> Blend {
    if (!maximum)
        return {start_ + start_steps_, start_ + start_steps_, 0};

    const auto start_distance = start_distance_[start_steps_];
    const auto end_distance = end_distance_[end_steps_];
    if (start_distance + end_distance > maximum)
        return {start_ + start_steps_, end_ + end_steps_, bound(position / maximum, 0, 1)};

    auto distance = start_distance - position;
    const auto *tracks = start_;
    const auto *distances = start_distance_;
    auto steps = start_steps_;
    if (position > maximum - end_distance) {
        distance = end_distance - (maximum - position);
        tracks = end_;
        distances = end_distance_;
        steps = end_steps_;
    }
    if (distance <= 0 || steps == 0)
        return {start_, start_, 0};
    for (unsigned i = 1; i <= steps; ++i) {
        if (distance <= distances[i] || i == steps) {
            const auto width = distances[i] - distances[i - 1];
            const auto fraction = width ? bound((distance - distances[i - 1]) / width, 0, 1) : 1;
            return {tracks + i - 1, tracks + i, fraction};
        }
    }
    return {start_, start_, 0};
}

auto CarouselGeometry::logical_origin(Blend tracks) const -> Scalar {
    return mix(tracks.from->origin, tracks.to->origin, tracks.fraction);
}

auto CarouselGeometry::item(Index index, Scalar position) const -> CarouselItemGeometry {
    if (index >= count_ || item_extent <= 0)
        return {};
    position = bound(position, 0, maximum);
    const auto tracks = blend(position);
    const auto layout_step = stride();
    const auto keyline =
        (Scalar(index) * layout_step - position + item_extent / 2 - logical_origin(tracks)) / layout_step;
    const auto last = tracks.from->count() - 1;
    const auto blend_keyline = [&](ItemNumber slot) {
        const auto a = tracks.from->keyline(slot, spacing, viewport);
        if (tracks.from == tracks.to)
            return a;
        const auto b = tracks.to->keyline(slot, spacing, viewport);
        return Keyline{mix(a.center, b.center, tracks.fraction), mix(a.extent, b.extent, tracks.fraction)};
    };
    if (keyline <= 0 || keyline >= Scalar(last)) {
        const auto slot = keyline <= 0 ? 0ull : last;
        const auto edge = blend_keyline(slot);
        return {edge.center + (keyline - Scalar(slot)) * (edge.extent + spacing) - edge.extent / 2, edge.extent};
    }
    const auto before = static_cast<ItemNumber>(keyline);
    const auto fraction = keyline - Scalar(before);
    const auto a = blend_keyline(before);
    const auto b = blend_keyline(before + 1);
    const auto extent = mix(a.extent, b.extent, fraction);
    return {mix(a.center, b.center, fraction) - extent / 2, extent};
}

auto CarouselGeometry::snap(Index index) const -> Scalar {
    if (count_ <= 1 || !maximum || !index)
        return 0;
    if (index >= count_ - Index(1))
        return maximum;

    const auto start_distance = start_distance_[start_steps_];
    const auto end_distance = end_distance_[end_steps_];
    if (start_distance + end_distance > maximum)
        return maximum * (Scalar(index) / Scalar(count_ - 1));

    const auto from_end = count_ - 1 - index;
    if (from_end < end_steps_)
        return maximum - end_distance_[end_steps_ - from_end];
    if (index < start_steps_)
        return start_distance - start_distance_[start_steps_ - index];

    const auto &track = start_[0];
    const auto focal = track.origin + Scalar(track.first_focal()) * stride() - item_extent / 2;
    return bound(Scalar(index) * stride() - focal, start_distance, maximum - end_distance);
}

auto CarouselGeometry::nearest(Scalar position) const -> Index {
    if (count_ <= 1 || position <= 0 || !maximum)
        return 0;
    if (position >= maximum)
        return count_ - Index(1);

    auto low = Index(0);
    auto high = count_ - Index(1);
    while (high - low > 1) {
        const auto mid = low + (high - low) / Index(2);
        if (snap(mid) <= position)
            low = mid;
        else
            high = mid;
    }
    return position - snap(low) <= snap(high) - position ? low : high;
}

auto CarouselGeometry::visible_index(Scalar position, bool last) const -> Index {
    if (!count_ || item_extent <= 0)
        return 0;
    position = bound(position, 0, maximum);
    const auto tracks = blend(position);
    auto page = (position + logical_origin(tracks) - item_extent / 2) / stride();
    // Anchors bound the compact preview lanes. Keep one more slot around them for continuity.
    page = last ? f64(page).ceil().to_primitive() + Scalar(tracks.from->count()) : f64(page).floor().to_primitive() - 1;
    return Index(item_number(page, count_ - 1));
}

auto CarouselGeometry::first_candidate(Scalar position) const -> Index { return visible_index(position, false); }
auto CarouselGeometry::last_candidate(Scalar position) const -> Index { return visible_index(position, true); }

auto carousel_geometry(const CarouselOptions &options, Scalar viewport, Index count) -> CarouselGeometry {
    CarouselGeometry result;
    result.viewport = max(Scalar(0), viewport);
    result.count_ = count;
    if (!count || viewport <= 0)
        return result;

    result.spacing = min(options.item_spacing, viewport);
    const auto count_value = ItemNumber(count);
    const auto centered = options.variant == CarouselVariant::CenteredHero && count > 2;
    const auto multi = options.variant == CarouselVariant::MultiBrowse;
    const auto uncontained = options.variant == CarouselVariant::Uncontained;
    const auto full_screen = options.variant == CarouselVariant::FullScreen;
    const auto automatic_size = multi || uncontained ? min(Scalar(192), viewport) : viewport;
    const auto requested = options.preferred_item_size > 0 ? options.preferred_item_size : automatic_size;
    const auto target = bound(requested, min(Scalar(1), viewport), viewport);
    Arrangement arrangement;
    if (full_screen || count == 1) {
        arrangement = {uncontained ? target : viewport, 0, 0, 1};
    } else if (uncontained) {
        arrangement = arrange_uncontained(viewport, result.spacing, count_value, target);
    } else {
        arrangement = arrange_contained(options, viewport, result.spacing, count_value, target, centered, multi);
    }
    result.item_extent = arrangement.large;
    result.maximum = max(Scalar(0), result.stride() * Scalar(count_value - 1) + result.item_extent - viewport);
    if (!finite(result.maximum))
        return {};

    using Track = CarouselGeometry::Track;
    auto &base = result.start_[0];
    base.focal_count = arrangement.large_count;
    base.focal_extent = arrangement.large;
    base.leading_anchor = min(anchor_size, result.item_extent);
    base.trailing_anchor = base.leading_anchor;
    if (uncontained && arrangement.medium_count)
        base.leading_anchor = max(base.leading_anchor, arrangement.medium / 2);
    if (centered && arrangement.small_count == 2) {
        base.leading[base.before++] = arrangement.small;
        base.trailing[base.after++] = arrangement.small;
    } else {
        if (arrangement.medium_count)
            base.trailing[base.after++] = arrangement.medium;
        if (arrangement.small_count)
            base.trailing[base.after++] = arrangement.small;
    }

    const auto focal_origin = [&](const Track &track) {
        const auto first = track.first_focal();
        return track.keyline(first, result.spacing, viewport).center - Scalar(first) * result.stride();
    };
    base.origin = focal_origin(base);
    result.end_[0] = base;

    auto from = base;
    while (from.before) {
        const auto preview = from.leading[0];
        if (--from.before)
            from.leading[0] = from.leading[1];
        from.trailing[from.after++] = preview;
        from.origin = focal_origin(from);
        result.start_[++result.start_steps_] = from;
        result.start_distance_[result.start_steps_] = max(Scalar(0), from.origin - base.origin);
    }

    from = base;
    while (from.after) {
        const auto preview = from.trailing[--from.after];
        from.leading[from.before++] = preview;
        const auto end = from.keyline(from.last_focal(), result.spacing, viewport).center + result.item_extent / 2;
        if (!from.after)
            from.start += viewport - end;
        from.origin = focal_origin(from);
        result.end_[++result.end_steps_] = from;
        result.end_distance_[result.end_steps_] = max(Scalar(0), base.origin - from.origin);
    }

    // Padding shifts the displayed masks at the boundary. The underlying page stride and
    // unadjusted keylines stay fixed, so the gesture still follows the same layout coordinates.
    const auto apply_padding = [](Track &track, Scalar amount, bool leading) {
        auto smallest = track.focal_extent;
        for (unsigned i = 0; i < track.before; ++i)
            smallest = min(smallest, track.leading[i]);
        for (unsigned i = 0; i < track.after; ++i)
            smallest = min(smallest, track.trailing[i]);
        const auto slots = Scalar(track.count() - 2);
        const auto adjustment = min(amount / slots, smallest * .95);
        track.focal_extent -= adjustment;
        for (unsigned i = 0; i < track.before; ++i)
            track.leading[i] -= adjustment;
        for (unsigned i = 0; i < track.after; ++i)
            track.trailing[i] -= adjustment;
        if (leading)
            track.start += adjustment * slots;
        return adjustment * slots;
    };
    if (options.before_padding > 0) {
        if (result.start_steps_ == 0) {
            result.start_steps_ = 1;
            result.start_[1] = base;
        }
        const auto moved = apply_padding(result.start_[result.start_steps_], options.before_padding, true);
        result.start_distance_[result.start_steps_] = max(result.start_distance_[result.start_steps_], moved);
    }
    if (options.after_padding > 0) {
        if (result.end_steps_ == 0) {
            result.end_steps_ = 1;
            result.end_[1] = base;
        }
        const auto moved = apply_padding(result.end_[result.end_steps_], options.after_padding, false);
        result.end_distance_[result.end_steps_] = max(result.end_distance_[result.end_steps_], moved);
        if (!result.maximum)
            (void)apply_padding(result.start_[result.start_steps_], options.after_padding, false);
    }
    return result;
}
}
