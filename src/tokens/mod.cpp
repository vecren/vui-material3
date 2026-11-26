module vui.material3.tokens;
import vui.material3.tokens.foundation;

using namespace rstd::literals;
using rstd::cmp::min;
using rstd::swap;

namespace vui::material3 {
using namespace tokens;

auto ShapeSpec::resolve(Rect bounds, bool right_to_left) const -> Shape {
    if (kind != ShapeKind::RoundedRectangle) return Shape{bounds, {}, kind}.normalized();
    const auto radius = min(bounds.width, bounds.height) / 2;
    auto rounded = full_round ? CornerRadii{radius, radius, radius, radius} : radii;
    if (!(corners & 1)) rounded.top_left = 0;
    if (!(corners & 2)) rounded.top_right = 0;
    if (!(corners & 4)) rounded.bottom_right = 0;
    if (!(corners & 8)) rounded.bottom_left = 0;
    if (directional && right_to_left) {
        swap(rounded.top_left, rounded.top_right);
        swap(rounded.bottom_left, rounded.bottom_right);
    }
    return Shape::rounded_rect(bounds, rounded).normalized();
}

auto ShapeSpec::with_corners(unsigned mask) const -> ShapeSpec {
    auto shape = *this;
    if (shape.kind == ShapeKind::RoundedRectangle && !shape.directional) shape.directional = true;
    shape.corners &= mask;
    return shape;
}

Shapes::Shapes()
    : extra_small(ShapeTokens::CornerExtraSmall), small(ShapeTokens::CornerSmall),
      medium(ShapeTokens::CornerMedium), large(ShapeTokens::CornerLarge),
      large_increased(ShapeTokens::CornerLargeIncreased), extra_large(ShapeTokens::CornerExtraLarge),
      extra_large_increased(ShapeTokens::CornerExtraLargeIncreased),
      extra_extra_large(ShapeTokens::CornerExtraExtraLarge), full(ShapeTokens::CornerFull),
      none(ShapeTokens::CornerNone) {}

auto Shapes::get(ShapeRole role) const -> ShapeSpec {
    using enum ShapeRole;
    switch (role) {
    case CornerExtraExtraLarge: return extra_extra_large;
    case CornerExtraLarge: return extra_large;
    case CornerExtraLargeIncreased: return extra_large_increased;
    case CornerExtraLargeTop: return extra_large.with_corners(3);
    case CornerExtraSmall: return extra_small;
    case CornerExtraSmallTop: return extra_small.with_corners(3);
    case CornerFull: return full;
    case CornerLarge: return large;
    case CornerLargeEnd: return large.with_corners(6);
    case CornerLargeIncreased: return large_increased;
    case CornerLargeStart: return large.with_corners(9);
    case CornerLargeTop: return large.with_corners(3);
    case CornerMedium: return medium;
    case CornerSmall: return small;
    default: return none;
    }
}

FontFamilyName::FontFamilyName(ref<str> name) {
    if (name != "sans"_str) name_ = rstd::rc::make_rc<String>(String::make(name));
}

auto FontFamilyName::name() const -> ref<str> {
    return name_.get() ? name_->as_str() : "sans"_str;
}

auto TypographyStyle::format() const -> TextFormat {
    return TextFormatBuilder{}.family(family.name()).size(size).line_height(line_height)
        .line_height_alignment(TextLineHeightAlignment::Center).character_spacing(tracking).bold(weight >= 500).build();
}

Typography::Typography() {
    for (unsigned i = 0; i < unsigned(TypographyRole::Count); ++i) {
        const auto &style = TypographyTokens::ByRole[i];
        styles_[i] = {style.size, style.line_height, style.tracking, style.weight, FontFamilyName(style.family)};
    }
}

auto Typography::get(TypographyRole role) const -> TypographyStyle {
    const auto index = unsigned(role);
    return styles_[index < unsigned(TypographyRole::Count) ? index : unsigned(TypographyRole::LabelLarge)];
}

void Typography::set(TypographyRole role, TypographyStyle style) {
    if (unsigned(role) < unsigned(TypographyRole::Count)) styles_[unsigned(role)] = style;
}

auto CubicBezier::sample(Scalar progress) const -> Scalar {
    if (progress <= 0 || progress >= 1) return progress;
    auto at = [](Scalar time, Scalar first, Scalar second) {
        const auto complement = 1 - time;
        return 3 * complement * complement * time * first
            + 3 * complement * time * time * second + time * time * time;
    };
    Scalar low{}, high{1};
    for (unsigned i{}; i < 16; ++i) {
        const auto time = (low + high) / 2;
        if (at(time, x1, x2) < progress) low = time;
        else high = time;
    }
    return at((low + high) / 2, y1, y2);
}

auto SpringSpec::make(ScalarMotion initial, Scalar target) const -> Spring {
    return {initial, target, stiffness, 2 * damping_ratio * __builtin_sqrt(stiffness)};
}

auto MotionScheme::get(MotionRole role) const -> SpringSpec {
    using enum MotionRole;
    switch (role) {
    case DefaultSpatial: return default_spatial;
    case FastEffects: return fast_effects;
    case FastSpatial: return fast_spatial;
    case SlowEffects: return slow_effects;
    case SlowSpatial: return slow_spatial;
    default: return default_effects;
    }
}

auto MotionScheme::standard() -> MotionScheme {
    using namespace StandardMotionTokens;
    return {
        {SpringDefaultEffectsStiffness, SpringDefaultEffectsDamping},
        {SpringDefaultSpatialStiffness, SpringDefaultSpatialDamping},
        {SpringFastEffectsStiffness, SpringFastEffectsDamping},
        {SpringFastSpatialStiffness, SpringFastSpatialDamping},
        {SpringSlowEffectsStiffness, SpringSlowEffectsDamping},
        {SpringSlowSpatialStiffness, SpringSlowSpatialDamping},
    };
}

auto MotionScheme::expressive() -> MotionScheme {
    using namespace ExpressiveMotionTokens;
    return {
        {SpringDefaultEffectsStiffness, SpringDefaultEffectsDamping},
        {SpringDefaultSpatialStiffness, SpringDefaultSpatialDamping},
        {SpringFastEffectsStiffness, SpringFastEffectsDamping},
        {SpringFastSpatialStiffness, SpringFastSpatialDamping},
        {SpringSlowEffectsStiffness, SpringSlowEffectsDamping},
        {SpringSlowSpatialStiffness, SpringSlowSpatialDamping},
    };
}
} // namespace vui::material3
