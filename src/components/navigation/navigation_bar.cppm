export module vui.material3:components.navigation.navigation_bar;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class NavigationBarArrangement { EqualWeight,
                                      Centered };
enum class NavigationItemIconPosition { Top,
                                        Start };

struct NavigationBarOptions {
    Insets insets;
    Option<Color> container_color;
    Option<Scalar> tonal_elevation;
    bool right_to_left {};
    NavigationBarArrangement arrangement { NavigationBarArrangement::EqualWeight };
};

struct [[pmacro::derive("rstd::Clone")]] NavigationBarItemOptions {
    bool enabled { true }, always_show_label { true };
    OptionalButtonSlot label_content;
    Option<Scalar> indicator_width;
};

struct [[pmacro::derive("rstd::Clone")]] ShortNavigationBarItemOptions {
    NavigationItemIconPosition icon_position { NavigationItemIconPosition::Top };
    bool enabled { true }, right_to_left {};
    OptionalButtonSlot label_content;
};

auto navigation_bar_height(Insets insets = {}) -> Scalar;

struct [[pmacro::derive("rstd::Clone")]] NavigationBarArgs {
    Vec<Element> items;
    NavigationBarOptions options;
};

[[vui::compose]]
auto navigation_bar(NavigationBarArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] NavigationBarItemArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    NavigationBarItemOptions options;
    ButtonSlot icon;
};

[[vui::compose]]
auto navigation_bar_item(NavigationBarItemArgs args) -> Element;

auto short_navigation_bar_height(Insets insets = {}) -> Scalar;
[[vui::compose]]
auto short_navigation_bar(NavigationBarArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] ShortNavigationBarItemArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    ShortNavigationBarItemOptions options;
    ButtonSlot icon;
};

[[vui::compose]]
auto short_navigation_bar_item(ShortNavigationBarItemArgs args) -> Element;
}
