module vui.material3:components.popups.popup_surface;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
auto popup_surface(Element content, ShapeSpec shape, Color color, Scalar shadow_elevation,
                   Option<ButtonBorder> border = {}, bool right_to_left = false) -> Element;
}
