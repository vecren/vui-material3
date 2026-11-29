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
    unsigned icon_checked{}, checked{};
};
}

namespace showcase {
namespace {
using ToggleSample = Action<void(Index, bool)>;

auto icon_slot(VectorIcon icon, Scalar fill = 0) -> ButtonSlot {
    return ButtonSlot{[icon, fill](const ButtonContentScope &scope) {
        return symbol(icon, scope.icon_size, scope.color, fill).unwrap();
    }};
}

auto section(ref<str> title, Element examples, const Theme &theme, Scalar width, Scalar padding) -> Element {
    return column({label(title, theme, TypographyRole::TitleLarge), panel(rstd::move(examples), theme, width, padding)})
        .gap(10);
}

auto icon_samples(IconToggleButtonsState state, ToggleSample on_toggle, ClickAction on_click)
    -> ComposeResult<Element> {
    struct Sample {
        IconButtonVariant variant;
        ref<str> action, toggle;
        VectorIcon (*icon)();
    };
    constexpr Sample samples[]{
        {IconButtonVariant::Standard, "Search icons"_str, "Toggle favorites"_str, symbols::search},
        {IconButtonVariant::Filled, "Go to home"_str, "Toggle home"_str, symbols::home},
        {IconButtonVariant::FilledTonal, "Open settings"_str, "Toggle settings"_str, symbols::settings},
        {IconButtonVariant::Outlined, "Continue"_str, "Toggle forward"_str, symbols::arrow_forward},
    };
    Vec<Element> commands, toggles;
    for (Index index = 0; index < 4; ++index) {
        const auto &sample = samples[index];
        const bool checked = (state.icon_checked & (1u << index)) != 0;
        commands.push(rstd_try(
            icon_button(String::make(sample.action), icon_slot(sample.icon()), on_click, {.variant = sample.variant})));
        toggles.push(rstd_try(
            icon_toggle_button(String::make(sample.toggle), icon_slot(symbols::favorite(), checked ? 1 : 0), checked,
                               Action<void(bool)>{[index, on_toggle](bool next) { on_toggle(index, next); }},
                               {.variant = sample.variant})));
    }
    return Ok(column({row(rstd::move(commands)).gap(8), row(rstd::move(toggles)).gap(8)}).gap(8));
}

auto animated_icon_samples(const Theme &theme, IconToggleButtonsState state, ToggleSample on_toggle,
                           ClickAction on_click) -> ComposeResult<Element> {
    constexpr Index toggle_index = 4;
    const bool checked = (state.icon_checked & (1u << toggle_index)) != 0;
    const auto shapes = icon_button_metrics(theme).shapes;
    auto search =
        rstd_try(icon_button("Animated search"_Str, icon_slot(symbols::search()), rstd::move(on_click),
                             {.variant = IconButtonVariant::Filled, .shapes = Some(IconButtonShapes(shapes))}));
    auto favorite = rstd_try(
        icon_toggle_button("Animated favorite"_Str, icon_slot(symbols::favorite(), checked ? 1 : 0), checked,
                           Action<void(bool)>{[on_toggle](bool value) { on_toggle(toggle_index, value); }},
                           {.variant = IconButtonVariant::FilledTonal, .shapes = Some(IconButtonShapes(shapes))}));
    return Ok(row({rstd::move(search), rstd::move(favorite)}).gap(8));
}

auto icon_sizes(Scalar width, ClickAction on_click) -> ComposeResult<Element> {
    auto xs = rstd_try(icon_button("Extra small, narrow"_Str, icon_slot(symbols::search()), on_click,
                                   {.variant = IconButtonVariant::Filled,
                                    .size = ButtonSize::ExtraSmall,
                                    .width = IconButtonWidth::Narrow,
                                    .shape = IconButtonShape::Square}));
    auto sm = rstd_try(icon_button("Small, uniform"_Str, icon_slot(symbols::home()), on_click,
                                   {.variant = IconButtonVariant::Filled}));
    auto md = rstd_try(icon_button(
        "Medium, wide"_Str, icon_slot(symbols::settings()), on_click,
        {.variant = IconButtonVariant::FilledTonal, .size = ButtonSize::Medium, .width = IconButtonWidth::Wide}));
    auto lg = rstd_try(icon_button("Large, disabled"_Str, icon_slot(symbols::home()), on_click,
                                   {.variant = IconButtonVariant::Filled,
                                    .enabled = false,
                                    .size = ButtonSize::Large,
                                    .width = IconButtonWidth::Narrow}));
    auto xl = rstd_try(icon_button("Extra large, custom slot"_Str, ButtonSlot{[](const ButtonContentScope &scope) {
                                       return row({native(LayoutKind::Leaf)
                                                       .style(NodeStyleBuilder{}
                                                                  .width(scope.icon_size / 3)
                                                                  .height(scope.icon_size / 3)
                                                                  .radius(scope.icon_size / 6)
                                                                  .background(scope.color)
                                                                  .build()),
                                                   native(LayoutKind::Leaf)
                                                       .style(NodeStyleBuilder{}
                                                                  .width(scope.icon_size / 3)
                                                                  .height(scope.icon_size / 3)
                                                                  .radius(scope.icon_size / 6)
                                                                  .background(scope.color)
                                                                  .build())})
                                           .gap(scope.icon_size / 6);
                                   }},
                                   on_click, {.variant = IconButtonVariant::Outlined, .size = ButtonSize::ExtraLarge}));
    if (width >= 480)
        return Ok(row({rstd::move(xs), rstd::move(sm), rstd::move(md), rstd::move(lg), rstd::move(xl)}).gap(10));
    auto small = row({rstd::move(xs), rstd::move(sm), rstd::move(md)}).gap(8);
    auto large = row({rstd::move(lg), rstd::move(xl)}).gap(8);
    return Ok(column({rstd::move(small), rstd::move(large)}).gap(8));
}

auto toggle_samples(Scalar width, IconToggleButtonsState state, ToggleSample on_toggle) -> ComposeResult<Element> {
    struct Sample {
        ButtonVariant variant;
        ref<str> label;
    };
    constexpr Sample samples[]{
        {ButtonVariant::Filled, "Toggle filter"_str},
        {ButtonVariant::Elevated, "Pin view"_str},
        {ButtonVariant::FilledTonal, "Follow updates"_str},
        {ButtonVariant::Outlined, "Show archived"_str},
    };
    Vec<Element> buttons;
    for (Index index = 0; index < 4; ++index) {
        const auto &sample = samples[index];
        const bool checked = (state.checked & (1u << index)) != 0;
        buttons.push(rstd_try(toggle_button(
            ButtonSlots{
                .label = String::make(sample.label),
                .leading = Some(icon_slot(symbols::favorite(), checked ? 1 : 0)),
            },
            checked, Action<void(bool)>{[index, on_toggle](bool next) { on_toggle(index, next); }},
            {.variant = sample.variant})));
    }
    if (width >= 690)
        return Ok(row(rstd::move(buttons)).gap(8));
    if (width < 340)
        return Ok(column(rstd::move(buttons)).gap(8));
    return Ok(column({row({rstd::move(buttons[usize(0)]), rstd::move(buttons[usize(1)])}).gap(8),
                      row({rstd::move(buttons[usize(2)]), rstd::move(buttons[usize(3)])}).gap(8)})
                  .gap(8));
}
} // namespace
} // namespace showcase

export namespace showcase {
auto icon_toggle_button_examples(const Theme &theme, Scalar width, IconToggleButtonsState state,
                                 Action<void(Index, bool)> on_icon_toggle, Action<void(Index, bool)> on_toggle,
                                 ClickAction on_icon_click) -> ComposeResult<Element> {
    const Scalar padding = width >= 460 ? 20 : 12;
    const auto inner = width - 2 * padding;
    auto icons = rstd_try(icon_samples(state, on_icon_toggle, on_icon_click));
    auto animated = rstd_try(animated_icon_samples(theme, state, rstd::move(on_icon_toggle), on_icon_click));
    auto sizes = rstd_try(icon_sizes(inner, rstd::move(on_icon_click)));
    auto toggles = rstd_try(toggle_samples(inner, state, rstd::move(on_toggle)));
    return Ok(column({
                         section("Icon buttons"_str, rstd::move(icons), theme, width, padding),
                         section("Animated icon buttons"_str, rstd::move(animated), theme, width, padding),
                         section("Icon sizes and widths"_str, rstd::move(sizes), theme, width, padding),
                         section("Toggle buttons"_str, rstd::move(toggles), theme, width, padding),
                     })
                  .gap(22));
}
} // namespace showcase
