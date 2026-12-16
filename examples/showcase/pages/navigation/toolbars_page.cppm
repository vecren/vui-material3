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

auto record(Feedback feedback, ref<str> title) -> material3::ClickAction {
    return material3::ClickAction { [feedback, title] {
        feedback.set(title).unwrap();
    } };
}

auto tool_action(Feedback feedback, ref<str> title, VectorIcon icon) -> AppBarItem {
    return app_bar_item(compose::Key { title }, String::make(title), glyph(icon), record(feedback, title));
}

auto editor_actions(Feedback feedback) -> Element {
    Vec<ButtonGroupItem> actions;
    const auto add = [&](ref<str> title, VectorIcon icon) {
        actions.push(toolbar_action({
            .key = compose::Key { title },
            .label = String::make(title),
            .icon = glyph(icon),
            .on_click = record(feedback, title),
            .tooltip = label_tooltip(),
        }));
    };
    add("Find"_str, symbols::search());
    add("Favorite"_str, symbols::favorite());
    add("Previous"_str, symbols::arrow_back());
    add("Next"_str, symbols::arrow_forward());
    add("Settings"_str, symbols::settings());
    return toolbar_actions({ .key = compose::Key { "editor-actions"_str }, .actions = rstd::move(actions) });
}

auto floating_sample(bool expanded, bool vertical, Feedback feedback) -> Element {
    auto create = ToolbarContent { [feedback](const ToolbarScope &colors) {
        return floating_action_button({
            .label = "New layer"_Str,
            .on_click = record(feedback, "New layer"_str),
            .container_color = Some(Color(colors.primary_action)),
            .content_color = Some(Color(colors.on_primary_action)),
            .content = glyph(symbols::add()),
        });
    } };
    return floating_toolbar({
        .options = { .color = vertical ? ToolbarColor::Vibrant : ToolbarColor::Standard,
                     .orientation = vertical ? ToolbarOrientation::Vertical : ToolbarOrientation::Horizontal,
                     .expanded = expanded },
        .floating_action = rstd::move(create),
        .content = [feedback, vertical](const ToolbarScope &) {
            Vec<AppBarItem> actions;
            actions.push(tool_action(feedback, "Previous layer"_str, symbols::arrow_back()));
            actions.push(tool_action(feedback, "Find layer"_str, symbols::search()));
            actions.push(tool_action(feedback, "Next layer"_str, symbols::arrow_forward()));
            AppBarArgs args { .key = compose::Key { "layer-actions"_str }, .items = rstd::move(actions) };
            if (vertical) {
                args.max_item_count = 2;
                return app_bar_column(rstd::move(args));
            }
            return app_bar_row(rstd::move(args));
        },
    });
}
}
}

export namespace showcase {
[[vui::compose]]
auto toolbars_page(const Theme &theme, Scalar width) -> Element {
    auto feedback = compose::state("Ready"_str);
    auto expanded = compose::state(true);
    auto vertical = compose::state(false);
    const bool show_actions = expanded.get();
    const bool is_vertical = vertical.get();
    auto dock = docked_toolbar({
                                   .content = [feedback](const ToolbarScope &) {
                                       return editor_actions(feedback);
                                   },
                               })
                    .style(NodeStyleBuilder {}.width(min(Scalar(218), width - 32)).hit_self(false).build());
    auto expand = button({
        .label = show_actions ? "Collapse"_Str : "Expand"_Str,
        .on_click = [expanded, show_actions] {
            expanded.set(!show_actions).unwrap();
        },
        .variant = ButtonVariant::FilledTonal,
    });
    auto orient = button({
        .label = is_vertical ? "Horizontal"_Str : "Vertical"_Str,
        .on_click = [vertical, is_vertical] {
            vertical.set(!is_vertical).unwrap();
        },
        .variant = ButtonVariant::Outlined,
    });
    auto controls =
        flow_row(elements({ rstd::move(expand), rstd::move(orient) }), { .column_spacing = 8, .row_spacing = 8 });
    auto stage = compose::Stack { floating_sample(show_actions, is_vertical, feedback) }.style(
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
        label(feedback.get(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
    }
        .gap(12);
}
}
