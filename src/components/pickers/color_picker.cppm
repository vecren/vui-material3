export module vui.material3:components.pickers.color_picker;
import :components.popups.bottom_sheet;
import vui.material3.color;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
using ColorPickerChange = Action<void(Argb)>;

struct ColorPickerOptions {
    bool supports_alpha { true };
    Scalar max_width { 440 };
};

// Values are straight sRGB ARGB, including when alpha is zero.
struct [[pmacro::derive("rstd::Clone")]] ColorPickerArgs {
    Argb value;
    ColorPickerChange on_change;
    ColorPickerOptions options;
    Vec<Argb> recents;
};

[[vui::compose]]
auto color_picker(ColorPickerArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] ColorPickerSheetArgs {
    BottomSheetValue value;
    String title;
    Argb color;
    ColorPickerChange on_change;
    Action<void(BottomSheetValue)> on_value_change;
    ColorPickerOptions options;
    Vec<Argb> recents;
};

[[vui::compose]]
auto color_picker_sheet(ColorPickerSheetArgs args) -> Element;

// Mount outside scrolling content. The host presents overlays for its descendant picker buttons.
struct ColorPickerHostArgs {
    compose::Content content;
};

[[vui::compose]]
auto color_picker_host(ColorPickerHostArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] ColorWellArgs {
    String title;
    Argb value;
    ColorPickerChange on_change;
    ColorPickerOptions options;
};

[[vui::compose]]
auto color_well(ColorWellArgs args) -> Element;
}
