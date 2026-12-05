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

auto search_bar(const TextEdit &query, const NodeRef &anchor, ClickAction open, SearchSlots slots,
                SearchBarOptions options, source_location source) -> Element {
    require(query.options().single_line, "search query must use a single line"_str, source);
    const auto theme = require(current_theme(), source);
    const auto value = compose::read(query.value()).value();
    const auto committed = value.text.text();
    auto placeholder = slots.placeholder.is_empty() ? l10n::search_bar_placeholder() : rstd::move(slots.placeholder);
    const auto empty = committed->is_empty();
    const auto role = empty ? SupportingTextColor : InputTextColor;
    const auto text_color = theme.colors.get(role);
    auto format = theme.typography.get(InputTextFont).format();
    format.wrap = TextWrap::None;
    format.overflow = TextOverflow::Ellipsis;
    if (options.right_to_left)
        format.alignment = TextAlignment::Right;
    auto display = compose::text(empty ? placeholder.as_str() : committed, source)
                       .format(format)
                       .color(options.enabled ? text_color : muted(theme.colors.on_surface, .38f))
                       .style(NodeStyleBuilder {}
                                  .hit_test_visible(false)
                                  .horizontal(Alignment::Stretch)
                                  .vertical(Alignment::Center)
                                  .build());
    const auto icon_color = [&](ColorRole role) {
        return options.enabled ? theme.colors.get(role) : muted(theme.colors.on_surface, .38f);
    };
    auto leading = slots.leading
                       ? slots.leading->compose(compose::Key { "search-bar-leading"_str },
                                                { icon_color(LeadingIconColor), IconSize, options.enabled },
                                                source)
                       : search_symbol(SearchGlyph::Search, IconSize, icon_color(LeadingIconColor));
    Option<Element> trailing;
    if (slots.trailing)
        trailing = Some(slots.trailing->compose(compose::Key { "search-bar-trailing"_str },
                                                { icon_color(TrailingIconColor), IconSize, options.enabled },
                                                source));
    auto header = search_header(rstd::move(display), Some(rstd::move(leading)), rstd::move(trailing), ContainerHeight, options.right_to_left, source);
    const auto shape = theme.shapes.get(ContainerShape);
    const ButtonStyle style { .container = options.container_color.unwrap_or(theme.colors.get(ContainerColor)),
                              .content = theme.colors.get(InputTextColor),
                              .focus = theme.colors.get(FocusIndicatorColor),
                              .disabled_container = muted(theme.colors.on_surface, .12f),
                              .disabled_content = muted(theme.colors.on_surface, .38f),
                              .content_padding = {},
                              .outline_width = 0,
                              .minimum_width = 0,
                              .container_height = ContainerHeight };
    auto bar = container_surface(rstd::move(header), Some(rstd::move(open)), style, shape, theme.motion, { .enabled = options.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing }, .right_to_left = options.right_to_left }, None<Scalar>(), source, true)
                   .style(NodeStyleBuilder {}
                              .horizontal(Alignment::Stretch)
                              .vertical(Alignment::Stretch)
                              .max_width(search_bar_max_width)
                              .enabled(options.enabled)
                              .build())
                   .reference(NodeRef(anchor));
    auto description = semantics({ .label = Some(slots.semantic_label.is_empty() ? rstd::move(placeholder) : rstd::move(slots.semantic_label)),
                                   .value = Some(String::make(committed)),
                                   .expanded = options.expanded });
    return compose::Stack { { rstd::move(bar).modifier(compose::Modifier {}.then(rstd::move(description))) }, source }.style(
        NodeStyleBuilder {}.width(search_bar_default_width).hit_self(false).build());
}

auto search_bar(const TextEdit &query, compose::Action<void(ref<str>)> submit, SearchSlots slots,
                SearchBarOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto focus = *require(remember<FocusRequester>([] {
                                    return FocusRequester {};
                                }).get());
    const auto value = compose::read(query.value()).value();
    auto placeholder = slots.placeholder.is_empty() ? l10n::search_bar_placeholder() : rstd::move(slots.placeholder);
    const auto format = theme.typography.get(InputTextFont).format();
    const auto primary = theme.colors.primary;
    const auto color = [&](ColorRole role) {
        return options.enabled ? theme.colors.get(role) : muted(theme.colors.on_surface, .38f);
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
          .semantic_label = slots.semantic_label.is_empty() ? rstd::move(placeholder) : rstd::move(slots.semantic_label),
          .submitted = Some(TextFieldSubmitAction {
              [submit](const TextEditState &state) {
                  submit(state.text.text());
              } }) },
        focus,
        options.enabled,
        options.right_to_left,
        source);
    auto leading = slots.leading
                       ? slots.leading->compose(compose::Key { "search-input-leading"_str },
                                                { color(LeadingIconColor), IconSize, options.enabled },
                                                source)
                       : search_symbol(SearchGlyph::Search, IconSize, color(LeadingIconColor));
    Vec<Element> actions;
    if (options.enabled && !value.display.text()->is_empty()) {
        actions.push(icon_button(
            l10n::search_clear_label(),
            ButtonSlot { [ink = color(TrailingIconColor)](const ButtonContentScope &scope) {
                return search_symbol(SearchGlyph::Clear, scope.icon_size, ink);
            } },
            clear_search_query(query, focus)));
    }
    if (slots.trailing)
        actions.push(slots.trailing->compose(compose::Key { "search-input-trailing"_str },
                                             { color(TrailingIconColor), IconSize, options.enabled },
                                             source));
    Option<Element> trailing;
    if (!actions.is_empty())
        trailing = Some<Element>(compose::Row { rstd::move(actions) });
    auto header = search_header(rstd::move(field), Some(rstd::move(leading)), rstd::move(trailing), ContainerHeight, options.right_to_left, source);
    auto body = focus_properties(
        rstd::move(header).style(NodeStyleBuilder {}
                                     .horizontal(Alignment::Stretch)
                                     .height(ContainerHeight)
                                     .background(options.container_color.unwrap_or(theme.colors.get(ContainerColor)))
                                     .radius(ContainerHeight / 2)
                                     .enabled(options.enabled)
                                     .hit_self(false)
                                     .build()),
        { .retain_on_pointer_press_inside = true });
    return compose::Stack { { rstd::move(body) }, source }.style(
        NodeStyleBuilder {}.width(search_bar_default_width).hit_self(false).build());
}

auto app_bar_with_search(const TextEdit &query, const NodeRef &anchor, bool expanded, ClickAction open,
                         SearchAppBarSlots slots, TopAppBarOptions bar, SearchBarOptions options,
                         source_location source) -> Element {
    bar.variant = TopAppBarVariant::Search;
    options.right_to_left = bar.right_to_left;
    options.expanded = Some(bool(expanded));
    options.container_color = Some(Color { 0, 0, 0, 0 });
    auto input = ButtonSlot { [query = query.clone(), anchor, open, slots = rstd::move(slots.input), options, source] [[vui::compose]] (const ButtonContentScope &) mutable -> Element {
        return search_bar(query, anchor, open, slots.clone(), options, source)
            .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
    } };
    return top_app_bar({ .navigation = rstd::move(slots.navigation),
                         .actions = rstd::move(slots.actions),
                         .search_content = Some(rstd::move(input)) },
                       bar,
                       source);
}
}
