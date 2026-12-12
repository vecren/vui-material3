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
    MotionRole hide_motion { MotionRole::FastEffects };
};

struct [[pmacro::derive("rstd::Clone")]] ModalBottomSheetArgs {
    BottomSheetValue value {};
    Action<void(BottomSheetValue)> on_value_change;
    BottomSheetOptions options;
    SheetModalOptions modal;
    Content sheet;
};

[[vui::compose]]
auto modal_bottom_sheet(ModalBottomSheetArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] BottomSheetScaffoldArgs {
    BottomSheetValue value {};
    Action<void(BottomSheetValue)> on_value_change;
    BottomSheetOptions options;
    Content sheet;
    Element body;
};

[[vui::compose]]
auto bottom_sheet_scaffold(BottomSheetScaffoldArgs args) -> Element;
}
