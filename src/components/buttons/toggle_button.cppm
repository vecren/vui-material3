export module vui.material3:components.buttons.toggle_button;
export import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;

export namespace vui::material3 {
struct ToggleButtonShapes {
    ButtonShape normal, pressed, checked;
};

struct [[pmacro::derive("rstd::Clone")]] ToggleButtonOptions {
    ButtonVariant variant{ButtonVariant::Filled};
    bool enabled{true};
    ButtonSize size{ButtonSize::Small};
    Option<ButtonStyle> style, checked_style;
    Option<ToggleButtonShapes> shapes;
    Option<TextFormatValue> label_format;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool precision_pointer{}, right_to_left{};
};

auto toggle_button_shapes(const Theme &theme, ButtonSize size = ButtonSize::Small) -> ToggleButtonShapes;
auto toggle_button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled, bool checked = false,
                         ButtonSize size = ButtonSize::Small, bool precision_pointer = false) -> ButtonStyle;
[[vui::compose]]
auto toggle_button(ButtonSlots slots, bool checked, Action<void(bool)> on_change, ToggleButtonOptions options = {},
                   source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto toggle_button(String label, bool checked, Action<void(bool)> on_change, ToggleButtonOptions options = {},
                   source_location source = source_location::current()) -> ComposeResult<Element>;
}
