export module vui.material3.showcase:pages.navigation.toolbars_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

namespace showcase {
namespace {
using Feedback = compose::State<ref<str>>;

auto glyph(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot { [icon](const ButtonContentScope &scope) -> Element {
        return symbol(icon, scope.icon_size, scope.color).unwrap();
    } };
}

auto record(Feedback feedback, ref<str> title) -> ClickAction {
    return ClickAction { [feedback, title] {
        feedback.set(title).unwrap();
    } };
}

auto editor_actions(const Theme &theme, const ToolbarScope &colors, Feedback feedback) -> Element {
    struct ActionSample {
        ref<str> name;
        VectorIcon (*icon)();
    };
    constexpr ActionSample samples[] { { "Find"_str, symbols::search },
                                       { "Favorite"_str, symbols::favorite },
                                       { "Previous"_str, symbols::arrow_back },
                                       { "Next"_str, symbols::arrow_forward },
                                       { "Settings"_str, symbols::settings } };
    Vec<ButtonGroupItem> actions;
    auto style = icon_button_style(theme);
    style.content = colors.content;
    for (const auto &sample : samples) {
        auto clicked = record(feedback, sample.name);
        actions.push({ compose::Key { sample.name },
                       ButtonGroupItemSlot { [sample, clicked, style](const ButtonGroupItemScope &) {
                           return icon_button(String::make(sample.name), glyph(sample.icon()), clicked, { .style = Some(vui::material3::ButtonStyle(style)) });
                       } },
                       ButtonGroupMenuSlot { [sample, clicked](ClickAction close) {
                           return dropdown_menu_item({ .label = String::make(sample.name) }, ClickAction { [clicked, close] {
                                                         clicked();
                                                         close();
                                                     } });
                       } },
                       { .preferred_width = 48, .compression_limit = 0 } });
    }
    return toolbar_actions(compose::Key { "editor-actions"_str }, rstd::move(actions));
}

auto floating_sample(const Theme &theme, bool expanded, bool vertical, Feedback feedback) -> Element {
    auto item = [theme, feedback](ref<str> title, VectorIcon icon) {
        return ToolbarContent { [theme, title, icon, feedback](const ToolbarScope &colors) {
            auto style = icon_button_style(theme);
            style.content = colors.content;
            return icon_button(String::make(title), glyph(icon), record(feedback, title), { .style = Some(style) });
        } };
    };
    auto create = ToolbarContent { [feedback](const ToolbarScope &colors) {
        return floating_action_button("New layer"_Str, glyph(symbols::add()), record(feedback, "New layer"_str), { .container_color = Some(Color(colors.primary_action)), .content_color = Some(Color(colors.on_primary_action)) });
    } };
    return floating_toolbar({ .content = item("Find layer"_str, symbols::search()),
                              .leading = Some(item("Previous layer"_str, symbols::arrow_back())),
                              .trailing = Some(item("Next layer"_str, symbols::arrow_forward())),
                              .floating_action = Some(rstd::move(create)) },
                            { .color = vertical ? ToolbarColor::Vibrant : ToolbarColor::Standard,
                              .orientation = vertical ? ToolbarOrientation::Vertical : ToolbarOrientation::Horizontal,
                              .expanded = expanded });
}
}
}

export namespace showcase {
[[vui::compose]]
auto toolbars_page(const Theme &theme, Scalar width) -> Element {
    auto feedback = compose::state("Ready"_str);
    auto expanded = compose::state(true);
    auto vertical = compose::state(false);
    const bool show_actions = compose::read(expanded.value()).value();
    const bool is_vertical = compose::read(vertical.value()).value();
    auto dock = docked_toolbar({ .content = ToolbarContent { [theme, feedback](const ToolbarScope &colors) {
                                     return editor_actions(theme, colors, feedback);
                                 } } })
                    .style(NodeStyleBuilder {}.width(min(Scalar(218), width - 32)).hit_self(false).build());
    auto expand = button(show_actions ? "Collapse"_Str : "Expand"_Str,
                         ClickAction { [expanded, show_actions] {
                             expanded.set(!show_actions).unwrap();
                         } },
                         { .variant = ButtonVariant::FilledTonal });
    auto orient = button(is_vertical ? "Horizontal"_Str : "Vertical"_Str,
                         ClickAction { [vertical, is_vertical] {
                             vertical.set(!is_vertical).unwrap();
                         } },
                         { .variant = ButtonVariant::Outlined });
    auto controls =
        flow_row(elements({ rstd::move(expand), rstd::move(orient) }), { .column_spacing = 8, .row_spacing = 8 });
    auto stage = compose::Stack { floating_sample(theme, show_actions, is_vertical, feedback) }.style(
        NodeStyleBuilder {}
            .width(width - 32)
            .height(is_vertical ? 250 : 96)
            .background(theme.colors.surface_container_low)
            .radius(16)
            .padding(12)
            .build());
    return compose::Column {
        label("Docked toolbar"_str, theme, TypographyRole::TitleMedium),
        panel(rstd::move(dock), theme, width, 16),
        label("Floating toolbar"_str, theme, TypographyRole::TitleMedium),
        panel(compose::Column { rstd::move(controls), rstd::move(stage) }.gap(12), theme, width, 16),
        label(compose::read(feedback.value()).value(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
    }
        .gap(12);
}
}
