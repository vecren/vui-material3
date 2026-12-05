export module vui.material3:components.search.search_view;
export import :components.search.search_bar;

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

[[vui::compose]]
auto search_view(bool expanded, const NodeRef &anchor, const TextEdit &query, Content content, ClickAction dismiss,
                 Action<void(ref<str>)> submit, SearchSlots slots = {}, SearchViewOptions options = {},
                 source_location source = source_location::current()) -> Element;
}
