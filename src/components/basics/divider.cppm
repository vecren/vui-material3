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
    friend auto operator==(const DividerOptions &, const DividerOptions &) -> bool = default;
};

[[vui::compose]]
auto horizontal_divider(DividerOptions options = {}) -> Element;
[[vui::compose]]
auto vertical_divider(DividerOptions options = {}) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::DividerOptions> = true;
