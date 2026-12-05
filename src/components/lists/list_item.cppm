export module vui.material3:components.lists.list_item;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class ListItemAlignment { Auto,
                               Top,
                               Center,
                               Bottom };
enum class ListItemSegment { None,
                             Single,
                             First,
                             Middle,
                             Last };
enum class ListItemVariant { Expressive,
                             Baseline };

struct ListItemScope {
    Color color;
    TextFormatValue text_style;
    Scalar icon_size;
};
using ListItemSlot = ContentFor<const ListItemScope &>;

struct [[pmacro::derive("rstd::Clone")]] ListItemSlots {
    String headline, overline, supporting, trailing_text;
    Option<ListItemSlot> leading, trailing, headline_content, overline_content, supporting_content;
    String state_description;
    Option<ListItemSlot> footer;
};

struct ListItemPalette {
    Color container, headline, overline, supporting, leading, trailing, trailing_text;
};

struct ListItemColors {
    ListItemPalette normal, selected, disabled;
    Option<ListItemPalette> selected_disabled;
};

struct ListItemShapes {
    ShapeSpec normal, selected, pressed, hovered;
    Option<ShapeSpec> focused;
};

struct ListItemOptions {
    bool enabled { true }, right_to_left {};
    ListItemSegment segment { ListItemSegment::None };
    ListItemAlignment vertical_alignment { ListItemAlignment::Auto };
    Option<Insets> padding;
    Option<ListItemColors> colors;
    Option<ListItemShapes> shapes;
    ListItemVariant variant { ListItemVariant::Expressive };
    bool trailing_fill_height {};
};

struct ListItemDividerOptions {
    bool inset {}, right_to_left {};
    ListItemVariant variant { ListItemVariant::Expressive };
    Option<Color> color;
};

auto list_item_segment(Index index, Index count) -> ListItemSegment;
auto list_item_segment_gap() -> Scalar;
auto list_item_colors(const Theme &theme, bool segmented = false) -> ListItemColors;
auto list_item_shapes(const Theme &theme, ListItemSegment segment = ListItemSegment::None,
                      ListItemVariant variant = ListItemVariant::Expressive) -> ListItemShapes;

[[vui::compose]]
auto list_item_divider(ListItemDividerOptions options = {}, source_location source = source_location::current())
    -> Element;

[[vui::compose]]
auto list_item(ListItemSlots slots, ListItemOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto list_item(ListItemSlots slots, ClickAction clicked, ListItemOptions options = {},
               source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto selectable_list_item(ListItemSlots slots, bool selected, ClickAction clicked, ListItemOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto toggleable_list_item(ListItemSlots slots, bool checked, compose::Action<void(bool)> changed,
                          ListItemOptions options = {}, source_location source = source_location::current()) -> Element;
}
