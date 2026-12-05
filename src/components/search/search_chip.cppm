export module vui.material3:components.search.search_chip;
import :components.buttons.button;

using namespace rstd::prelude;

export namespace vui::material3 {
using SearchChipEditAction = compose::Action<void(ref<str>)>;

struct [[pmacro::derive("rstd::Clone")]] SearchChipOptions {
    String placeholder, semantic_label;
    bool enabled{true}, right_to_left{};
    // Runs only for an explicit clear action, after updating the caller's TextEdit.
    Option<ClickAction> cleared;
    Option<compose::TextFieldSubmitAction> submitted;
    // Delivers committed user edits after idle; the clear button delivers immediately.
    Option<SearchChipEditAction> edited;
    Serial edit_idle_ns{1'000'000'000};
};

[[vui::compose]]
auto search_chip(const TextEdit &query, SearchChipOptions options = {},
                 source_location source = source_location::current()) -> compose::Element;
}
