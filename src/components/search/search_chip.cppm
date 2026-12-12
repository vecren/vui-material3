export module vui.material3:components.search.search_chip;
import :components.buttons.button;

using namespace rstd::prelude;

export namespace vui::material3 {
using SearchChipEditAction = compose::Action<void(ref<str>)>;

struct [[pmacro::derive("rstd::Clone")]] SearchChipArgs {
    TextEdit query;
    String placeholder, semantic_label;
    // Runs only for an explicit clear action, after updating the caller's TextEdit.
    compose::OptionalAction<void()> on_clear;
    compose::OptionalAction<void(const TextEditState &)> on_submit;
    // A delayed edit is cancelled by submit or clear.
    compose::OptionalAction<void(ref<str>)> on_edit;
    Serial edit_idle_ns {};
    bool enabled { true }, right_to_left {};
};

[[vui::compose]]
auto search_chip(SearchChipArgs args) -> compose::Element;
}
