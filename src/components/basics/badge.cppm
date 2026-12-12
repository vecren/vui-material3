export module vui.material3:components.basics.badge;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] BadgeArgs {
    String label;
    Option<Index> count;
    Option<Color> container_color, content_color;
    // Describe the badge in the context of its anchor, including status for a dot badge.
    String semantic_label;
    Option<Index> max_count { Some(Index(999)) };
    friend auto operator==(const BadgeArgs &, const BadgeArgs &) -> bool = default;
};

enum class BadgePlacement { TopEnd,
                            TopStart };

struct BadgedBoxArgs {
    Element anchor, badge;
    BadgePlacement placement { BadgePlacement::TopEnd };
    bool right_to_left {};
};

[[vui::compose]]
auto badge(BadgeArgs args = {}) -> Element;
[[vui::compose]]
auto badged_box(BadgedBoxArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::BadgeArgs> = true;
