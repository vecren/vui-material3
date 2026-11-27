export module vui.material3:split_button;
import :button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct SplitButtonTrailingScope {
    ButtonContentScope content;
    bool expanded;
};
using SplitButtonTrailingSlot = Action<Element(const SplitButtonTrailingScope &)>;

struct SplitButtonSlots {
    ButtonSlots leading;
    ref<str> trailing_label;
    Option<SplitButtonTrailingSlot> trailing;
};

struct SplitButtonShapes {
    ButtonShapes leading, trailing;
    ButtonShape trailing_expanded;
};

struct SplitButtonOptions {
    ButtonVariant variant{ButtonVariant::Filled};
    ButtonSize size{ButtonSize::Small};
    bool leading_enabled{true}, trailing_enabled{true}, right_to_left{};
    Option<ButtonStyle> leading_style, trailing_style;
    Option<SplitButtonShapes> shapes;
    Option<ButtonInteractionSource> leading_interaction_source, trailing_interaction_source;
    ButtonIndication indication;
};

auto split_button_layout(Element leading, Element trailing, Scalar spacing = 2, bool right_to_left = false,
                         source_location source = source_location::current()) -> ComposeResult<Element>;
auto split_button(SplitButtonSlots slots, ClickAction on_click, bool expanded, Action<void(bool)> on_expanded_change,
                  SplitButtonOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
} // namespace vui::material3
