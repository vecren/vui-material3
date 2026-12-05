export module vui.material3:components.navigation.navigation_rail;
import :components.buttons.button;
import :components.navigation.navigation_bar;
import :components.navigation.navigation_drawer;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Content;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] NavigationRailOptions {
    Insets insets;
    Option<Element> header;
    Option<Color> container_color;
    Option<Scalar> width;
};

struct [[pmacro::derive("rstd::Clone")]] NavigationRailItemOptions {
    bool enabled { true }, always_show_label { true };
    Option<ButtonSlot> label_content;
};

enum class WideNavigationRailArrangement { Top,
                                           Center,
                                           Bottom };

struct [[pmacro::derive("rstd::Clone")]] WideNavigationRailOptions {
    // Left and right insets are measured from the logical start and end.
    Insets insets;
    Option<Element> header;
    Option<Color> container_color;
    // By default the rail fits its expanded contents within the Material width range.
    Option<Scalar> expanded_width;
    Scalar top_padding { tokens::NavigationRailCollapsedTokens::TopSpace };
    bool right_to_left {}, modal {};
    WideNavigationRailArrangement arrangement { WideNavigationRailArrangement::Top };
    // Bottom-aligned content outside the destination count.
    Option<Element> footer;
    // When unset, arrangement also applies when collapsed.
    Option<WideNavigationRailArrangement> collapsed_arrangement;
    Option<Scalar> header_spacing;
};

struct [[pmacro::derive("rstd::Clone")]] WideNavigationRailItemOptions {
    NavigationItemIconPosition icon_position { NavigationItemIconPosition::Top };
    bool enabled { true }, right_to_left {};
    Option<ButtonSlot> label_content;
};

auto navigation_rail_width(Insets insets = {}, Option<Scalar> width = {}) -> Scalar;
// The rail fills a bounded height and wraps its contents when unbounded.
[[vui::compose]]
auto navigation_rail(Vec<Element> items, NavigationRailOptions options = {},
                     source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto navigation_rail_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                          NavigationRailItemOptions options = {}, source_location source = source_location::current())
    -> Element;

[[vui::compose]]
auto wide_navigation_rail(Vec<Element> items, bool expanded, WideNavigationRailOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto wide_navigation_rail_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                               WideNavigationRailItemOptions options = {},
                               source_location source = source_location::current()) -> Element;
// Pass an expanded rail configured with modal appearance as the sheet.
// The modal scope receives keys until focus moves into the sheet or an explicit target is requested.
[[vui::compose]]
auto modal_wide_navigation_rail(Element sheet, bool expanded, NodeRef viewport, ClickAction dismiss,
                                ModalNavigationDrawerOptions options = {},
                                source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto modal_wide_navigation_rail(Content sheet, bool expanded, NodeRef viewport, ClickAction dismiss,
                                ModalNavigationDrawerOptions options = {},
                                source_location source = source_location::current()) -> Element;
}
