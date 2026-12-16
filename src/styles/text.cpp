module vui.material3;
import :styles.text;
import :styles.surface_context;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
const compose::CompositionLocal<Option<TextFormatValue>> content_text_style { None<TextFormatValue>() };
}

auto text(TextArgs args) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto theme = current_theme();
    if (!args.style && args.role == TypographyRole::Count)
        args.style = compose::read(content_text_style);
    const auto typography = theme.typography.get(args.role == TypographyRole::Count ? TypographyRole::BodyLarge : args.role);
    auto format = args.style ? args.style->view() : typography.format();
    if (args.alignment)
        format.alignment = *args.alignment;
    if (args.max_lines)
        format.max_lines = *args.max_lines;
    if (args.overflow)
        format.overflow = *args.overflow;
    if (args.wrap)
        format.wrap = *args.wrap;
    const auto color = args.color ? *args.color : detail::inherited_content_color(context, theme.colors);
    auto label = compose::text(args.value.as_str(), source).format(format).color(color).hit_test_visible(false);
    return compose::with_semantics(rstd::move(label),
                                   { .role = SemanticsRole::Text, .label = rstd::move(args.value) })
        .modifier(args.modifier);
}

auto provide_text_style(const TextFormatValue &format, Color color, compose::Content content,
                        source_location source) -> Element {
    return detail::provide_text_style(content.compose(compose::Key { "styled-text"_str }, source), format, color);
}

auto detail::provide_text_style(Element content, const TextFormatValue &format, Color color) -> Element {
    return compose::provide({ content_text_style.provides(Some(TextFormatValue(format))), detail::content_color_binding(color) },
                            rstd::move(content));
}
}
