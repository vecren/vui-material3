module vui.material3:popup_surface;
import :button;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
auto popup_surface(Element content, ShapeSpec shape, Color color, Scalar shadow_elevation,
                   Option<ButtonBorder> border = {}) -> Element;
}
