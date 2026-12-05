export module vui.material3:components.basics.divider;
import :styles.theme;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using vui::compose::Element;

export namespace vui::material3 {
struct DividerOptions {
    Option<Color> color;
    Scalar thickness { tokens::DividerTokens::Thickness };
    // The vertical divider treats start and end as top and bottom.
    Scalar start_inset {}, end_inset {};
    bool right_to_left {};
};

[[vui::compose]]
auto horizontal_divider(DividerOptions options = {}, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto vertical_divider(DividerOptions options = {}, source_location source = source_location::current()) -> Element;
}
