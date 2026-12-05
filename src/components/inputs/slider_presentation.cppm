module vui.material3:components.inputs.slider_presentation;
import :components.inputs.slider;

using vui::compose::Element;

namespace vui::material3 {
auto slider_presentation(Element control, const Theme &theme, const SliderOptions &options, const SliderStyle &style)
    -> Element;
auto range_slider_presentation(Element control, const Theme &theme, const RangeSliderOptions &options,
                               const SliderStyle &style) -> Element;
}
