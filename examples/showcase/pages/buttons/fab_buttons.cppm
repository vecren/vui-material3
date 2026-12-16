module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.fab_buttons;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr PathCommand plus_path[] {
    { PathVerb::Move, { 11, 5 } },
    { PathVerb::Line, { 13, 5 } },
    { PathVerb::Line, { 13, 11 } },
    { PathVerb::Line, { 19, 11 } },
    { PathVerb::Line, { 19, 13 } },
    { PathVerb::Line, { 13, 13 } },
    { PathVerb::Line, { 13, 19 } },
    { PathVerb::Line, { 11, 19 } },
    { PathVerb::Line, { 11, 13 } },
    { PathVerb::Line, { 5, 13 } },
    { PathVerb::Line, { 5, 11 } },
    { PathVerb::Line, { 11, 11 } },
    { PathVerb::Close },
};
constexpr PathCommand close_path[] {
    { PathVerb::Move, { 6, 5 } },
    { PathVerb::Line, { 12, 11 } },
    { PathVerb::Line, { 18, 5 } },
    { PathVerb::Line, { 19, 6 } },
    { PathVerb::Line, { 13, 12 } },
    { PathVerb::Line, { 19, 18 } },
    { PathVerb::Line, { 18, 19 } },
    { PathVerb::Line, { 12, 13 } },
    { PathVerb::Line, { 6, 19 } },
    { PathVerb::Line, { 5, 18 } },
    { PathVerb::Line, { 11, 12 } },
    { PathVerb::Line, { 5, 6 } },
    { PathVerb::Close },
};
constexpr IconPathSegment plus_icon[] { { 0, slice<PathCommand>::from_array(plus_path), {} } };
constexpr IconPathSegment close_icon[] { { 0, slice<PathCommand>::from_array(close_path), {} } };
constexpr VectorIcon plus { slice<IconPathSegment>::from_array(plus_icon) };
constexpr VectorIcon close { slice<IconPathSegment>::from_array(close_icon) };

auto graphic(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot {
        [icon](const ButtonContentScope &value) {
            return symbol(icon, value.icon_size, value.color).unwrap();
        }
    };
}

struct SampleSize {
    ref<str> name;
    FloatingActionButtonSize size;
    FloatingActionButtonColor color;
};

constexpr SampleSize sizes[] {
    { "Small favorite"_str, FloatingActionButtonSize::Small, FloatingActionButtonColor::SecondaryContainer },
    { "Create note"_str, FloatingActionButtonSize::Regular, FloatingActionButtonColor::PrimaryContainer },
    { "Medium search"_str, FloatingActionButtonSize::Medium, FloatingActionButtonColor::TertiaryContainer },
    { "Large favorite"_str, FloatingActionButtonSize::Large, FloatingActionButtonColor::Primary },
};

[[vui::compose]]
auto sample_fab(Index at, VectorIcon icon, vui::material3::ClickAction clicked) -> Element {
    const auto &example = sizes[at];
    return floating_action_button({
        .label = String::make(example.name),
        .on_click = rstd::move(clicked),
        .size = example.size,
        .color = example.color,
        .content = graphic(icon),
    });
}

auto sample_panel(const Theme &theme, Scalar width, Scalar padding, vui::material3::ClickAction clicked) -> Element {
    auto small = sample_fab(0, symbols::favorite(), clicked);
    auto regular = sample_fab(1, plus, clicked);
    auto medium = sample_fab(2, symbols::search(), clicked);
    auto large = sample_fab(3, symbols::favorite(), clicked);
    auto examples = width >= 390
                        ? compose::Row { rstd::move(small), rstd::move(regular), rstd::move(medium), rstd::move(large) }.gap(16)
                        : compose::Column {
                              compose::Row { rstd::move(small), rstd::move(regular) }.gap(14),
                              compose::Row { rstd::move(medium), rstd::move(large) }.gap(14),
                          }
                              .gap(14);
    return panel(rstd::move(examples), theme, width, padding);
}

auto extended_panel(const Theme &theme, Scalar width, Scalar padding, bool expanded, vui::material3::ClickAction toggle,
                    vui::material3::ClickAction clicked) -> Element {
    return panel(
        compose::Column {
            extended_floating_action_button({
                .label = "Search library"_Str,
                .on_click = clicked,
                .expanded = expanded,
                .leading = graphic(symbols::search()),
            }),
            vui::material3::button({
                .label = expanded ? "Collapse extended FAB"_Str : "Expand extended FAB"_Str,
                .on_click = rstd::move(toggle),
                .variant = ButtonVariant::Text,
            }),
            extended_floating_action_button({
                .label = "Settings"_Str,
                .on_click = rstd::move(clicked),
                .size = FloatingActionButtonSize::Medium,
                .color = FloatingActionButtonColor::SecondaryContainer,
                .leading = graphic(symbols::settings()),
            }),
        }
            .gap(12),
        theme,
        width,
        padding);
}

auto menu_panel(const Theme &theme, Scalar width, Scalar padding, bool expanded, Action<void(bool)> changed,
                vui::material3::ClickAction clicked) -> Element {
    auto trigger = toggle_floating_action_button({
        .label = "FAB menu"_Str,
        .checked = expanded,
        .on_change = changed,
        .content =
            [](const ToggleFloatingActionButtonScope &scope) {
                const auto icon = scope.checked_progress < .5 ? plus : close;
                return symbol(icon, scope.content.icon_size, scope.content.color).unwrap();
            },
    });
    const auto choose = vui::material3::ClickAction { [changed, clicked] {
        clicked();
        changed(false);
    } };
    Vec<FabMenuEntry> entries;
    entries.push({ compose::Key { "document"_str }, [choose] {
        return floating_action_button_menu_item({
            .label = "New document"_Str,
            .on_click = choose,
            .leading = graphic(plus),
        });
    } });
    entries.push({ compose::Key { "favorites"_str }, [choose] {
        return floating_action_button_menu_item({
            .label = "Open favorites"_Str,
            .on_click = choose,
            .color = FloatingActionButtonColor::SecondaryContainer,
            .leading = graphic(symbols::favorite()),
        });
    } });
    auto menu = floating_action_button_menu({
        .trigger = rstd::move(trigger),
        .expanded = expanded,
        .on_dismiss_request =
            [changed] {
                changed(false);
            },
        .entries = rstd::move(entries),
    });
    auto anchored = compose::Stack { rstd::move(menu) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::End).vertical(Alignment::End).hit_self(false).build());
    auto demo = compose::Stack { rstd::move(anchored) }.style(
        NodeStyleBuilder {}.width(width - 2 * padding).height(184).hit_self(false).build());
    return panel(rstd::move(demo), theme, width, padding);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto fab_buttons_page(const Theme &theme, Scalar width) -> Element {
    const Scalar padding = width >= 460 ? 20 : 12;
    auto extension = compose::state(true);
    auto menu = compose::state(false);
    auto counter = compose::state(0u);
    const auto expanded = extension.get();
    const auto menu_open = menu.get();
    const auto actions = counter.get();
    auto clicked = vui::material3::ClickAction { [counter] {
        counter.update([](unsigned value) {
                   return value + 1;
               })
            .unwrap();
    } };
    auto examples = sample_panel(theme, width, padding, clicked);
    auto extended = extended_panel(
        theme,
        width,
        padding,
        expanded,
        vui::material3::ClickAction { [extension] {
            extension.update([](bool value) {
                         return !value;
                     })
                .unwrap();
        } },
        clicked);
    auto menu_demo = menu_panel(theme, width, padding, menu_open, Action<void(bool)> { [menu](bool value) {
                                    menu.set(value).unwrap();
                                } },
                                clicked);
    auto sections = elements({
        compose::Column { label("Sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(examples) }.gap(10),
        compose::Column { label("Extended"_str, theme, TypographyRole::TitleLarge), rstd::move(extended) }.gap(10),
        compose::Column { label("Menu"_str, theme, TypographyRole::TitleLarge), rstd::move(menu_demo) }.gap(10),
    });
    if (actions) {
        auto count = rstd::format("{} actions", actions);
        sections.push(label(count.as_str(), theme, TypographyRole::LabelMedium));
    }
    return compose::Column { rstd::move(sections) }.gap(22);
}
} // namespace showcase
