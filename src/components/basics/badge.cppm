export module vui.material3:components.basics.badge;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] BadgeOptions {
    Option<Color> container_color, content_color;
    // Describe the badge in the context of its anchor, including status for a dot badge.
    String semantic_label;
    Option<Index> max_count { Some(Index(999)) };
};

enum class BadgePlacement { TopEnd,
                            TopStart };

struct BadgedBoxOptions {
    BadgePlacement placement { BadgePlacement::TopEnd };
    bool right_to_left {};
};

[[vui::compose]]
auto badge(BadgeOptions options = {}, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto badge(String label, BadgeOptions options = {}, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto badge(Index count, BadgeOptions options = {}, source_location source = source_location::current()) -> Element;

// The badge is positioned outside the anchor without increasing its layout size.
[[vui::compose]]
auto badged_box(Element anchor, Element badge, BadgedBoxOptions options = {},
                source_location source = source_location::current()) -> Element;
}
