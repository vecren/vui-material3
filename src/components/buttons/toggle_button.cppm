export module vui.material3:components.buttons.toggle_button;
export import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;

export namespace vui::material3 {
struct ToggleButtonShapes {
    ButtonShape normal, pressed, checked;
    friend auto operator==(const ToggleButtonShapes &, const ToggleButtonShapes &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] ToggleButtonArgs {
    String label;
    bool checked;
    Action<void(bool)> on_change;
    bool enabled { true };
    ButtonVariant variant { ButtonVariant::Filled };
    ButtonSize size { ButtonSize::Small };
    Option<ButtonStyle> style, checked_style;
    Option<ToggleButtonShapes> shapes;
    Option<TextFormatValue> label_format;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool precision_pointer {}, right_to_left {};
    compose::Modifier modifier;
    Option<TooltipOptions> tooltip;
    OptionalButtonSlot leading, trailing, content;

    friend auto operator==(const ToggleButtonArgs &, const ToggleButtonArgs &) -> bool = default;
};

auto toggle_button_shapes(const Theme &theme, ButtonSize size = ButtonSize::Small) -> ToggleButtonShapes;
auto toggle_button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled, bool checked = false,
                         ButtonSize size = ButtonSize::Small, bool precision_pointer = false) -> ButtonStyle;

[[vui::compose]]
auto toggle_button(ToggleButtonArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ToggleButtonArgs> = true;
