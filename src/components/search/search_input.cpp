module vui.material3;
import :components.search.search_input;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
auto search_editor(const TextEdit &query, BasicTextFieldOptions options, FocusRequester focus, bool enabled, bool rtl,
                   source_location source) -> Element {
    require(query.options().single_line, "search query must use a single line"_str, source);
    options.appearance.format.wrap = TextWrap::None;
    if (rtl)
        options.appearance.format.alignment = TextAlignment::Right;
    options.read_only = !enabled;
    options.max_lines = 1;
    options.input_action = TextInputAction::Search;
    auto editor = basic_text_field(query, rstd::move(options), source)
                      .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch)
                                 .enabled(enabled).build());
    return focus_requester(rstd::move(editor), focus);
}

auto clear_search_query(const TextEdit &query, FocusRequester focus, Option<ClickAction> cleared) -> ClickAction {
    return ClickAction{[model = query.clone(), focus, cleared = rstd::move(cleared)]() mutable {
        if (!model.cancel_composition() || !model.set_text(""_str))
            return;
        (void)focus.request_focus();
        if (cleared)
            (*cleared)();
    }};
}
}
