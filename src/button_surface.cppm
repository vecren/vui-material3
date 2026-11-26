module vui.material3:button_surface;
import :button;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
auto button_surface(Element content, ClickAction clicked, ButtonStyle style, ButtonShapes shapes, MotionScheme motion,
                    const ButtonOptions &options, source_location source) -> Element;
}
