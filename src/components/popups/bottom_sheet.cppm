export module vui.material3:components.popups.bottom_sheet;
export import :components.popups.sheet_modal;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
enum class BottomSheetValue { Hidden,
                              PartiallyExpanded,
                              Expanded };

struct BottomSheetOptions {
    Scalar max_width { 640 }, peek_height { 56 };
    bool allow_partial { true }, show_drag_handle { true }, gestures_enabled { true };
    Option<Color> container_color;
    Option<ShapeSpec> shape;
    // Use full width when a capped sheet would leave less space on either side.
    Option<Scalar> wide_side_margin;
    Scalar top_margin {};
    // Scroll the whole panel when it overflows; vertical drags start anywhere on the panel.
    bool scroll_content {};
    // Let descendant scroll views hand off downward drag remainder. Ignored when scroll_content is true.
    bool nested_drag {};
    // Defaults to true for modal sheets and false for persistent sheets. The caller may still set Hidden.
    Option<bool> hide_on_drag;
};

[[vui::compose]]
auto modal_bottom_sheet(BottomSheetValue value, Content sheet, Action<void(BottomSheetValue)> on_value_change,
                        BottomSheetOptions options = {}, const SheetModalOptions &modal = {},
                        source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto bottom_sheet_scaffold(Element body, BottomSheetValue value, Content sheet,
                           Action<void(BottomSheetValue)> on_value_change, BottomSheetOptions options = {},
                           source_location source = source_location::current()) -> Element;
}
