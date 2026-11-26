module vui.material3.color;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using rstd::cmp::min;

namespace vui::material3 {
using namespace tokens;
namespace {
auto argb(Index hex) -> Color {
    return Color::from_srgba8((hex >> 16) & 0xff, (hex >> 8) & 0xff, hex & 0xff, hex >> 24).unwrap();
}
constexpr auto color_member(ColorRole role) -> Color ColorScheme::* {
    switch (role) {
    case ColorRole::Primary: return &ColorScheme::primary;
    case ColorRole::OnPrimary: return &ColorScheme::on_primary;
    case ColorRole::PrimaryContainer: return &ColorScheme::primary_container;
    case ColorRole::OnPrimaryContainer: return &ColorScheme::on_primary_container;
    case ColorRole::InversePrimary: return &ColorScheme::inverse_primary;
    case ColorRole::Secondary: return &ColorScheme::secondary;
    case ColorRole::OnSecondary: return &ColorScheme::on_secondary;
    case ColorRole::SecondaryContainer: return &ColorScheme::secondary_container;
    case ColorRole::OnSecondaryContainer: return &ColorScheme::on_secondary_container;
    case ColorRole::Tertiary: return &ColorScheme::tertiary;
    case ColorRole::OnTertiary: return &ColorScheme::on_tertiary;
    case ColorRole::TertiaryContainer: return &ColorScheme::tertiary_container;
    case ColorRole::OnTertiaryContainer: return &ColorScheme::on_tertiary_container;
    case ColorRole::Background: return &ColorScheme::background;
    case ColorRole::OnBackground: return &ColorScheme::on_background;
    case ColorRole::Surface: return &ColorScheme::surface;
    case ColorRole::OnSurface: return &ColorScheme::on_surface;
    case ColorRole::SurfaceVariant: return &ColorScheme::surface_variant;
    case ColorRole::OnSurfaceVariant: return &ColorScheme::on_surface_variant;
    case ColorRole::SurfaceTint: return &ColorScheme::surface_tint;
    case ColorRole::InverseSurface: return &ColorScheme::inverse_surface;
    case ColorRole::InverseOnSurface: return &ColorScheme::inverse_on_surface;
    case ColorRole::Error: return &ColorScheme::error;
    case ColorRole::OnError: return &ColorScheme::on_error;
    case ColorRole::ErrorContainer: return &ColorScheme::error_container;
    case ColorRole::OnErrorContainer: return &ColorScheme::on_error_container;
    case ColorRole::Outline: return &ColorScheme::outline;
    case ColorRole::OutlineVariant: return &ColorScheme::outline_variant;
    case ColorRole::Scrim: return &ColorScheme::scrim;
    case ColorRole::SurfaceBright: return &ColorScheme::surface_bright;
    case ColorRole::SurfaceDim: return &ColorScheme::surface_dim;
    case ColorRole::SurfaceContainer: return &ColorScheme::surface_container;
    case ColorRole::SurfaceContainerHigh: return &ColorScheme::surface_container_high;
    case ColorRole::SurfaceContainerHighest: return &ColorScheme::surface_container_highest;
    case ColorRole::SurfaceContainerLow: return &ColorScheme::surface_container_low;
    case ColorRole::SurfaceContainerLowest: return &ColorScheme::surface_container_lowest;
    case ColorRole::PrimaryFixed: return &ColorScheme::primary_fixed;
    case ColorRole::PrimaryFixedDim: return &ColorScheme::primary_fixed_dim;
    case ColorRole::OnPrimaryFixed: return &ColorScheme::on_primary_fixed;
    case ColorRole::OnPrimaryFixedVariant: return &ColorScheme::on_primary_fixed_variant;
    case ColorRole::SecondaryFixed: return &ColorScheme::secondary_fixed;
    case ColorRole::SecondaryFixedDim: return &ColorScheme::secondary_fixed_dim;
    case ColorRole::OnSecondaryFixed: return &ColorScheme::on_secondary_fixed;
    case ColorRole::OnSecondaryFixedVariant: return &ColorScheme::on_secondary_fixed_variant;
    case ColorRole::TertiaryFixed: return &ColorScheme::tertiary_fixed;
    case ColorRole::TertiaryFixedDim: return &ColorScheme::tertiary_fixed_dim;
    case ColorRole::OnTertiaryFixed: return &ColorScheme::on_tertiary_fixed;
    case ColorRole::OnTertiaryFixedVariant: return &ColorScheme::on_tertiary_fixed_variant;
    case ColorRole::Count: break;
    }
    return nullptr;
}

static_assert([] {
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index)
        if (!color_member(ColorRole(index))) return false;
    return true;
}());

auto color_scheme(const Index (&values)[unsigned(ColorRole::Count)]) -> ColorScheme {
    ColorScheme scheme;
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index) {
        const auto member = color_member(ColorRole(index));
        scheme.*member = argb(values[index]);
    }
    return scheme;
}
} // namespace

auto ColorScheme::get(ColorRole role) const -> Color {
    const auto member = color_member(role);
    return member ? this->*member : Color{0, 0, 0, 0};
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
    colors.on_primary_container = argb(PaletteTokens::Primary30);
    colors.on_secondary_container = argb(PaletteTokens::Secondary30);
    colors.on_tertiary_container = argb(PaletteTokens::Tertiary30);
    colors.on_error_container = argb(PaletteTokens::Error30);
    return colors;
}

auto content_color_for(const ColorScheme &scheme, Color background) -> Option<Color> {
    struct Role {
        Color ColorScheme::*background;
        Color ColorScheme::*content;
    };
    static constexpr Role roles[]{
        {&ColorScheme::primary, &ColorScheme::on_primary},
        {&ColorScheme::secondary, &ColorScheme::on_secondary},
        {&ColorScheme::tertiary, &ColorScheme::on_tertiary},
        {&ColorScheme::background, &ColorScheme::on_background},
        {&ColorScheme::error, &ColorScheme::on_error},
        {&ColorScheme::primary_container, &ColorScheme::on_primary_container},
        {&ColorScheme::secondary_container, &ColorScheme::on_secondary_container},
        {&ColorScheme::tertiary_container, &ColorScheme::on_tertiary_container},
        {&ColorScheme::error_container, &ColorScheme::on_error_container},
        {&ColorScheme::inverse_surface, &ColorScheme::inverse_on_surface},
        {&ColorScheme::surface, &ColorScheme::on_surface},
        {&ColorScheme::surface_variant, &ColorScheme::on_surface_variant},
        {&ColorScheme::surface_bright, &ColorScheme::on_surface},
        {&ColorScheme::surface_container, &ColorScheme::on_surface},
        {&ColorScheme::surface_container_high, &ColorScheme::on_surface},
        {&ColorScheme::surface_container_highest, &ColorScheme::on_surface},
        {&ColorScheme::surface_container_low, &ColorScheme::on_surface},
        {&ColorScheme::surface_container_lowest, &ColorScheme::on_surface},
        {&ColorScheme::surface_dim, &ColorScheme::on_surface},
        {&ColorScheme::primary_fixed, &ColorScheme::on_primary_fixed},
        {&ColorScheme::primary_fixed_dim, &ColorScheme::on_primary_fixed},
        {&ColorScheme::secondary_fixed, &ColorScheme::on_secondary_fixed},
        {&ColorScheme::secondary_fixed_dim, &ColorScheme::on_secondary_fixed},
        {&ColorScheme::tertiary_fixed, &ColorScheme::on_tertiary_fixed},
        {&ColorScheme::tertiary_fixed_dim, &ColorScheme::on_tertiary_fixed},
    };
    for (auto role : roles) {
        if (background == scheme.*role.background)
            return Some(Color(scheme.*role.content));
    }
    return None();
}

auto surface_color_at_elevation(const ColorScheme &scheme, Scalar elevation) -> Color {
    const auto &surface = scheme.surface;
    const auto &tint = scheme.surface_tint;
    if (!finite(elevation) || elevation <= 0 || tint.a == 0)
        return surface;

    const auto alpha = min(1.0f, float((4.5 * __builtin_log1p(elevation) + 2) / 100));
    const auto remaining = 1 - alpha;
    return {
        (tint.r / tint.a) * alpha + surface.r * remaining,
        (tint.g / tint.a) * alpha + surface.g * remaining,
        (tint.b / tint.a) * alpha + surface.b * remaining,
        alpha + surface.a * remaining,
    };
}
} // namespace vui::material3
