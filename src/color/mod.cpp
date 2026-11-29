module vui.material3.color;
import :hct;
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

auto color_scheme(const Index (&values)[unsigned(ColorRole::Count)]) -> ColorScheme {
    ColorScheme scheme;
    for (unsigned index = 0; index < unsigned(ColorRole::Count); ++index) {
        const auto member = color_member(ColorRole(index));
        scheme.*member = argb(values[index]);
    }
    return scheme;
}

// Standard-contrast tones from Material Components utilities (ca5b9e4).
enum class Palette { Primary, Secondary, Tertiary, Neutral, NeutralVariant, Error };
struct Tone {
    ColorRole role;
    Palette palette;
    int light, dark;
    int mono_light{-1}, mono_dark{-1};

    auto value(SeedColorSchemeOptions options) const -> int {
        const auto mono = options.dark ? mono_dark : mono_light;
        if (options.variant == ColorSchemeVariant::Monochrome && mono >= 0)
            return mono;
        return options.dark ? dark : light;
    }
};

constexpr Tone tones[]{
    {ColorRole::Primary, Palette::Primary, 40, 80, 0, 100},
    {ColorRole::OnPrimary, Palette::Primary, 100, 20, 90, 10},
    {ColorRole::PrimaryContainer, Palette::Primary, 90, 30, 25, 85},
    {ColorRole::OnPrimaryContainer, Palette::Primary, 30, 90, 100, 0},
    {ColorRole::InversePrimary, Palette::Primary, 80, 40},
    {ColorRole::Secondary, Palette::Secondary, 40, 80},
    {ColorRole::OnSecondary, Palette::Secondary, 100, 20, 100, 10},
    {ColorRole::SecondaryContainer, Palette::Secondary, 90, 30, 85, 30},
    {ColorRole::OnSecondaryContainer, Palette::Secondary, 30, 90, 10, 90},
    {ColorRole::Tertiary, Palette::Tertiary, 40, 80, 25, 90},
    {ColorRole::OnTertiary, Palette::Tertiary, 100, 20, 90, 10},
    {ColorRole::TertiaryContainer, Palette::Tertiary, 90, 30, 49, 60},
    {ColorRole::OnTertiaryContainer, Palette::Tertiary, 30, 90, 100, 0},
    {ColorRole::Background, Palette::Neutral, 98, 6},
    {ColorRole::OnBackground, Palette::Neutral, 10, 90},
    {ColorRole::Surface, Palette::Neutral, 98, 6},
    {ColorRole::OnSurface, Palette::Neutral, 10, 90},
    {ColorRole::SurfaceVariant, Palette::NeutralVariant, 90, 30},
    {ColorRole::OnSurfaceVariant, Palette::NeutralVariant, 30, 80},
    {ColorRole::SurfaceTint, Palette::Primary, 40, 80},
    {ColorRole::InverseSurface, Palette::Neutral, 20, 90},
    {ColorRole::InverseOnSurface, Palette::Neutral, 95, 20},
    {ColorRole::Error, Palette::Error, 40, 80},
    {ColorRole::OnError, Palette::Error, 100, 20},
    {ColorRole::ErrorContainer, Palette::Error, 90, 30},
    {ColorRole::OnErrorContainer, Palette::Error, 30, 90, 10, 90},
    {ColorRole::Outline, Palette::NeutralVariant, 50, 60},
    {ColorRole::OutlineVariant, Palette::NeutralVariant, 80, 30},
    {ColorRole::Scrim, Palette::Neutral, 0, 0},
    {ColorRole::SurfaceBright, Palette::Neutral, 98, 24},
    {ColorRole::SurfaceDim, Palette::Neutral, 87, 6},
    {ColorRole::SurfaceContainer, Palette::Neutral, 94, 12},
    {ColorRole::SurfaceContainerHigh, Palette::Neutral, 92, 17},
    {ColorRole::SurfaceContainerHighest, Palette::Neutral, 90, 22},
    {ColorRole::SurfaceContainerLow, Palette::Neutral, 96, 10},
    {ColorRole::SurfaceContainerLowest, Palette::Neutral, 100, 4},
    {ColorRole::PrimaryFixed, Palette::Primary, 90, 90, 40, 40},
    {ColorRole::PrimaryFixedDim, Palette::Primary, 80, 80, 30, 30},
    {ColorRole::OnPrimaryFixed, Palette::Primary, 10, 10, 100, 100},
    {ColorRole::OnPrimaryFixedVariant, Palette::Primary, 30, 30, 90, 90},
    {ColorRole::SecondaryFixed, Palette::Secondary, 90, 90, 80, 80},
    {ColorRole::SecondaryFixedDim, Palette::Secondary, 80, 80, 70, 70},
    {ColorRole::OnSecondaryFixed, Palette::Secondary, 10, 10},
    {ColorRole::OnSecondaryFixedVariant, Palette::Secondary, 30, 30, 25, 25},
    {ColorRole::TertiaryFixed, Palette::Tertiary, 90, 90, 40, 40},
    {ColorRole::TertiaryFixedDim, Palette::Tertiary, 80, 80, 30, 30},
    {ColorRole::OnTertiaryFixed, Palette::Tertiary, 10, 10, 100, 100},
    {ColorRole::OnTertiaryFixedVariant, Palette::Tertiary, 30, 30, 90, 90},
};
static_assert(sizeof(tones) / sizeof(Tone) == unsigned(ColorRole::Count));

struct TonalPalette {
    double hue, chroma;
};
struct Palettes {
    TonalPalette primary, secondary, tertiary, neutral, neutral_variant;
    TonalPalette error{25, 84};

    auto get(Palette palette) const -> TonalPalette {
        switch (palette) {
        case Palette::Primary:
            return primary;
        case Palette::Secondary:
            return secondary;
        case Palette::Tertiary:
            return tertiary;
        case Palette::Neutral:
            return neutral;
        case Palette::NeutralVariant:
            return neutral_variant;
        case Palette::Error:
            return error;
        }
        return {};
    }
};

template <unsigned N>
auto rotate(double hue, const double (&boundaries)[N], const double (&rotations)[N - 1]) -> double {
    for (unsigned i = 0; i + 1 < N; ++i)
        if (boundaries[i] < hue && hue < boundaries[i + 1])
            return hue + rotations[i];
    return hue;
}

auto palettes_for(double hue, ColorSchemeVariant variant) -> Palettes {
    switch (variant) {
    case ColorSchemeVariant::TonalSpot:
        return {{hue, 36}, {hue, 16}, {hue + 60, 24}, {hue, 6}, {hue, 8}};
    case ColorSchemeVariant::Neutral:
        return {{hue, 12}, {hue, 8}, {hue, 16}, {hue, 2}, {hue, 2}};
    case ColorSchemeVariant::Vibrant: {
        constexpr double boundaries[]{0, 41, 61, 101, 131, 181, 251, 301, 360};
        constexpr double secondary[]{18, 15, 10, 12, 15, 18, 15, 12};
        constexpr double tertiary[]{35, 30, 20, 25, 30, 35, 30, 25};
        return {{hue, 200},
                {rotate(hue, boundaries, secondary), 24},
                {rotate(hue, boundaries, tertiary), 32},
                {hue, 10},
                {hue, 12}};
    }
    case ColorSchemeVariant::Expressive: {
        constexpr double boundaries[]{0, 21, 51, 121, 151, 191, 271, 321, 360};
        constexpr double secondary[]{45, 95, 45, 20, 45, 90, 45, 45};
        constexpr double tertiary[]{120, 120, 20, 45, 20, 15, 20, 120};
        return {{hue + 240, 40},
                {rotate(hue, boundaries, secondary), 24},
                {rotate(hue, boundaries, tertiary), 32},
                {hue + 15, 8},
                {hue + 15, 12}};
    }
    case ColorSchemeVariant::Monochrome:
        return {{hue, 0}, {hue, 0}, {hue, 0}, {hue, 0}, {hue, 0}};
    case ColorSchemeVariant::Rainbow:
        return {{hue, 48}, {hue, 16}, {hue + 60, 24}, {hue, 0}, {hue, 0}};
    case ColorSchemeVariant::FruitSalad:
        return {{hue - 50, 48}, {hue - 50, 36}, {hue, 36}, {hue, 10}, {hue, 16}};
    }
    return {};
}
} // namespace

auto ColorScheme::get(ColorRole role) const -> Color {
    const auto member = color_member(role);
    return member ? this->*member : Color{0, 0, 0, 0};
}

auto color_scheme_from_seed(Color seed, SeedColorSchemeOptions options) -> Result<ColorScheme, UiError> {
    if (!seed.valid() || seed.a != 1 || unsigned(options.variant) > unsigned(ColorSchemeVariant::FruitSalad))
        return Err(UiError::InvalidValue);
    const auto palettes = palettes_for(hct::seed_hue(seed), options.variant);
    ColorScheme colors;
    for (const auto &tone : tones) {
        const auto palette = palettes.get(tone.palette);
        colors.*color_member(tone.role) = argb(hct::solve(palette.hue, palette.chroma, tone.value(options)));
    }
    return Ok(colors);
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
