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

auto text(TextArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto style = compose::read(content_text_style);
    const auto theme = current_theme();
    const auto inherit = args.role == TypographyRole::Count;
    const auto typography = theme.typography.get(inherit ? TypographyRole::BodyLarge : args.role);
    const auto format = style && inherit ? style->format.view() : typography.format();
    const auto color = args.color.unwrap_or(style ? style->color : theme.colors.on_surface);
    auto label = compose::text(args.value.as_str(), source).format(format).color(color).hit_test_visible(false);
    return compose::with_semantics(rstd::move(label),
                                   { .role = SemanticsRole::Text, .label = rstd::move(args.value) });
}

auto detail::provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element {
    return compose::provide({ content_text_style.provides(Some(ContentTextStyle { format, color })) }, rstd::move(content));
}
}
