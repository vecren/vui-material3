export module vui.material3:components.inputs.selection_control;
import :components.buttons.button;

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

struct [[pmacro::derive("rstd::Clone")]] CheckboxOptions {
    bool enabled{true}, error{};
    Option<CheckboxColors> colors;
    Scalar checkmark_stroke{2}, outline_stroke{2};
    Option<ButtonInteractionSource> interaction_source;
};

auto checkbox_colors(const Theme &theme, bool error = false) -> CheckboxColors;
[[vui::compose]]
auto checkbox(String label, bool checked, Action<void(bool)> on_change, CheckboxOptions options = {},
              source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto checkbox(bool checked, CheckboxOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
[[vui::compose]]
auto tri_state_checkbox(String label, CheckboxState state, ClickAction clicked, CheckboxOptions options = {},
                        source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto tri_state_checkbox(CheckboxState state, CheckboxOptions options = {},
                        source_location source = source_location::current()) -> ComposeResult<Element>;

struct RadioButtonColors {
    Color selected, unselected, disabled_selected, disabled_unselected;
};

struct [[pmacro::derive("rstd::Clone")]] RadioButtonOptions {
    bool enabled{true};
    Option<RadioButtonColors> colors;
    Option<ButtonInteractionSource> interaction_source;
};

auto radio_button_colors(const Theme &theme) -> RadioButtonColors;
[[vui::compose]]
auto radio_button(String label, bool selected, ClickAction clicked, RadioButtonOptions options = {},
                  source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto radio_button(bool selected, RadioButtonOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
[[vui::compose]]
auto radio_group(Element content, Index count, bool horizontal = false) -> Element;
}
