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

struct [[pmacro::derive("rstd::Clone")]] SearchViewArgs {
    bool expanded {};
    NodeRef anchor;
    TextEdit query;
    ClickAction on_dismiss_request;
    Action<void(ref<str>)> on_submit;
    String placeholder, semantic_label;
    SearchViewMode mode { SearchViewMode::FullScreen };
    SearchBarSize size { SearchBarSize::Medium };
    bool right_to_left {}, show_clear { true };
    compose::Modifier modifier;
    compose::OptionalContentFor<const SearchSlotScope &> leading, trailing;
    Content content;
};

[[vui::compose]]
auto search_view(SearchViewArgs args) -> compose::Element;
}
