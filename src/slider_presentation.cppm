module vui.material3:slider_presentation;
import :slider;

using vui::compose::Element;

namespace vui::material3 {
auto slider_presentation(Element control, const Theme &theme, const SliderOptions &options, const SliderStyle &style)
    -> Element;
}
