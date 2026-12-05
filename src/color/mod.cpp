module;
#include <rstd/macro.hpp>

module vui.material3.color;
import :dynamic_scheme;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
using namespace tokens;
namespace {
constexpr auto color_member(ColorRole role) -> Color ColorScheme::* {
    switch (role) {
    case ColorRole::Primary:
        return &ColorScheme::primary;
    case ColorRole::OnPrimary:
        return &ColorScheme::on_primary;
    case ColorRole::PrimaryContainer:
        return &ColorScheme::primary_container;
    case ColorRole::OnPrimaryContainer:
        return &ColorScheme::on_primary_container;
    case ColorRole::InversePrimary:
        return &ColorScheme::inverse_primary;
    case ColorRole::Secondary:
        return &ColorScheme::secondary;
    case ColorRole::OnSecondary:
        return &ColorScheme::on_secondary;
    case ColorRole::SecondaryContainer:
        return &ColorScheme::secondary_container;
    case ColorRole::OnSecondaryContainer:
        return &ColorScheme::on_secondary_container;
    case ColorRole::Tertiary:
        return &ColorScheme::tertiary;
    case ColorRole::OnTertiary:
        return &ColorScheme::on_tertiary;
    case ColorRole::TertiaryContainer:
        return &ColorScheme::tertiary_container;
    case ColorRole::OnTertiaryContainer:
        return &ColorScheme::on_tertiary_container;
    case ColorRole::Background:
        return &ColorScheme::background;
    case ColorRole::OnBackground:
        return &ColorScheme::on_background;
    case ColorRole::Surface:
        return &ColorScheme::surface;
    case ColorRole::OnSurface:
        return &ColorScheme::on_surface;
    case ColorRole::SurfaceVariant:
        return &ColorScheme::surface_variant;
    case ColorRole::OnSurfaceVariant:
        return &ColorScheme::on_surface_variant;
    case ColorRole::SurfaceTint:
        return &ColorScheme::surface_tint;
    case ColorRole::InverseSurface:
        return &ColorScheme::inverse_surface;
    case ColorRole::InverseOnSurface:
        return &ColorScheme::inverse_on_surface;
    case ColorRole::Error:
        return &ColorScheme::error;
    case ColorRole::OnError:
        return &ColorScheme::on_error;
    case ColorRole::ErrorContainer:
        return &ColorScheme::error_container;
    case ColorRole::OnErrorContainer:
        return &ColorScheme::on_error_container;
    case ColorRole::Outline:
        return &ColorScheme::outline;
    case ColorRole::OutlineVariant:
        return &ColorScheme::outline_variant;
    case ColorRole::Scrim:
        return &ColorScheme::scrim;
    case ColorRole::SurfaceBright:
        return &ColorScheme::surface_bright;
    case ColorRole::SurfaceDim:
        return &ColorScheme::surface_dim;
    case ColorRole::SurfaceContainer:
        return &ColorScheme::surface_container;
    case ColorRole::SurfaceContainerHigh:
        return &ColorScheme::surface_container_high;
    case ColorRole::SurfaceContainerHighest:
        return &ColorScheme::surface_container_highest;
    case ColorRole::SurfaceContainerLow:
        return &ColorScheme::surface_container_low;
    case ColorRole::SurfaceContainerLowest:
        return &ColorScheme::surface_container_lowest;
    case ColorRole::PrimaryFixed:
        return &ColorScheme::primary_fixed;
    case ColorRole::PrimaryFixedDim:
        return &ColorScheme::primary_fixed_dim;
    case ColorRole::OnPrimaryFixed:
        return &ColorScheme::on_primary_fixed;
    case ColorRole::OnPrimaryFixedVariant:
        return &ColorScheme::on_primary_fixed_variant;
    case ColorRole::SecondaryFixed:
        return &ColorScheme::secondary_fixed;
    case ColorRole::SecondaryFixedDim:
        return &ColorScheme::secondary_fixed_dim;
    case ColorRole::OnSecondaryFixed:
        return &ColorScheme::on_secondary_fixed;
    case ColorRole::OnSecondaryFixedVariant:
        return &ColorScheme::on_secondary_fixed_variant;
    case ColorRole::TertiaryFixed:
        return &ColorScheme::tertiary_fixed;
    case ColorRole::TertiaryFixedDim:
        return &ColorScheme::tertiary_fixed_dim;
    case ColorRole::OnTertiaryFixed:
        return &ColorScheme::on_tertiary_fixed;
    case ColorRole::OnTertiaryFixedVariant:
        return &ColorScheme::on_tertiary_fixed_variant;
    case ColorRole::Count:
        break;
    }
    return nullptr;
}

static_assert([] {
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index)
        if (!color_member(ColorRole(index)))
            return false;
    return true;
}());

template <typename PackedColor>
auto color_scheme(const PackedColor (&values)[unsigned(ColorRole::Count)], Argb shadow = 0xff000000_u32)
    -> ColorScheme {
    ColorScheme scheme;
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index) {
        const auto member = color_member(ColorRole(index));
        scheme.*member = color_from_argb(Argb(values[index]));
    }
    scheme.shadow = color_from_argb(shadow);
    return scheme;
}

} // namespace

auto ColorScheme::get(ColorRole role) const -> Color {
    const auto member = color_member(role);
    return member ? this->*member : Color { 0, 0, 0, 0 };
}

auto color_scheme_from_seed(Color seed, SeedColorSchemeOptions options) -> Result<ColorScheme, UiError> {
    if (seed.a != 1 || !options.contrast_level.is_finite() || options.contrast_level < -1_f64 ||
        options.contrast_level > 1_f64 || unsigned(options.variant) > unsigned(ColorSchemeVariant::Content))
        return Err(UiError::InvalidValue);

    const auto argb = rstd_try(argb_from_color(seed));
    const auto source = Hct::from_argb(argb);
    const auto resolved = resolve_dynamic_scheme(source, scheme_palettes(source, options.variant), options);
    return Ok(color_scheme(resolved.roles, resolved.shadow));
}

auto light_color_scheme() -> ColorScheme {
    static const auto colors = color_scheme(ColorLightTokens::ByRole);
    return colors;
}

auto dark_color_scheme() -> ColorScheme {
    static const auto colors = color_scheme(ColorDarkTokens::ByRole);
    return colors;
}

auto expressive_light_color_scheme() -> ColorScheme {
    auto colors = light_color_scheme();
    colors.on_primary_container = color_from_argb(Argb(PaletteTokens::Primary30));
    colors.on_secondary_container = color_from_argb(Argb(PaletteTokens::Secondary30));
    colors.on_tertiary_container = color_from_argb(Argb(PaletteTokens::Tertiary30));
    colors.on_error_container = color_from_argb(Argb(PaletteTokens::Error30));
    return colors;
}

auto interpolate_color_scheme(const ColorScheme &from, const ColorScheme &to, Scalar amount) -> ColorScheme {
    if (f64(amount).is_nan() || amount <= 0)
        return from;
    if (amount >= 1)
        return to;

    const auto lerp = [amount, remaining = 1 - amount](Color a, Color b) -> Color {
        return { float(remaining * a.r + amount * b.r), float(remaining * a.g + amount * b.g), float(remaining * a.b + amount * b.b), float(remaining * a.a + amount * b.a) };
    };
    ColorScheme scheme;
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index) {
        const auto member = color_member(ColorRole(index));
        scheme.*member = lerp(from.*member, to.*member);
    }
    scheme.shadow = lerp(from.shadow, to.shadow);
    return scheme;
}

namespace {
struct ContentRole {
    ColorRole background;
    ColorRole content;
};

constexpr ContentRole content_roles[] {
    { ColorRole::Primary, ColorRole::OnPrimary },
    { ColorRole::Secondary, ColorRole::OnSecondary },
    { ColorRole::Tertiary, ColorRole::OnTertiary },
    { ColorRole::Background, ColorRole::OnBackground },
    { ColorRole::Error, ColorRole::OnError },
    { ColorRole::PrimaryContainer, ColorRole::OnPrimaryContainer },
    { ColorRole::SecondaryContainer, ColorRole::OnSecondaryContainer },
    { ColorRole::TertiaryContainer, ColorRole::OnTertiaryContainer },
    { ColorRole::ErrorContainer, ColorRole::OnErrorContainer },
    { ColorRole::InverseSurface, ColorRole::InverseOnSurface },
    { ColorRole::Surface, ColorRole::OnSurface },
    { ColorRole::SurfaceVariant, ColorRole::OnSurfaceVariant },
    { ColorRole::SurfaceBright, ColorRole::OnSurface },
    { ColorRole::SurfaceContainer, ColorRole::OnSurface },
    { ColorRole::SurfaceContainerHigh, ColorRole::OnSurface },
    { ColorRole::SurfaceContainerHighest, ColorRole::OnSurface },
    { ColorRole::SurfaceContainerLow, ColorRole::OnSurface },
    { ColorRole::SurfaceContainerLowest, ColorRole::OnSurface },
    { ColorRole::SurfaceDim, ColorRole::OnSurface },
    { ColorRole::PrimaryFixed, ColorRole::OnPrimaryFixed },
    { ColorRole::PrimaryFixedDim, ColorRole::OnPrimaryFixed },
    { ColorRole::SecondaryFixed, ColorRole::OnSecondaryFixed },
    { ColorRole::SecondaryFixedDim, ColorRole::OnSecondaryFixed },
    { ColorRole::TertiaryFixed, ColorRole::OnTertiaryFixed },
    { ColorRole::TertiaryFixedDim, ColorRole::OnTertiaryFixed },
};
} // namespace

auto content_color_for(const ColorScheme &scheme, ColorRole background) -> Option<Color> {
    for (const auto &role : content_roles)
        if (background == role.background)
            return Some(scheme.get(role.content));
    return None();
}

auto content_color_for(const ColorScheme &scheme, Color background) -> Option<Color> {
    for (const auto &role : content_roles)
        if (background == scheme.get(role.background))
            return Some(scheme.get(role.content));
    return None();
}

auto surface_color_at_elevation(const ColorScheme &scheme, Scalar elevation) -> Color {
    const auto &surface = scheme.surface;
    const auto &tint = scheme.surface_tint;
    const auto level = f64(elevation);
    const auto tint_alpha = f32(tint.a);
    if (!level.is_finite() || level <= 0_f64 || tint_alpha == 0_f32)
        return surface;

    const auto alpha = rstd::cmp::min(1_f32, ((4.5_f64 * level.ln_1p() + 2_f64) / 100_f64).as_cast<f32>());
    const auto remaining = 1_f32 - alpha;
    return {
        ((f32(tint.r) / tint_alpha) * alpha + f32(surface.r) * remaining).to_primitive(),
        ((f32(tint.g) / tint_alpha) * alpha + f32(surface.g) * remaining).to_primitive(),
        ((f32(tint.b) / tint_alpha) * alpha + f32(surface.b) * remaining).to_primitive(),
        (alpha + f32(surface.a) * remaining).to_primitive(),
    };
}
} // namespace vui::material3
