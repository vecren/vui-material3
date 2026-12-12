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
    OptionalButtonSlot label_content;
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
    OptionalButtonSlot label_content;
};

auto navigation_rail_width(Insets insets = {}, Option<Scalar> width = {}) -> Scalar;

// The rail fills a bounded height and wraps its contents when unbounded.
struct [[pmacro::derive("rstd::Clone")]] NavigationRailArgs {
    Vec<Element> items;
    NavigationRailOptions options;
};

[[vui::compose]]
auto navigation_rail(NavigationRailArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] NavigationRailItemArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    NavigationRailItemOptions options;
    ButtonSlot icon;
};

[[vui::compose]]
auto navigation_rail_item(NavigationRailItemArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] WideNavigationRailArgs {
    Vec<Element> items;
    bool expanded {};
    WideNavigationRailOptions options;
};

[[vui::compose]]
auto wide_navigation_rail(WideNavigationRailArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] WideNavigationRailItemArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    WideNavigationRailItemOptions options;
    ButtonSlot icon;
};

[[vui::compose]]
auto wide_navigation_rail_item(WideNavigationRailItemArgs args) -> Element;

// Pass an expanded rail configured with modal appearance as the sheet.
// The modal scope receives keys until focus moves into the sheet or an explicit target is requested.
struct [[pmacro::derive("rstd::Clone")]] ModalWideNavigationRailArgs {
    bool expanded {};
    NodeRef viewport;
    ClickAction on_dismiss_request;
    ModalNavigationDrawerOptions options;
    Content sheet;
};

[[vui::compose]]
auto modal_wide_navigation_rail(ModalWideNavigationRailArgs args) -> Element;
}
