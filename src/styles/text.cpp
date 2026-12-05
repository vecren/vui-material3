module vui.material3;
import :styles.text;

using namespace rstd::prelude;

namespace vui::material3 {
namespace {
struct ContentTextStyle {
    TextFormatValue format;
    Color color;
};

const compose::CompositionLocal<Option<ContentTextStyle>> content_text_style { None<ContentTextStyle>() };
}

auto text(ref<str> value, TextOptions options, source_location source) -> Element {
    const auto local = compose::read(content_text_style);
    const auto &style = local.value();
    const auto theme = compose::require(current_theme());
    const auto inherit = options.role == TypographyRole::Count;
    const auto typography = theme.typography.get(inherit ? TypographyRole::BodyLarge : options.role);
    const auto format = style && inherit ? style->format.view() : typography.format();
    const auto color = options.color.unwrap_or(style ? style->color : theme.colors.on_surface);
    return compose::with_semantics(compose::text(value, source).format(format).color(color).hit_test_visible(false),
                                   { .role = SemanticsRole::Text, .label = String::make(value) });
}

auto detail::provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element {
    return compose::provide({ content_text_style.provides(Some(ContentTextStyle { format, color })) }, rstd::move(content));
}
}
