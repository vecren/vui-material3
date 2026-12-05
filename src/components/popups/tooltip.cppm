export module vui.material3:components.popups.tooltip;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class TooltipPlacement { Above,
                              Below,
                              Left,
                              Right,
                              Start,
                              End };

struct TooltipOptions {
    TooltipPlacement placement { TooltipPlacement::Above };
    bool right_to_left {}, interactive {}, enabled { true }, animate { true };
    Scalar gap { 4 };
    Serial hover_delay_ns {};
    // Track mouse hover without making the anchor participate in pointer or focus routing.
    bool passive_hover {};
    auto operator==(const TooltipOptions &) const -> bool = default;
};

struct TooltipScope {
    Action<void()> dismiss;
};
using TooltipContent = ContentFor<const TooltipScope &>;

struct TooltipStyle {
    Option<Color> container_color, content_color, title_color;
    Option<ShapeSpec> shape;
    Option<Scalar> shadow_elevation;
    bool right_to_left {};
};

struct [[pmacro::derive("rstd::Clone")]] RichTooltipSlots {
    Element content;
    Option<Element> title, action;
};

[[vui::compose]]
auto plain_tooltip(String label, TooltipStyle style = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto rich_tooltip(RichTooltipSlots slots, TooltipStyle style = {}, source_location source = source_location::current())
    -> Element;
}

namespace vui::material3 {
auto tooltip_position(Rect anchor, Rect available, Size content, TooltipOptions options) -> Point;
}
