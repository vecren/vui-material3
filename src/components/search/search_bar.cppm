export module vui.material3:components.search.search_bar;
export import :components.buttons.button;
import :styles.theme;
import :components.navigation.top_app_bar;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct SearchSlotScope {
    Color color;
    Scalar icon_size;
    bool enabled;
    auto operator==(const SearchSlotScope &) const -> bool = default;
};
using SearchSlot = ContentFor<const SearchSlotScope &>;

struct SearchSlots {
    String placeholder, semantic_label;
    Option<SearchSlot> leading, trailing;

    auto clone() const -> SearchSlots {
        return {placeholder.clone(), semantic_label.clone(), leading ? Some(SearchSlot(*leading)) : None<SearchSlot>(),
                trailing ? Some(SearchSlot(*trailing)) : None<SearchSlot>()};
    }
};

struct SearchBarOptions {
    bool enabled{true}, right_to_left{};
    Option<Color> container_color;
    Option<bool> expanded;
};

[[vui::compose]]
auto search_bar(const TextEdit &query, const NodeRef &anchor, ClickAction open, SearchSlots slots = {},
                SearchBarOptions options = {}, source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto search_bar(const TextEdit &query, compose::Action<void(ref<str>)> submit, SearchSlots slots = {},
                SearchBarOptions options = {}, source_location source = source_location::current()) -> Element;

struct SearchAppBarSlots {
    SearchSlots input;
    Option<ButtonSlot> navigation, actions;

    auto clone() const -> SearchAppBarSlots {
        return {input.clone(), navigation ? Some(ButtonSlot(*navigation)) : None<ButtonSlot>(),
                actions ? Some(ButtonSlot(*actions)) : None<ButtonSlot>()};
    }
};

// Use the same query and anchor in SearchView. The caller owns the expansion state.
[[vui::compose]]
auto app_bar_with_search(const TextEdit &query, const NodeRef &anchor, bool expanded, ClickAction open,
                         SearchAppBarSlots slots = {}, TopAppBarOptions bar = {}, SearchBarOptions options = {},
                         source_location source = source_location::current()) -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::SearchSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::SearchSlots> {
    auto clone() const -> vui::material3::SearchSlots { return this->self().clone(); }
};

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::SearchAppBarSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::SearchAppBarSlots> {
    auto clone() const -> vui::material3::SearchAppBarSlots { return this->self().clone(); }
};
