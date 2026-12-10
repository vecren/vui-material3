module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.icon_toggle_buttons;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

export namespace showcase {
struct IconToggleButtonsState {
    unsigned icon_checked {}, checked {};
    friend auto operator==(const IconToggleButtonsState &, const IconToggleButtonsState &) -> bool = default;
};
}

namespace showcase {
namespace {
using ToggleSample = Action<void(Index, bool)>;

auto icon_slot(VectorIcon icon, Scalar fill = 0) -> ButtonSlot {
    return ButtonSlot { [icon, fill](const ButtonContentScope &scope) {
        return symbol(icon, scope.icon_size, scope.color, fill).unwrap();
    } };
}

auto section(ref<str> title, Element examples, const Theme &theme, Scalar width, Scalar padding) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleLarge),
                             panel(rstd::move(examples), theme, width, padding) }
        .gap(10);
}

auto icon_samples(IconToggleButtonsState state, ToggleSample on_toggle, ClickAction on_click) -> Element {
    struct Sample {
        IconButtonVariant variant;
        ref<str> action, toggle;
        VectorIcon (*icon)();
    };
    constexpr Sample samples[] {
        { IconButtonVariant::Standard, "Search icons"_str, "Toggle favorites"_str, symbols::search },
        { IconButtonVariant::Filled, "Go to home"_str, "Toggle home"_str, symbols::home },
        { IconButtonVariant::FilledTonal, "Open settings"_str, "Toggle settings"_str, symbols::settings },
        { IconButtonVariant::Outlined, "Continue"_str, "Toggle forward"_str, symbols::arrow_forward },
    };
    Vec<Element> commands, toggles;
    for (Index index = 0; index < 4; ++index) {
        const auto &sample = samples[index];
        const bool checked = (state.icon_checked & (1u << index)) != 0;
        commands.push(icon_button(
            { .label = String::make(sample.action), .on_click = on_click, .content = icon_slot(sample.icon()) },
            { icon_button_option::variant = sample.variant }));
        toggles.push(icon_toggle_button(
            {
                .label = String::make(sample.toggle),
                .checked = checked,
                .on_change = Action<void(bool)> { [index, on_toggle](bool next) {
                    on_toggle(index, next);
                } },
                .content = icon_slot(symbols::favorite(), checked ? 1 : 0),
            },
            { icon_button_option::variant = sample.variant }));
    }
    return compose::Column { compose::Row { rstd::move(commands) }.gap(8), compose::Row { rstd::move(toggles) }.gap(8) }.gap(8);
}

auto animated_icon_samples(const Theme &theme, IconToggleButtonsState state, ToggleSample on_toggle,
                           ClickAction on_click) -> Element {
    constexpr Index toggle_index = 4;
    const bool checked = (state.icon_checked & (1u << toggle_index)) != 0;
    const auto shapes = icon_button_metrics(theme).shapes;
    return compose::Row {
        icon_button(
            { .label = "Animated search"_Str, .on_click = rstd::move(on_click), .content = icon_slot(symbols::search()) },
            { icon_button_option::variant = IconButtonVariant::Filled, icon_button_option::shapes = shapes }),
        icon_toggle_button(
            {
                .label = "Animated favorite"_Str,
                .checked = checked,
                .on_change = Action<void(bool)> { [on_toggle](bool value) {
                    on_toggle(toggle_index, value);
                } },
                .content = icon_slot(symbols::favorite(), checked ? 1 : 0),
            },
            { icon_button_option::shapes = shapes, icon_button_option::variant = IconButtonVariant::FilledTonal }),
    }
        .gap(8);
}

auto icon_sizes(Scalar width, ClickAction on_click) -> Element {
    auto xs = icon_button(
        { .label = "Extra small, narrow"_Str, .on_click = on_click, .content = icon_slot(symbols::search()) },
        { icon_button_option::variant = IconButtonVariant::Filled, icon_button_option::size = ButtonSize::ExtraSmall, icon_button_option::width = IconButtonWidth::Narrow, icon_button_option::shape = IconButtonShape::Square });
    auto sm = icon_button(
        { .label = "Small, uniform"_Str, .on_click = on_click, .content = icon_slot(symbols::home()) },
        { icon_button_option::variant = IconButtonVariant::Filled });
    auto md = icon_button(
        { .label = "Medium, wide"_Str, .on_click = on_click, .content = icon_slot(symbols::settings()) },
        { icon_button_option::variant = IconButtonVariant::FilledTonal, icon_button_option::size = ButtonSize::Medium, icon_button_option::width = IconButtonWidth::Wide });
    auto lg = icon_button(
        { .label = "Large, disabled"_Str, .on_click = on_click, .content = icon_slot(symbols::home()) },
        { icon_button_option::variant = IconButtonVariant::Filled, option::enabled = false, icon_button_option::size = ButtonSize::Large, icon_button_option::width = IconButtonWidth::Narrow });
    auto xl = icon_button(
        {
            .label = "Extra large, custom slot"_Str,
            .on_click = rstd::move(on_click),
            .content = ButtonSlot { [](const ButtonContentScope &scope) {
                const auto dot = NodeStyleBuilder {}
                                     .width(scope.icon_size / 3)
                                     .height(scope.icon_size / 3)
                                     .radius(scope.icon_size / 6)
                                     .background(scope.color)
                                     .build();
                return compose::Row {
                    native(LayoutKind::Leaf).style(dot),
                    native(LayoutKind::Leaf).style(dot),
                }
                    .gap(scope.icon_size / 6);
            } },
        },
        { icon_button_option::size = ButtonSize::ExtraLarge, icon_button_option::variant = IconButtonVariant::Outlined });
    if (width >= 480)
        return compose::Row { rstd::move(xs), rstd::move(sm), rstd::move(md), rstd::move(lg), rstd::move(xl) }.gap(10);
    auto small = compose::Row { rstd::move(xs), rstd::move(sm), rstd::move(md) }.gap(8);
    auto large = compose::Row { rstd::move(lg), rstd::move(xl) }.gap(8);
    return compose::Column { rstd::move(small), rstd::move(large) }.gap(8);
}

auto toggle_samples(Scalar width, IconToggleButtonsState state, ToggleSample on_toggle) -> Element {
    struct Sample {
        ButtonVariant variant;
        ref<str> label;
    };
    constexpr Sample samples[] {
        { ButtonVariant::Filled, "Toggle filter"_str },
        { ButtonVariant::Elevated, "Pin view"_str },
        { ButtonVariant::FilledTonal, "Follow updates"_str },
        { ButtonVariant::Outlined, "Show archived"_str },
    };
    Vec<Element> buttons;
    for (Index index = 0; index < 4; ++index) {
        const auto &sample = samples[index];
        const bool checked = (state.checked & (1u << index)) != 0;
        buttons.push(toggle_button(
            ButtonSlots {
                .label = String::make(sample.label),
                .leading = Some(icon_slot(symbols::favorite(), checked ? 1 : 0)),
            },
            checked,
            Action<void(bool)> { [index, on_toggle](bool next) {
                on_toggle(index, next);
            } },
            { .variant = sample.variant }));
    }
    if (width >= 690)
        return compose::Row { rstd::move(buttons) }.gap(8);
    if (width < 340)
        return compose::Column { rstd::move(buttons) }.gap(8);
    return compose::Column { compose::Row { rstd::move(buttons[usize(0)]), rstd::move(buttons[usize(1)]) }.gap(8),
                             compose::Row { rstd::move(buttons[usize(2)]), rstd::move(buttons[usize(3)]) }.gap(8) }
        .gap(8);
}
} // namespace
} // namespace showcase

export namespace showcase {
auto icon_toggle_button_examples(const Theme &theme, Scalar width, IconToggleButtonsState state,
                                 Action<void(Index, bool)> on_icon_toggle, Action<void(Index, bool)> on_toggle,
                                 ClickAction on_icon_click) -> Element {
    const Scalar padding = width >= 460 ? 20 : 12;
    const auto inner = width - 2 * padding;
    auto icons = icon_samples(state, on_icon_toggle, on_icon_click);
    auto animated = animated_icon_samples(theme, state, rstd::move(on_icon_toggle), on_icon_click);
    auto sizes = icon_sizes(inner, rstd::move(on_icon_click));
    auto toggles = toggle_samples(inner, state, rstd::move(on_toggle));
    return compose::Column {
        section("Icon buttons"_str, rstd::move(icons), theme, width, padding),
        section("Animated icon buttons"_str, rstd::move(animated), theme, width, padding),
        section("Icon sizes and widths"_str, rstd::move(sizes), theme, width, padding),
        section("Toggle buttons"_str, rstd::move(toggles), theme, width, padding),
    }
        .gap(22);
}
} // namespace showcase
