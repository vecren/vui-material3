module vui.material3;
import :components.basics.surface;
import :components.basics.surface_frame;
import :styles.surface_context;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
auto surface(SurfaceArgs args) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto &options = args.options;
    const auto &border = options.border;
    compose::require(finite(options.shadow_elevation) && options.shadow_elevation >= 0 &&
                         options.shape.resolve({ 0, 0, 100, 100 }, options.right_to_left).valid() &&
                         (!border || (border->color.valid() && finite(border->width) && border->width >= 0)),
                     "invalid surface shape, shadow or border"_str, source);
    const auto theme = current_theme();
    const auto color = options.color ? *options.color : theme.colors.surface;
    const auto colors = detail::resolve_surface(context, theme.colors, color, options.tonal_elevation, options.content_color);
    auto body = args.content.compose(compose::Key { "surface-content"_str }, source);
    return surface_frame(colors.provide(rstd::move(body)), options.shape, colors.background, options.shadow_elevation,
                         border, options.right_to_left, source);
}
}
