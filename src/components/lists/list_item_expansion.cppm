export module vui.material3:components.lists.list_item_expansion;
import :styles.theme;

using rstd::prelude::Option;
using rstd::source_location;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
struct ListItemExpansionOptions {
    // Start anchors the top, End the bottom, and Center the middle. Stretch is invalid.
    Alignment alignment { Alignment::End };
    // Linear duration for each transition. Zero snaps; an unset duration uses the theme spring.
    Option<Serial> duration_ns;
};

[[vui::compose]]
auto list_item_expansion(bool expanded, Content content, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto list_item_expansion(bool expanded, Content content, ListItemExpansionOptions options,
                         source_location source = source_location::current()) -> Element;
}
