export module vui.material3.color;
export import vui;
export import vui.material3.tokens.roles;

using namespace rstd::prelude;

export namespace vui::material3 {
struct ColorScheme {
    Color primary;
    Color on_primary;
    Color primary_container;
    Color on_primary_container;
    Color inverse_primary;

    Color secondary;
    Color on_secondary;
    Color secondary_container;
    Color on_secondary_container;

    Color tertiary;
    Color on_tertiary;
    Color tertiary_container;
    Color on_tertiary_container;

    Color background;
    Color on_background;
    Color surface;
    Color on_surface;
    Color surface_variant;
    Color on_surface_variant;
    Color surface_tint;
    Color inverse_surface;
    Color inverse_on_surface;

    Color error;
    Color on_error;
    Color error_container;
    Color on_error_container;

    Color outline;
    Color outline_variant;
    Color scrim;
    Color surface_bright;
    Color surface_dim;
    Color surface_container;
    Color surface_container_high;
    Color surface_container_highest;
    Color surface_container_low;
    Color surface_container_lowest;

    Color primary_fixed;
    Color primary_fixed_dim;
    Color on_primary_fixed;
    Color on_primary_fixed_variant;

    Color secondary_fixed;
    Color secondary_fixed_dim;
    Color on_secondary_fixed;
    Color on_secondary_fixed_variant;

    Color tertiary_fixed;
    Color tertiary_fixed_dim;
    Color on_tertiary_fixed;
    Color on_tertiary_fixed_variant;
    Color shadow;

    auto get(ColorRole role) const -> Color;

    friend auto operator==(const ColorScheme &, const ColorScheme &) -> bool = default;
};

enum class ColorSchemeVariant { TonalSpot, Neutral, Vibrant, Expressive, Monochrome, Rainbow, FruitSalad };

struct SeedColorSchemeOptions {
    ColorSchemeVariant variant{ColorSchemeVariant::TonalSpot};
    bool dark{};
};

// Resolves the standard-contrast palette from an opaque sRGB seed.
auto color_scheme_from_seed(Color seed, SeedColorSchemeOptions options = {}) -> Result<ColorScheme, UiError>;
auto light_color_scheme() -> ColorScheme;
auto dark_color_scheme() -> ColorScheme;
auto expressive_light_color_scheme() -> ColorScheme;
auto content_color_for(const ColorScheme &scheme, Color background) -> Option<Color>;
auto surface_color_at_elevation(const ColorScheme &scheme, Scalar elevation) -> Color;
} // namespace vui::material3
