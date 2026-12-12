module vui.material3:components.basics.surface_frame;
import :styles.surface;

using namespace rstd::prelude;

namespace vui::material3 {
auto surface_paint(ShapeSpec shape, Color color, Scalar shadow_elevation, Option<BorderStroke> border,
                   bool right_to_left) -> compose::BehaviorDeclaration;

auto surface_frame(compose::Element content, ShapeSpec shape, Color color, Scalar shadow_elevation,
                   Option<BorderStroke> border, bool right_to_left, rstd::source_location source) -> compose::Element;
}
