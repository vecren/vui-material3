export module vui.material3:components.pickers.color_wheel_picker;
import :components.pickers.color_picker;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
struct ColorWheelPickerOptions {
    bool supports_alpha { true }, show_wheel { true };
    Scalar max_width { 360 };
    auto operator==(const ColorWheelPickerOptions &) const -> bool = default;
};

[[vui::compose]]
auto color_wheel_picker(Argb value, ColorPickerChange changed, ColorWheelPickerOptions options = {},
                        source_location source = source_location::current()) -> Element;

// The caller mounts the dialog while open and removes it on confirmation or dismissal.
[[vui::compose]]
auto color_wheel_picker_dialog(String title, Argb initial, ColorPickerChange confirmed, Action<void()> dismissed,
                               ColorWheelPickerOptions options = {}, source_location source = source_location::current())
    -> Element;

// Presents the dialog through the nearest color_picker_host.
[[vui::compose]]
auto color_wheel_picker_button(String title, Argb value, ColorPickerChange confirmed, ColorWheelPickerOptions options = {},
                               source_location source = source_location::current()) -> Element;
}
