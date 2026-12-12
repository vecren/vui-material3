export module vui.material3:components.inputs.selection_control;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class CheckboxState { Unchecked,
                           Checked,
                           Indeterminate };

struct CheckboxStateColors {
    Color box, outline, mark;
    friend auto operator==(const CheckboxStateColors &, const CheckboxStateColors &) -> bool = default;
};

struct CheckboxColors {
    CheckboxStateColors unchecked, checked, indeterminate;
    CheckboxStateColors disabled_unchecked, disabled_checked, disabled_indeterminate;
    friend auto operator==(const CheckboxColors &, const CheckboxColors &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] CheckboxArgs {
    String label;
    bool checked {};
    compose::OptionalAction<void(bool)> on_change;
    bool enabled { true }, error {};
    Option<CheckboxColors> colors;
    Scalar checkmark_stroke { 2 }, outline_stroke { 2 };
    Option<ButtonInteractionSource> interaction_source;
    friend auto operator==(const CheckboxArgs &, const CheckboxArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] TriStateCheckboxArgs {
    String label;
    CheckboxState state {};
    compose::OptionalAction<void()> on_click;
    bool enabled { true }, error {};
    Option<CheckboxColors> colors;
    Scalar checkmark_stroke { 2 }, outline_stroke { 2 };
    Option<ButtonInteractionSource> interaction_source;
    friend auto operator==(const TriStateCheckboxArgs &, const TriStateCheckboxArgs &) -> bool = default;
};

auto checkbox_colors(const Theme &theme, bool error = false) -> CheckboxColors;
[[vui::compose]]
auto checkbox(CheckboxArgs args) -> compose::Element;
[[vui::compose]]
auto tri_state_checkbox(TriStateCheckboxArgs args) -> compose::Element;

struct RadioButtonColors {
    Color selected, unselected, disabled_selected, disabled_unselected;
    friend auto operator==(const RadioButtonColors &, const RadioButtonColors &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] RadioButtonArgs {
    String label;
    bool selected {};
    compose::OptionalAction<void()> on_click;
    bool enabled { true };
    Option<RadioButtonColors> colors;
    Option<ButtonInteractionSource> interaction_source;
    friend auto operator==(const RadioButtonArgs &, const RadioButtonArgs &) -> bool = default;
};

struct RadioGroupArgs {
    Index count {};
    bool horizontal {};
    Element content;
};

auto radio_button_colors(const Theme &theme) -> RadioButtonColors;
[[vui::compose]]
auto radio_button(RadioButtonArgs args) -> compose::Element;
[[vui::compose]]
auto radio_group(RadioGroupArgs args) -> compose::Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::CheckboxArgs> = true;

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::TriStateCheckboxArgs> = true;

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::RadioButtonArgs> = true;
