export module vui.material3:components.buttons.split_button;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct SplitButtonTrailingScope {
    ButtonContentScope content;
    bool expanded;
};
using SplitButtonTrailingSlot = compose::ContentFor<const SplitButtonTrailingScope &>;

struct SplitButtonShapes {
    ButtonShapes leading, trailing;
    ButtonShape trailing_expanded;
};

struct [[pmacro::derive("rstd::Clone")]] SplitButtonArgs {
    String label, trailing_label;
    ClickAction on_click;
    bool expanded {};
    Action<void(bool)> on_expanded_change;
    ButtonVariant variant { ButtonVariant::Filled };
    ButtonSize size { ButtonSize::Small };
    bool leading_enabled { true }, trailing_enabled { true }, right_to_left {};
    Option<ButtonStyle> leading_style, trailing_style;
    Option<SplitButtonShapes> shapes;
    Option<ButtonInteractionSource> leading_interaction_source, trailing_interaction_source;
    ButtonIndication indication;
    compose::Modifier modifier;
    OptionalButtonSlot leading_icon, leading_end_icon, leading_content;
    compose::OptionalContentFor<const SplitButtonTrailingScope &> trailing_content;
};

struct SplitButtonLayoutArgs {
    Element leading, trailing;
    Scalar spacing { 2 };
    bool right_to_left {};
};

[[vui::compose]]
auto split_button_layout(SplitButtonLayoutArgs args) -> Element;
[[vui::compose]]
auto split_button(SplitButtonArgs args) -> Element;
} // namespace vui::material3
