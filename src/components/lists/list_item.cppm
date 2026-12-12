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
    auto operator==(const ListItemScope &) const -> bool = default;
};
using ListItemSlot = ContentFor<const ListItemScope &>;

using OptionalListItemSlot = compose::OptionalContentFor<const ListItemScope &>;

struct ListItemPalette {
    Color container, headline, overline, supporting, leading, trailing, trailing_text;
    friend auto operator==(const ListItemPalette &, const ListItemPalette &) -> bool = default;
};

struct ListItemColors {
    ListItemPalette normal, selected, disabled;
    Option<ListItemPalette> selected_disabled;
    friend auto operator==(const ListItemColors &, const ListItemColors &) -> bool = default;
};

struct ListItemShapes {
    ShapeSpec normal, selected, pressed, hovered;
    Option<ShapeSpec> focused;
    friend auto operator==(const ListItemShapes &, const ListItemShapes &) -> bool = default;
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

struct [[pmacro::derive("rstd::Clone")]] ListItemArgs {
    String headline, overline, supporting, trailing_text, state_description;
    compose::OptionalAction<void()> on_click;
    bool enabled { true }, right_to_left {};
    ListItemSegment segment { ListItemSegment::None };
    ListItemAlignment vertical_alignment { ListItemAlignment::Auto };
    Option<Insets> padding;
    Option<ListItemColors> colors;
    Option<ListItemShapes> shapes;
    ListItemVariant variant { ListItemVariant::Expressive };
    bool trailing_fill_height {};
    OptionalListItemSlot leading, trailing, overline_content, supporting_content, footer, content;

    friend auto operator==(const ListItemArgs &, const ListItemArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] SelectableListItemArgs {
    String headline, overline, supporting, trailing_text, state_description;
    bool selected;
    ClickAction on_click;
    bool enabled { true }, right_to_left {};
    ListItemSegment segment { ListItemSegment::None };
    ListItemAlignment vertical_alignment { ListItemAlignment::Auto };
    Option<Insets> padding;
    Option<ListItemColors> colors;
    Option<ListItemShapes> shapes;
    ListItemVariant variant { ListItemVariant::Expressive };
    bool trailing_fill_height {};
    OptionalListItemSlot leading, trailing, overline_content, supporting_content, footer, content;

    friend auto operator==(const SelectableListItemArgs &, const SelectableListItemArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] ToggleableListItemArgs {
    String headline, overline, supporting, trailing_text, state_description;
    bool checked;
    compose::Action<void(bool)> on_change;
    bool enabled { true }, right_to_left {};
    ListItemSegment segment { ListItemSegment::None };
    ListItemAlignment vertical_alignment { ListItemAlignment::Auto };
    Option<Insets> padding;
    Option<ListItemColors> colors;
    Option<ListItemShapes> shapes;
    ListItemVariant variant { ListItemVariant::Expressive };
    bool trailing_fill_height {};
    OptionalListItemSlot leading, trailing, overline_content, supporting_content, footer, content;

    friend auto operator==(const ToggleableListItemArgs &, const ToggleableListItemArgs &) -> bool = default;
};

[[vui::compose]]
auto list_item_divider(ListItemDividerOptions options = {}) -> Element;
[[vui::compose]]
auto list_item(ListItemArgs args) -> Element;
[[vui::compose]]
auto selectable_list_item(SelectableListItemArgs args) -> Element;
[[vui::compose]]
auto toggleable_list_item(ToggleableListItemArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ListItemScope> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ListItemArgs> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::SelectableListItemArgs> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ToggleableListItemArgs> = true;
