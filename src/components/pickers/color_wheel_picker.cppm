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

struct ColorWheelPickerArgs {
    Argb value;
    ColorPickerChange on_change;
    ColorWheelPickerOptions options;
};

[[vui::compose]]
auto color_wheel_picker(ColorWheelPickerArgs args) -> Element;

// The caller mounts the dialog while open and removes it on confirmation or dismissal.
struct [[pmacro::derive("rstd::Clone")]] ColorWheelPickerDialogArgs {
    String title;
    Argb initial;
    ColorPickerChange on_confirm;
    Action<void()> on_dismiss_request;
    ColorWheelPickerOptions options;
};

[[vui::compose]]
auto color_wheel_picker_dialog(ColorWheelPickerDialogArgs args) -> Element;

// Presents the dialog through the nearest color_picker_host.
struct [[pmacro::derive("rstd::Clone")]] ColorWheelPickerButtonArgs {
    String title;
    Argb value;
    ColorPickerChange on_change;
    ColorWheelPickerOptions options;
};

[[vui::compose]]
auto color_wheel_picker_button(ColorWheelPickerButtonArgs args) -> Element;
}
