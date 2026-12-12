module vui.material3;
import :styles.text;
import :styles.surface_context;

using namespace rstd::prelude;

namespace vui::material3 {
namespace {
const compose::CompositionLocal<Option<TextFormatValue>> content_text_style { None<TextFormatValue>() };
}

auto text(TextArgs args) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto style = compose::read(content_text_style);
    const auto theme = current_theme();
    const auto inherit = args.role == TypographyRole::Count;
    const auto typography = theme.typography.get(inherit ? TypographyRole::BodyLarge : args.role);
    const auto format = style && inherit ? style->view() : typography.format();
    const auto color = args.color ? *args.color : detail::inherited_content_color(context, theme.colors);
    auto label = compose::text(args.value.as_str(), source).format(format).color(color).hit_test_visible(false);
    return compose::with_semantics(rstd::move(label),
                                   { .role = SemanticsRole::Text, .label = rstd::move(args.value) });
}

auto detail::provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element {
    return compose::provide({ content_text_style.provides(Some(TextFormatValue(format))), detail::content_color_binding(color) },
                            rstd::move(content));
}
}
