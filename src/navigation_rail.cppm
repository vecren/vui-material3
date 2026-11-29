export module vui.material3:navigation_rail;
import :button;
import :navigation_bar;
import :navigation_drawer;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct NavigationRailOptions {
    Insets insets;
    Option<Element> header;
    Option<Color> container_color;
    Option<Scalar> width;
};

struct NavigationRailItemOptions {
    bool enabled{true}, always_show_label{true};
    Option<ButtonSlot> label_content;
};

enum class WideNavigationRailArrangement { Top, Center, Bottom };

struct WideNavigationRailOptions {
    // Left and right insets are measured from the logical start and end.
    Insets insets;
    Option<Element> header;
    Option<Color> container_color;
    // By default the rail fits its expanded contents within the Material width range.
    Option<Scalar> expanded_width;
    Scalar top_padding{tokens::NavigationRailCollapsedTokens::TopSpace};
    bool right_to_left{}, modal{};
    WideNavigationRailArrangement arrangement{WideNavigationRailArrangement::Top};
};

struct WideNavigationRailItemOptions {
    NavigationItemIconPosition icon_position{NavigationItemIconPosition::Top};
    bool enabled{true}, right_to_left{};
    Option<ButtonSlot> label_content;
};

auto navigation_rail_width(Insets insets = {}, Option<Scalar> width = {}) -> Scalar;
// The rail fills a bounded height and wraps its contents when unbounded.
auto navigation_rail(Vec<Element> items, NavigationRailOptions options = {},
                     source_location source = source_location::current()) -> ComposeResult<Element>;
auto navigation_rail_item(ref<str> label, ButtonSlot icon, bool selected, ClickAction activated,
                          NavigationRailItemOptions options = {},
                          source_location source = source_location::current()) -> ComposeResult<Element>;

auto wide_navigation_rail(Vec<Element> items, bool expanded, WideNavigationRailOptions options = {},
                          source_location source = source_location::current()) -> ComposeResult<Element>;
auto wide_navigation_rail_item(ref<str> label, ButtonSlot icon, bool selected, ClickAction activated,
                               WideNavigationRailItemOptions options = {},
                               source_location source = source_location::current()) -> ComposeResult<Element>;
// Pass an expanded rail configured with modal appearance as the sheet.
auto modal_wide_navigation_rail(Element sheet, bool expanded, NodeRef viewport, ClickAction dismiss,
                                ModalNavigationDrawerOptions options = {},
                                source_location source = source_location::current()) -> ComposeResult<Element>;
}
