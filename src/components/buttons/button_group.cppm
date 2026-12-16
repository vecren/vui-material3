export module vui.material3:components.buttons.button_group;
import :components.buttons.button;
import :components.popups.dropdown_menu;
import vui.material3.tokens.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;
using vui::compose::ComposeResult;

export namespace vui::material3 {
struct ButtonGroupItemOptions {
    Scalar preferred_width {}; // Zero uses the measured content width.
    Scalar compression_limit { tokens::BaselineButtonTokens::TrailingSpace };
    Scalar weight {};
    bool enabled { true };

    auto valid() const -> bool {
        return finite(preferred_width) && preferred_width >= 0 && finite(compression_limit) && compression_limit >= 0 &&
               finite(weight) && weight >= 0;
    }
};

struct ButtonGroupItemScope {
    ButtonInteractionSource interactions;
    Option<ButtonShapes> shapes;
    bool right_to_left {};
};

using ButtonGroupItemSlot = ContentFor<const ButtonGroupItemScope &>;
using ButtonGroupMenuSlot = ContentFor<const MenuItemScope &>;
using ButtonGroupOverflowSlot = ContentFor<ClickAction>;
using ButtonGroupOverflowPresentation = ContentFor<Element, compose::NodeRef, compose::Content, ClickAction, bool>;

struct ButtonGroupItem {
    compose::Key key;
    // The group measures and lays out each item as one interactive child.
    ButtonGroupItemSlot content;
    ButtonGroupMenuSlot overflow;
    ButtonGroupItemOptions options;
};

struct [[pmacro::derive("rstd::Clone")]] ButtonGroupArgs {
    compose::Key key;
    Vec<ButtonGroupItem> items;
    bool connected {}, right_to_left {};
    Option<Scalar> gap;
    Scalar expanded_ratio { .15f };
    compose::OptionalContentFor<ClickAction> overflow_indicator;
    // Wraps the measured row and receives the trigger, menu content, dismiss action and open state.
    compose::OptionalContentFor<Element, compose::NodeRef, compose::Content, ClickAction, bool> overflow_presentation;
};

auto button_group_item(compose::Key key, ButtonSlots slots, ClickAction clicked, ButtonGroupItemOptions options = {})
    -> ButtonGroupItem;
auto button_group_item(compose::Key key, ButtonSlots slots, bool checked, Action<void(bool)> changed,
                       ButtonGroupItemOptions options = {}) -> ButtonGroupItem;

[[vui::compose]]
auto button_group(ButtonGroupArgs args) -> Element;
}
