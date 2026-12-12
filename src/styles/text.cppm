export module vui.material3:styles.text;
import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] TextArgs {
    String value;
    TypographyRole role { TypographyRole::Count };
    Option<Color> color;
    auto operator==(const TextArgs &) const -> bool = default;
};

[[vui::compose]]
auto text(TextArgs args) -> Element;

namespace detail {
auto provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element;
}
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::TextArgs> = true;
