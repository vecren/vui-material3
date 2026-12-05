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
[[vui::compose]]
auto color_picker(Argb value, ColorPickerChange changed, ColorPickerOptions options = {}, Vec<Argb> recents = {},
                  source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto color_picker_sheet(BottomSheetValue value, String title, Argb color, ColorPickerChange changed,
                        Action<void(BottomSheetValue)> set_value, ColorPickerOptions options = {},
                        Vec<Argb> recents = {}, source_location source = source_location::current()) -> Element;

// Mount outside scrolling content. The host presents overlays for its descendant picker buttons.
[[vui::compose]]
auto color_picker_host(compose::Content body, source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto color_well(String title, Argb value, ColorPickerChange changed, ColorPickerOptions options = {},
                source_location source = source_location::current()) -> Element;
}
