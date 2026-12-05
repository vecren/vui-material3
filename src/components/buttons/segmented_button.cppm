export module vui.material3:components.buttons.segmented_button;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] SegmentedButtonItem {
    compose::Key key;
    String label;
    bool selected {}, enabled { true };
    Option<ButtonSlot> selected_icon, unselected_icon, content;
    Option<ButtonShape> shape;
    Option<ButtonInteractionSource> interaction_source;
};

struct SegmentedButtonOptions {
    bool right_to_left {}, show_default_icon { true };
    Option<ButtonStyle> selected_style, unselected_style;
    Option<ButtonShape> shape;
    Option<Scalar> overlap;
    ButtonIndication indication;
    Option<ButtonSize> size;
    bool equal_widths { true };
};

[[vui::compose]]
auto single_choice_segmented_button_row(Vec<SegmentedButtonItem> items, Action<void(compose::Key)> on_selected,
                                        SegmentedButtonOptions options = {},
                                        source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto multi_choice_segmented_button_row(Vec<SegmentedButtonItem> items,
                                       Action<void(compose::Key, bool)> on_selection_change,
                                       SegmentedButtonOptions options = {},
                                       source_location source = source_location::current()) -> Element;
} // namespace vui::material3
