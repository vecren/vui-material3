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
    Option<ButtonSlot> label_content;
    Option<Scalar> indicator_width;
};

struct [[pmacro::derive("rstd::Clone")]] ShortNavigationBarItemOptions {
    NavigationItemIconPosition icon_position { NavigationItemIconPosition::Top };
    bool enabled { true }, right_to_left {};
    Option<ButtonSlot> label_content;
};

auto navigation_bar_height(Insets insets = {}) -> Scalar;
[[vui::compose]]
auto navigation_bar(Vec<Element> items, NavigationBarOptions options = {},
                    source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto navigation_bar_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                         NavigationBarItemOptions options = {}, source_location source = source_location::current())
    -> Element;

auto short_navigation_bar_height(Insets insets = {}) -> Scalar;
[[vui::compose]]
auto short_navigation_bar(Vec<Element> items, NavigationBarOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto short_navigation_bar_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                               ShortNavigationBarItemOptions options = {},
                               source_location source = source_location::current()) -> Element;
}
