module vui.material3.color;

using namespace rstd::prelude;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
auto rgb(Index hex) -> Color {
    return Color::from_srgba8(hex >> 16, (hex >> 8) & 0xff, hex & 0xff).unwrap();
}
} // namespace

// Baseline role values from AndroidX ColorLightTokens and ColorDarkTokens.
auto light_color_scheme() -> ColorScheme {
    static const ColorScheme colors{
        .primary = rgb(0x6750A4),
        .on_primary = rgb(0xFFFFFF),
        .primary_container = rgb(0xEADDFF),
        .on_primary_container = rgb(0x21005D),
        .inverse_primary = rgb(0xD0BCFF),
        .secondary = rgb(0x625B71),
        .on_secondary = rgb(0xFFFFFF),
        .secondary_container = rgb(0xE8DEF8),
        .on_secondary_container = rgb(0x1D192B),
        .tertiary = rgb(0x7D5260),
        .on_tertiary = rgb(0xFFFFFF),
        .tertiary_container = rgb(0xFFD8E4),
        .on_tertiary_container = rgb(0x31111D),
        .background = rgb(0xFEF7FF),
        .on_background = rgb(0x1D1B20),
        .surface = rgb(0xFEF7FF),
        .on_surface = rgb(0x1D1B20),
        .surface_variant = rgb(0xE7E0EC),
        .on_surface_variant = rgb(0x49454F),
        .surface_tint = rgb(0x6750A4),
        .inverse_surface = rgb(0x322F35),
        .inverse_on_surface = rgb(0xF5EFF7),
        .error = rgb(0xB3261E),
        .on_error = rgb(0xFFFFFF),
        .error_container = rgb(0xF9DEDC),
        .on_error_container = rgb(0x410E0B),
        .outline = rgb(0x79747E),
        .outline_variant = rgb(0xCAC4D0),
        .scrim = rgb(0x000000),
        .surface_bright = rgb(0xFEF7FF),
        .surface_dim = rgb(0xDED8E1),
        .surface_container = rgb(0xF3EDF7),
        .surface_container_high = rgb(0xECE6F0),
        .surface_container_highest = rgb(0xE6E0E9),
        .surface_container_low = rgb(0xF7F2FA),
        .surface_container_lowest = rgb(0xFFFFFF),
        .primary_fixed = rgb(0xEADDFF),
        .primary_fixed_dim = rgb(0xD0BCFF),
        .on_primary_fixed = rgb(0x21005D),
        .on_primary_fixed_variant = rgb(0x4F378B),
        .secondary_fixed = rgb(0xE8DEF8),
        .secondary_fixed_dim = rgb(0xCCC2DC),
        .on_secondary_fixed = rgb(0x1D192B),
        .on_secondary_fixed_variant = rgb(0x4A4458),
        .tertiary_fixed = rgb(0xFFD8E4),
        .tertiary_fixed_dim = rgb(0xEFB8C8),
        .on_tertiary_fixed = rgb(0x31111D),
        .on_tertiary_fixed_variant = rgb(0x633B48),
    };
    return colors;
}

auto dark_color_scheme() -> ColorScheme {
    static const ColorScheme colors{
        .primary = rgb(0xD0BCFF),
        .on_primary = rgb(0x381E72),
        .primary_container = rgb(0x4F378B),
        .on_primary_container = rgb(0xEADDFF),
        .inverse_primary = rgb(0x6750A4),
        .secondary = rgb(0xCCC2DC),
        .on_secondary = rgb(0x332D41),
        .secondary_container = rgb(0x4A4458),
        .on_secondary_container = rgb(0xE8DEF8),
        .tertiary = rgb(0xEFB8C8),
        .on_tertiary = rgb(0x492532),
        .tertiary_container = rgb(0x633B48),
        .on_tertiary_container = rgb(0xFFD8E4),
        .background = rgb(0x141218),
        .on_background = rgb(0xE6E0E9),
        .surface = rgb(0x141218),
        .on_surface = rgb(0xE6E0E9),
        .surface_variant = rgb(0x49454F),
        .on_surface_variant = rgb(0xCAC4D0),
        .surface_tint = rgb(0xD0BCFF),
        .inverse_surface = rgb(0xE6E0E9),
        .inverse_on_surface = rgb(0x322F35),
        .error = rgb(0xF2B8B5),
        .on_error = rgb(0x601410),
        .error_container = rgb(0x8C1D18),
        .on_error_container = rgb(0xF9DEDC),
        .outline = rgb(0x938F99),
        .outline_variant = rgb(0x49454F),
        .scrim = rgb(0x000000),
        .surface_bright = rgb(0x3B383E),
        .surface_dim = rgb(0x141218),
        .surface_container = rgb(0x211F26),
        .surface_container_high = rgb(0x2B2930),
        .surface_container_highest = rgb(0x36343B),
        .surface_container_low = rgb(0x1D1B20),
        .surface_container_lowest = rgb(0x0F0D13),
        .primary_fixed = rgb(0xEADDFF),
        .primary_fixed_dim = rgb(0xD0BCFF),
        .on_primary_fixed = rgb(0x21005D),
        .on_primary_fixed_variant = rgb(0x4F378B),
        .secondary_fixed = rgb(0xE8DEF8),
        .secondary_fixed_dim = rgb(0xCCC2DC),
        .on_secondary_fixed = rgb(0x1D192B),
        .on_secondary_fixed_variant = rgb(0x4A4458),
        .tertiary_fixed = rgb(0xFFD8E4),
        .tertiary_fixed_dim = rgb(0xEFB8C8),
        .on_tertiary_fixed = rgb(0x31111D),
        .on_tertiary_fixed_variant = rgb(0x633B48),
    };
    return colors;
}

auto expressive_light_color_scheme() -> ColorScheme {
    auto colors = light_color_scheme();
    colors.on_primary_container = rgb(0x4F378B);
    colors.on_secondary_container = rgb(0x4A4458);
    colors.on_tertiary_container = rgb(0x633B48);
    colors.on_error_container = rgb(0x8C1D18);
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
