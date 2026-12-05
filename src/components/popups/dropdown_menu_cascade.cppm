export module vui.material3:components.popups.dropdown_menu_cascade;
import :components.popups.dropdown_menu;

using namespace rstd::prelude;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct DropdownMenuCascadeItem {
    Serial key;
    DropdownMenuItemSlots slots;
    DropdownMenuItemOptions options;
    Option<ClickAction> selected;
    Vec<DropdownMenuCascadeItem> children;

    DropdownMenuCascadeItem(Serial key, DropdownMenuItemSlots slots, ClickAction selected,
                            DropdownMenuItemOptions options = {});
    DropdownMenuCascadeItem(Serial key, DropdownMenuItemSlots slots, Vec<DropdownMenuCascadeItem> children,
                            DropdownMenuItemOptions options = {});
    DropdownMenuCascadeItem(const DropdownMenuCascadeItem &other);
    DropdownMenuCascadeItem(DropdownMenuCascadeItem &&) = default;
    auto operator=(DropdownMenuCascadeItem &&) -> DropdownMenuCascadeItem & = default;
};

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuCascadeOptions {
    DropdownMenuOptions menu;
    Serial hover_delay_ns { 200'000'000 };
};

// Keys are local to each menu. The caller controls root dismissal and leaf actions.
[[vui::compose]]
auto cascading_dropdown_menu(bool expanded, NodeRef anchor, Vec<DropdownMenuCascadeItem> items,
                             compose::Action<void(PopupCloseReason)> on_dismiss_request,
                             DropdownMenuCascadeOptions options = {},
                             source_location source = source_location::current()) -> Element;
}
