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
    OptionalButtonSlot selected_icon, unselected_icon, content;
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

struct [[pmacro::derive("rstd::Clone")]] SingleChoiceSegmentedButtonRowArgs {
    Vec<SegmentedButtonItem> items;
    Action<void(compose::Key)> on_selected;
    SegmentedButtonOptions options;
};

struct [[pmacro::derive("rstd::Clone")]] MultiChoiceSegmentedButtonRowArgs {
    Vec<SegmentedButtonItem> items;
    Action<void(compose::Key, bool)> on_selection_change;
    SegmentedButtonOptions options;
};

[[vui::compose]]
auto single_choice_segmented_button_row(SingleChoiceSegmentedButtonRowArgs args) -> Element;
[[vui::compose]]
auto multi_choice_segmented_button_row(MultiChoiceSegmentedButtonRowArgs args) -> Element;
} // namespace vui::material3

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::single_choice_segmented_button_row>;
