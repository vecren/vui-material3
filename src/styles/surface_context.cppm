module vui.material3:styles.surface_context;
import :styles.surface;

using namespace rstd::prelude;

namespace vui::material3::detail {
struct SurfaceContext {
    Color background, content;
    Scalar absolute_elevation;

    auto provide(compose::Element body) const -> compose::Element;
};

auto resolve_surface(compose::CompositionContext &context, const ColorScheme &scheme, Color color,
                     Scalar tonal_elevation, Option<Color> content_color = {}) -> SurfaceContext;
auto content_color_binding(Color color) -> compose::LocalBinding;
auto inherited_content_color(compose::CompositionContext &context, const ColorScheme &scheme) -> Color;
}
