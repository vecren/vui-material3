export module vui.material3:components.lists.list_item_expansion;
import :styles.theme;

using rstd::source_location;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
[[vui::compose]]
auto list_item_expansion(bool expanded, Content content, source_location source = source_location::current())
    -> Element;
}
