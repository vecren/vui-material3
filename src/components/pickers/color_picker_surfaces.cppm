module vui.material3:components.pickers.color_picker_surfaces;
import :components.pickers.color_picker;

namespace vui::material3::color_picker_detail {
void draw_color_checker(Canvas &canvas, Rect bounds, Scalar tile);
auto make_rainbow_ring(Index resolution, Scalar inner_radius, Scalar outer_radius, bool clockwise) -> ImageData;
[[vui::compose]]
auto picker_grid(Argb value, ColorPickerChange changed, Scalar width, rstd::prelude::source_location source) -> Element;
[[vui::compose]]
auto picker_spectrum(Argb value, ColorPickerChange changed, Scalar width,
                     rstd::prelude::source_location source) -> Element;
}
