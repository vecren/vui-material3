module vui.material3:components.pickers.color_picker_surfaces;
import :components.pickers.color_picker;

namespace vui::material3::color_picker_detail {
[[vui::compose]]
auto picker_grid(Argb value, ColorPickerChange changed, Scalar width, rstd::prelude::source_location source) -> Element;
[[vui::compose]]
auto picker_spectrum(Argb value, ColorPickerChange changed, Scalar width,
                     rstd::prelude::source_location source) -> Element;
}
