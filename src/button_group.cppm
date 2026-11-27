export module vui.material3:button_group;
import :button;
import vui.material3.tokens.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;
using vui::compose::ComposeResult;

export namespace vui::material3 {
struct ButtonGroupItemOptions {
    Scalar preferred_width{}; // Zero uses the measured content width.
    Scalar compression_limit{tokens::BaselineButtonTokens::TrailingSpace};
    Scalar weight{};
    bool enabled{true};
};

struct ButtonGroupItemScope {
    ButtonInteractionSource interactions;
    Option<ButtonShapes> shapes;
    bool right_to_left{};
};

using ButtonGroupItemSlot = Action<ComposeResult<Element>(const ButtonGroupItemScope &)>;
using ButtonGroupMenuSlot = Action<ComposeResult<Element>(ClickAction dismiss)>;
using ButtonGroupOverflowSlot = Action<ComposeResult<Element>(ClickAction open)>;

struct ButtonGroupItem {
    compose::Key key;
    ButtonGroupItemSlot content;
    ButtonGroupMenuSlot overflow;
    ButtonGroupItemOptions options;
};

struct ButtonGroupOptions {
    bool connected{}, right_to_left{};
    Option<Scalar> gap;
    Scalar expanded_ratio{.15f};
    Option<ButtonGroupOverflowSlot> overflow_indicator;
};

auto button_group_item(compose::Key key, ButtonSlots slots, ClickAction clicked, ButtonGroupItemOptions options = {})
    -> ButtonGroupItem;
auto button_group_item(compose::Key key, ButtonSlots slots, bool checked, Action<void(bool)> changed,
                       ButtonGroupItemOptions options = {}) -> ButtonGroupItem;
auto button_group(compose::Key key, Vec<ButtonGroupItem> items, ButtonGroupOptions options = {},
                  source_location source = source_location::current()) -> ComposeResult<Element>;
}
