module vui.material3:components.pickers.color_picker_slider;
import :components.inputs.slider;
import vui.material3.color;

using namespace rstd::prelude;

namespace vui::material3::color_picker_detail {
enum class ColorPickerTrack { Channel,
                              Hue,
                              Alpha };

struct ColorPickerSliderColors {
    Argb low, high, thumb;
    ColorPickerTrack track { ColorPickerTrack::Channel };
};

[[vui::compose]]
auto picker_slider(String label, Scalar value, ValueAction changed, vui::SliderOptions input,
                   Scalar width, ColorPickerSliderColors colors,
                   source_location source = source_location::current()) -> Element;
}
