module vui.material3;
import :components.popups.popup_surface;
import :components.basics.surface_frame;

using namespace rstd::prelude;
using namespace vui::compose;

namespace vui::material3 {
auto popup_surface(Element content, ShapeSpec shape, Color color, Scalar shadow_elevation, Option<BorderStroke> border,
                   bool right_to_left) -> Element {
    return compose::Stack { rstd::move(content) }.behavior(
        surface_paint(shape, color, shadow_elevation, rstd::move(border), right_to_left));
}
}
