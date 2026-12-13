export module vui.material3:components.search.search_bar;
export import :components.buttons.button;
import :styles.theme;
import :components.navigation.top_app_bar;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class SearchBarSize { ExtraSmall,
                           Small,
                           Medium,
                           Large,
                           ExtraLarge };

struct SearchBarMetrics {
    Scalar height, icon_size, inset, icon_gap;
    TypographyRole input_font;
};

auto search_bar_metrics(SearchBarSize size = SearchBarSize::Medium) -> SearchBarMetrics;

struct SearchSlotScope {
    Color color;
    Scalar icon_size;
    bool enabled;
    auto operator==(const SearchSlotScope &) const -> bool = default;
};
using SearchSlot = ContentFor<const SearchSlotScope &>;

struct [[pmacro::derive("rstd::Clone")]] SearchBarArgs {
    TextEdit query;
    NodeRef anchor;
    ClickAction on_open;
    String placeholder, semantic_label;
    bool enabled { true }, right_to_left {};
    Option<Color> container_color;
    Option<bool> expanded;
    SearchBarSize size { SearchBarSize::Medium };
    compose::OptionalContentFor<const SearchSlotScope &> leading, trailing;
};

struct [[pmacro::derive("rstd::Clone")]] EditableSearchBarArgs {
    TextEdit query;
    compose::Action<void(ref<str>)> on_submit;
    String placeholder, semantic_label;
    bool enabled { true }, right_to_left {};
    Option<Color> container_color;
    SearchBarSize size { SearchBarSize::Medium };
    compose::OptionalContentFor<const SearchSlotScope &> leading, trailing;
};

struct [[pmacro::derive("rstd::Clone")]] SearchAppBarArgs {
    TextEdit query;
    NodeRef anchor;
    bool expanded {};
    ClickAction on_open;
    String placeholder, semantic_label;
    bool enabled { true };
    TopAppBarOptions bar;
    SearchBarSize size { SearchBarSize::Medium };
    compose::OptionalContentFor<const SearchSlotScope &> leading, trailing;
    compose::OptionalContentFor<const ButtonContentScope &> navigation, actions;
};

[[vui::compose]]
auto search_bar(SearchBarArgs args) -> compose::Element;
[[vui::compose]]
auto editable_search_bar(EditableSearchBarArgs args) -> compose::Element;
// Use the same query and anchor in SearchView. The caller owns the expansion state.
[[vui::compose]]
auto app_bar_with_search(SearchAppBarArgs args) -> compose::Element;
}
