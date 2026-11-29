export module vui.material3:selection_control;
import :button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class CheckboxState { Unchecked, Checked, Indeterminate };

struct CheckboxStateColors {
    Color box, outline, mark;
    friend auto operator==(const CheckboxStateColors &, const CheckboxStateColors &) -> bool = default;
};

struct CheckboxColors {
    CheckboxStateColors unchecked, checked, indeterminate;
    CheckboxStateColors disabled_unchecked, disabled_checked, disabled_indeterminate;
};

struct CheckboxOptions {
    bool enabled{true}, error{};
    Option<CheckboxColors> colors;
    Scalar checkmark_stroke{2}, outline_stroke{2};
    Option<ButtonInteractionSource> interaction_source;
};

auto checkbox_colors(const Theme &theme, bool error = false) -> CheckboxColors;
auto checkbox(ref<str> label, bool checked, Action<void(bool)> on_change, CheckboxOptions options = {},
              source_location source = source_location::current()) -> ComposeResult<Element>;
auto checkbox(bool checked, CheckboxOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto tri_state_checkbox(ref<str> label, CheckboxState state, ClickAction clicked, CheckboxOptions options = {},
                        source_location source = source_location::current()) -> ComposeResult<Element>;
auto tri_state_checkbox(CheckboxState state, CheckboxOptions options = {},
                        source_location source = source_location::current()) -> ComposeResult<Element>;

struct RadioButtonColors {
    Color selected, unselected, disabled_selected, disabled_unselected;
};

struct RadioButtonOptions {
    bool enabled{true};
    Option<RadioButtonColors> colors;
    Option<ButtonInteractionSource> interaction_source;
};

auto radio_button_colors(const Theme &theme) -> RadioButtonColors;
auto radio_button(ref<str> label, bool selected, ClickAction clicked, RadioButtonOptions options = {},
                   source_location source = source_location::current()) -> ComposeResult<Element>;
auto radio_button(bool selected, RadioButtonOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto radio_group(Element content, Index count, bool horizontal = false) -> Element;
}
