export module vui.material3:components.navigation.tabs;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Element;

export namespace vui::material3 {
enum class TabIconPosition { Top,
                             Leading };

struct [[pmacro::derive("rstd::Clone")]] TabItem {
    compose::Key key;
    String label;
    ClickAction activated;
    bool enabled { true };
    TabIconPosition icon_position { TabIconPosition::Top };
    Option<ButtonSlot> icon, content;
    bool show_label { true };
};

struct TabIndicatorScope {
    Color color;
    Scalar height;
};
using TabIndicatorSlot = compose::ContentFor<const TabIndicatorScope &>;

struct [[pmacro::derive("rstd::Clone")]] TabRowOptions {
    Option<Color> container_color, active_color, inactive_color, indicator_color;
    Option<TabIndicatorSlot> indicator;
    Option<compose::Content> divider;
    Option<compose::NodeRef> scroll_reference;
    Option<bool> indicator_full_width;
    Scalar edge_padding { 52 }, min_tab_width { 90 };
    bool right_to_left {};
};

[[vui::compose]]
auto primary_tab_row(Index selected_index, Vec<TabItem> items, TabRowOptions options = {},
                     source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto secondary_tab_row(Index selected_index, Vec<TabItem> items, TabRowOptions options = {},
                       source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto primary_scrollable_tab_row(Index selected_index, Vec<TabItem> items, TabRowOptions options = {},
                                source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto secondary_scrollable_tab_row(Index selected_index, Vec<TabItem> items, TabRowOptions options = {},
                                  source_location source = source_location::current()) -> Element;
}
