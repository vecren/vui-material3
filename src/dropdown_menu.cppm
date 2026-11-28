export module vui.material3:dropdown_menu;
import :button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct DropdownMenuOptions {
    Point offset;
    bool right_to_left{}, align_end{};
    EscapePolicy escape{EscapePolicy::RequestClose};
    OutsidePressPolicy outside_press{OutsidePressPolicy::RequestClose};
    Option<ShapeSpec> shape;
    Option<Color> container_color;
    Option<Scalar> shadow_elevation;
    Option<ButtonBorder> border;
    Option<Scalar> max_height;
};

struct DropdownMenuItemOptions {
    bool enabled{true}, right_to_left{};
    Option<bool> checked;
};

auto dropdown_menu(NodeRef anchor, Vec<Element> items, Action<void(PopupCloseReason)> on_dismiss_request,
                   DropdownMenuOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto dropdown_menu_item(ButtonSlots slots, ClickAction clicked, DropdownMenuItemOptions options = {},
                        source_location source = source_location::current()) -> ComposeResult<Element>;
}

namespace vui::material3 {
auto dropdown_menu_content(Vec<Element> items, DropdownMenuOptions options = {},
                           source_location source = source_location::current()) -> ComposeResult<Element>;
}
