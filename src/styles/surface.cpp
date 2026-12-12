module vui.material3;
import :styles.surface;
import :styles.surface_context;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
const CompositionLocal<StableValue<Option<Color>>> local_content_color { StableValue { None<Color>() } };
const CompositionLocal<StableValue<Scalar>> local_elevation { StableValue { Scalar(0) } };
const CompositionLocal<StableValue<bool>> local_tonal_enabled { StableValue { true } };
}

auto current_content_color() -> Color {
    const auto color = read(local_content_color).value;
    return color ? *color : current_theme().colors.on_surface;
}

auto current_absolute_tonal_elevation() -> Scalar { return read(local_elevation).value; }

auto with_tonal_elevation_enabled(bool enabled, compose::Content content) -> Element {
    return provide({ local_tonal_enabled.provides(StableValue { enabled }) }, rstd::move(content));
}

namespace detail {
auto content_color_binding(Color color) -> LocalBinding {
    return local_content_color.provides(StableValue { Some(color) });
}

auto inherited_content_color(CompositionContext &context, const ColorScheme &scheme) -> Color {
    return require(context.read(local_content_color)).owned().value.unwrap_or(scheme.on_surface);
}

auto resolve_surface(CompositionContext &context, const ColorScheme &scheme, Color color,
                     Scalar tonal_elevation, Option<Color> content_color) -> SurfaceContext {
    const auto absolute = require(context.read(local_elevation)).owned().value + tonal_elevation;
    require(finite(absolute) && tonal_elevation >= 0, "invalid surface tonal elevation"_str, context.source());
    if (!content_color)
        content_color = content_color_for(scheme, color);
    const auto foreground = content_color ? *content_color : inherited_content_color(context, scheme);
    require(color.valid() && foreground.valid(), "invalid surface colors"_str, context.source());
    if (color == scheme.surface && absolute > 0 && require(context.read(local_tonal_enabled)).owned().value)
        color = surface_color_at_elevation(scheme, absolute);
    return { color, foreground, absolute };
}

auto SurfaceContext::provide(Element body) const -> Element {
    return compose::provide({ content_color_binding(content), local_elevation.provides(StableValue { absolute_elevation }) },
                            rstd::move(body));
}
}
}
