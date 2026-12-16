export module vui.material3:components.popups.tooltip_host;
export import :components.popups.tooltip;
import :styles.theme;

using rstd::source_location;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] TooltipHostArgs {
    Content content;
};

[[vui::compose]]
auto tooltip_host(TooltipHostArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] TooltipBoxArgs {
    Element anchor;
    TooltipOptions options;
    TooltipContent content;
    compose::Modifier modifier;
};

[[vui::compose]]
auto tooltip_trigger(TooltipContent content, TooltipOptions options = {}) -> compose::Modifier;

[[vui::compose]]
auto tooltip_box(TooltipBoxArgs args) -> Element;
}

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::tooltip_box>;
