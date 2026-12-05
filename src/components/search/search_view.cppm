module;
#include <rstd/enum.hpp>

export module vui.material3:components.search.search_view;
export import :components.search.search_bar;
import :components.options;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Content;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class SearchViewMode { FullScreen,
                            Docked };

struct SearchViewOptions {
    SearchViewMode mode { SearchViewMode::FullScreen };
    bool right_to_left {}, show_clear { true };
};

struct SearchViewRequired {
    bool expanded {};
    NodeRef anchor;
    const TextEdit &query;
    Content content;
    ClickAction on_dismiss;
    Action<void(ref<str>)> on_submit;
};

class SearchViewArg {
    RSTD_ENUM(SearchViewArg,
              (Mode, (SearchViewMode value;)),
              (ShowClear, (bool value;)),
              (Placeholder, (String value;)),
              (SemanticLabel, (String value;)),
              (Leading, (SearchSlot value;)),
              (Trailing, (SearchSlot value;)),
              (RightToLeft, (bool value;)),
              (Modifier, (compose::Modifier value;)))

    SearchViewArg(option::RightToLeftArg option) : SearchViewArg(RightToLeft(option.value)) {}
    SearchViewArg(option::ModifierArg option) : SearchViewArg(Modifier(rstd::move(option.value))) {}
};

namespace search_view_option {
inline constexpr detail::ValueKeyword<SearchViewArg, SearchViewMode> mode { SearchViewArg::Mode<SearchViewMode> };
inline constexpr detail::ValueKeyword<SearchViewArg, bool> show_clear { SearchViewArg::ShowClear<bool> };
inline constexpr detail::ValueKeyword<SearchViewArg, String> placeholder { SearchViewArg::Placeholder<String> };
inline constexpr detail::ValueKeyword<SearchViewArg, String> semantic_label { SearchViewArg::SemanticLabel<String> };
inline constexpr detail::SlotKeyword<SearchViewArg, const SearchSlotScope &> leading { SearchViewArg::Leading<SearchSlot> };
inline constexpr detail::SlotKeyword<SearchViewArg, const SearchSlotScope &> trailing { SearchViewArg::Trailing<SearchSlot> };
}

auto search_view(SearchViewRequired required, rstd::initializer_list<SearchViewArg> options = {},
                 source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto search_view(bool expanded, const NodeRef &anchor, const TextEdit &query, Content content, ClickAction dismiss,
                 Action<void(ref<str>)> submit, SearchSlots slots = {}, SearchViewOptions options = {},
                 source_location source = source_location::current()) -> Element;
}
