module vui.material3:components.search.search_input;
import :components.search.search_bar;

using namespace rstd::prelude;
using vui::compose::BasicTextFieldOptions;
using vui::compose::Element;
using vui::compose::FocusRequester;

namespace vui::material3 {
auto search_editor(const TextEdit &query, BasicTextFieldOptions options, FocusRequester focus, bool enabled, bool rtl,
                   source_location source) -> Element;

auto clear_search_query(const TextEdit &query, FocusRequester focus, Option<ClickAction> cleared = {}) -> ClickAction;
}
