export module vui.material3:components.popups.dropdown_menu_input;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Element;

export namespace vui::material3 {
struct DropdownMenuInputOptions {
    compose::OptionalAction<void()> hover, navigate;
    Key navigation_key {};
    Serial hover_delay_ns {};
};

// Hover activation is cancelled on leave or when the item stops accepting pointers.
auto dropdown_menu_input(Element item, DropdownMenuInputOptions options) -> Element;
}

namespace vui::material3 {
auto dropdown_menu_back(Element menu, ClickAction close, Key back_key) -> Element;
}
