export module vui.material3:components.popups.tooltip_host;
export import :components.popups.tooltip;
import :styles.theme;

using rstd::source_location;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
[[vui::compose]]
auto tooltip_host(Content body, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto tooltip_box(Element anchor, TooltipContent content, TooltipOptions options = {},
                 source_location source = source_location::current()) -> Element;
}
