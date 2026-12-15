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
    Serial hover_delay_ns { 300'000'000 };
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

struct [[pmacro::derive("rstd::Clone")]] PlainTooltipArgs {
    String label;
    TooltipStyle style;
};

[[vui::compose]]
auto plain_tooltip(PlainTooltipArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] RichTooltipArgs {
    TooltipStyle style;
    compose::OptionalContent title;
    compose::OptionalContent action;
    compose::Content content;
};

[[vui::compose]]
auto rich_tooltip(RichTooltipArgs args) -> Element;
}

namespace vui::material3 {
auto tooltip_position(Rect anchor, Rect available, Size content, TooltipOptions options) -> Point;
}

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::plain_tooltip>;
