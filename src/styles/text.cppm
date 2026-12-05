export module vui.material3:styles.text;
import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct TextOptions {
    TypographyRole role { TypographyRole::Count };
    Option<Color> color;
};

[[vui::compose]]
auto text(ref<str> value, TextOptions options = {}, source_location source = source_location::current()) -> Element;

namespace detail {
auto provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element;
}
}
