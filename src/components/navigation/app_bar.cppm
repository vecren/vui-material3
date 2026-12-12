export module vui.material3:components.navigation.app_bar;
import :components.buttons.button;
import :components.popups.dropdown_menu;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
struct AppBarItemScope {
    bool right_to_left {};
};

struct AppBarMenuItemScope {
    ClickAction dismiss;
    MenuPosition position;
    bool right_to_left {};
};

struct AppBarItem {
    compose::Key key;
    ContentFor<const AppBarItemScope &> content;
    ContentFor<const AppBarMenuItemScope &> overflow;
};

auto app_bar_item(compose::Key key, String label, ButtonSlot icon, ClickAction on_click, bool enabled = true)
    -> AppBarItem;
auto app_bar_item(compose::Key key, String label, ButtonSlot icon, bool checked, compose::Action<void(bool)> on_change,
                  bool enabled = true) -> AppBarItem;

struct [[pmacro::derive("rstd::Clone")]] AppBarArgs {
    compose::Key key;
    Vec<AppBarItem> items;
    // Includes the overflow indicator when present.
    Index max_item_count { ~Index {} };
    bool right_to_left {};
    compose::OptionalContentFor<ClickAction> overflow_indicator;
    Option<String> overflow_label;
};

[[vui::compose]]
auto app_bar_row(AppBarArgs args) -> Element;
[[vui::compose]]
auto app_bar_column(AppBarArgs args) -> Element;
}

namespace vui::material3::detail {
struct ToolbarItemSize {
    Scalar preferred_width, weight;
};

[[vui::compose]]
auto toolbar_row(AppBarArgs args, Vec<ToolbarItemSize> sizes, Scalar gap) -> Element;
}
