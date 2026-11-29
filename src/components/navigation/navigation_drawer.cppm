export module vui.material3:components.navigation.navigation_drawer;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Content;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class NavigationDrawerSheetStyle { Modal, Standard };

struct NavigationDrawerSheetOptions {
    NavigationDrawerSheetStyle style{NavigationDrawerSheetStyle::Modal};
    // Left and right specify the logical start and end insets.
    Insets insets;
    Option<Color> container_color;
    bool right_to_left{};
    // Preferred width in (0, 360], reduced to fit the viewport.
    Option<Scalar> width;
    Option<ShapeSpec> shape;
    Scalar tonal_elevation{};
};

struct [[pmacro::derive("rstd::Clone")]] NavigationDrawerItemOptions {
    Option<ButtonSlot> icon, label_content, badge;
    bool enabled{true}, right_to_left{};
};

struct [[pmacro::derive("rstd::Clone")]] ModalNavigationDrawerOptions {
    // Supply a fresh reference when mounting the sheet after an exit.
    Option<NodeRef> initial_focus;
    Option<Color> scrim;
    bool right_to_left{};
};

struct NavigationDrawerLayoutOptions {
    bool right_to_left{};
};

[[vui::compose]]
auto navigation_drawer_sheet(Vec<Element> children, NavigationDrawerSheetOptions options = {},
                             source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto navigation_drawer_headline(String label, bool right_to_left = false,
                                source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto navigation_drawer_divider(source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto navigation_drawer_item(String label, bool selected, ClickAction activated,
                            NavigationDrawerItemOptions options = {},
                            source_location source = source_location::current()) -> ComposeResult<Element>;
// The viewport refers to the window popup host's body. Keep this overlay mounted during exit.
[[vui::compose]]
auto modal_navigation_drawer(Element sheet, bool open, NodeRef viewport, ClickAction dismiss,
                             ModalNavigationDrawerOptions options = {},
                             source_location source = source_location::current()) -> ComposeResult<Element>;
// The sheet content is composed while the drawer is open or animating out.
[[vui::compose]]
auto modal_navigation_drawer(Content sheet, bool open, NodeRef viewport, ClickAction dismiss,
                             ModalNavigationDrawerOptions options = {},
                             source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto permanent_navigation_drawer(Element sheet, Element content, NavigationDrawerLayoutOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto dismissible_navigation_drawer(Element sheet, Element content, bool open,
                                   NavigationDrawerLayoutOptions options = {},
                                   source_location source = source_location::current()) -> ComposeResult<Element>;
}
