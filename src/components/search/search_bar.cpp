module vui.material3;
import :components.search.search_bar;
import :components.search.search_header;
import :components.search.search_input;
import :components.buttons.button_surface;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
using namespace tokens::SearchBarTokens;

auto muted(Color color, float opacity) -> Color { return color.modulate({ opacity, opacity, opacity, opacity }); }
}

auto search_bar(SearchBarArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto &query = args.query;
    const auto metrics = search_bar_metrics(args.size);
    require(query.options().single_line, "search query must use a single line"_str, source);
    const auto theme = current_theme();
    const auto value = compose::read(query.value());
    const auto committed = value.text.text();
    auto placeholder = args.placeholder.is_empty() ? l10n::search_bar_placeholder() : rstd::move(args.placeholder);
    const auto empty = committed->is_empty();
    const auto role = empty ? SupportingTextColor : InputTextColor;
    const auto text_color = theme.colors.get(role);
    auto format = theme.typography.get(metrics.input_font).format();
    format.wrap = TextWrap::None;
    format.overflow = TextOverflow::Ellipsis;
    if (args.right_to_left)
        format.alignment = TextAlignment::Right;
    auto display = compose::text(empty ? placeholder.as_str() : committed, source)
                       .format(format)
                       .color(args.enabled ? text_color : muted(theme.colors.on_surface, .38f))
                       .style(NodeStyleBuilder {}
                                  .hit_test_visible(false)
                                  .horizontal(Alignment::Stretch)
                                  .vertical(Alignment::Center)
                                  .build());
    const auto icon_color = [&](ColorRole role) {
        return args.enabled ? theme.colors.get(role) : muted(theme.colors.on_surface, .38f);
    };
    auto leading = args.leading
                       ? args.leading->compose(compose::Key { "search-bar-leading"_str },
                                               { icon_color(LeadingIconColor), metrics.icon_size, args.enabled }, source)
                       : search_symbol(SearchGlyph::Search, metrics.icon_size, icon_color(LeadingIconColor));
    Option<Element> trailing;
    if (args.trailing)
        trailing = Some(args.trailing->compose(compose::Key { "search-bar-trailing"_str },
                                               { icon_color(TrailingIconColor), metrics.icon_size, args.enabled }, source));
    auto header = search_header(rstd::move(display), Some(rstd::move(leading)), rstd::move(trailing), metrics,
                                args.right_to_left, source);
    const auto shape = theme.shapes.get(ContainerShape);
    const ButtonStyle style { .container = args.container_color.unwrap_or(theme.colors.get(ContainerColor)),
                              .content = theme.colors.get(InputTextColor),
                              .focus = theme.colors.get(FocusIndicatorColor),
                              .disabled_container = muted(theme.colors.on_surface, .12f),
                              .disabled_content = muted(theme.colors.on_surface, .38f),
                              .content_padding = {},
                              .outline_width = 0,
                              .minimum_width = 0,
                              .container_height = metrics.height };
    auto bar = container_surface(rstd::move(header), Some(rstd::move(args.on_open)), style, shape, theme.motion,
                                 { .enabled = args.enabled,
                                   .indication = { .focus = ButtonFocusIndication::InsetRing },
                                   .right_to_left = args.right_to_left },
                                 None<Scalar>(), source, true)
                   .style(NodeStyleBuilder {}
                              .horizontal(Alignment::Stretch)
                              .vertical(Alignment::Stretch)
                              .max_width(search_bar_max_width)
                              .max_height(metrics.height)
                              .enabled(args.enabled)
                              .build())
                   .reference(NodeRef(args.anchor));
    auto description = semantics(
        { .label = Some(args.semantic_label.is_empty() ? rstd::move(placeholder) : rstd::move(args.semantic_label)),
          .value = Some(String::make(committed)),
          .expanded = args.expanded });
    return compose::Stack { { rstd::move(bar).modifier(compose::Modifier {}.then(rstd::move(description))) }, source }
        .style(NodeStyleBuilder {}.width(search_bar_default_width).hit_self(false).build());
}

auto editable_search_bar(EditableSearchBarArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto &query = args.query;
    const auto metrics = search_bar_metrics(args.size);
    const auto theme = current_theme();
    const auto focus = *require(remember_focus_requester().get());
    const auto value = compose::read(query.value());
    auto placeholder = args.placeholder.is_empty() ? l10n::search_bar_placeholder() : rstd::move(args.placeholder);
    const auto format = theme.typography.get(metrics.input_font).format();
    const auto primary = theme.colors.primary;
    const auto color = [&](ColorRole role) {
        return args.enabled ? theme.colors.get(role) : muted(theme.colors.on_surface, .38f);
    };
    auto field = search_editor(
        query,
        { .appearance = { .format = format,
                          .text = color(InputTextColor),
                          .placeholder = color(SupportingTextColor),
                          .selection = primary.modulate({ .4f, .4f, .4f, .4f }),
                          .caret = primary,
                          .composition = primary,
                          .caret_width = 2,
                          .caret_blink_rate = 1 },
          .placeholder = placeholder.clone(),
          .semantic_label = args.semantic_label.is_empty() ? rstd::move(placeholder) : rstd::move(args.semantic_label),
          .submitted = Some(TextFieldSubmitAction { [submit = args.on_submit](const TextEditState &state) {
              submit(state.text.text());
          } }) },
        focus, args.enabled, args.right_to_left, source);
    auto leading = args.leading ? args.leading->compose(compose::Key { "search-input-leading"_str },
                                                        { color(LeadingIconColor), metrics.icon_size, args.enabled }, source)
                                : search_symbol(SearchGlyph::Search, metrics.icon_size, color(LeadingIconColor));
    Vec<Element> actions;
    if (args.enabled && !value.display.text()->is_empty()) {
        actions.push(search_action(SearchGlyph::Clear, l10n::search_clear_label(), color(TrailingIconColor),
                                   clear_search_query(query, focus), args.right_to_left, metrics));
    }
    if (args.trailing)
        actions.push(args.trailing->compose(compose::Key { "search-input-trailing"_str },
                                            { color(TrailingIconColor), metrics.icon_size, args.enabled }, source));
    Option<Element> trailing;
    if (!actions.is_empty())
        trailing = Some<Element>(compose::Row { rstd::move(actions) });
    auto header = search_header(rstd::move(field), Some(rstd::move(leading)), rstd::move(trailing), metrics,
                                args.right_to_left, source);
    auto body = focus_properties(
        rstd::move(header).style(NodeStyleBuilder {}
                                     .horizontal(Alignment::Stretch)
                                     .height(metrics.height)
                                     .background(args.container_color.unwrap_or(theme.colors.get(ContainerColor)))
                                     .radius(metrics.height / 2)
                                     .enabled(args.enabled)
                                     .hit_self(false)
                                     .build()),
        { .retain_on_pointer_press_inside = true });
    return compose::Stack { { rstd::move(body) }, source }.style(
        NodeStyleBuilder {}.width(search_bar_default_width).hit_self(false).build());
}

auto app_bar_with_search(SearchAppBarArgs args) -> Element {
    args.bar.variant = TopAppBarVariant::Search;
    args.bar.search_height = Some(search_bar_metrics(args.size).height);
    auto input = SearchBarArgs {
        .query = rstd::move(args.query),
        .anchor = args.anchor,
        .on_open = rstd::move(args.on_open),
        .placeholder = rstd::move(args.placeholder),
        .semantic_label = rstd::move(args.semantic_label),
        .enabled = args.enabled,
        .right_to_left = args.bar.right_to_left,
        .container_color = Some(Color { 0, 0, 0, 0 }),
        .expanded = Some(bool(args.expanded)),
        .size = args.size,
        .leading = rstd::move(args.leading),
        .trailing = rstd::move(args.trailing),
    };
    return top_app_bar({
        .options = rstd::move(args.bar),
        .navigation = rstd::move(args.navigation),
        .actions = rstd::move(args.actions),
        .search_content = [input = rstd::move(input)] {
            return search_bar(rstd::as<rstd::clone::Clone>(input).clone())
                .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
        },
    });
}
}
