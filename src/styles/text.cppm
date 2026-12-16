export module vui.material3:styles.text;
import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] TextArgs {
    String value;
    TypographyRole role { TypographyRole::Count };
    Option<Color> color {};
    compose::Modifier modifier {};
    Option<TextAlignment> alignment {};
    Option<Index> max_lines {};
    Option<TextOverflow> overflow {};
    Option<TextWrap> wrap {};
    Option<TextFormatValue> style {};
    auto operator==(const TextArgs &) const -> bool = default;
};

[[vui::compose]]
auto text(TextArgs args) -> Element;

auto provide_text_style(const TextFormatValue &format, Color color, compose::Content content,
                        source_location source = source_location::current()) -> Element;

namespace detail {
auto provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element;
}
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::TextArgs> = true;
