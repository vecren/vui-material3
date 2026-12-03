module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.button;
import :shared.style;
import :icons;
import :pages.buttons.button_groups;
import :pages.buttons.icon_motion;
import :pages.buttons.icon_toggle_buttons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::format;

namespace showcase {
using OnSample = Action<void(ref<str>)>;

namespace {
struct Variant {
    ref<str> label;
    ButtonVariant variant;
};

constexpr Variant variants[]{
    {"Filled"_str, ButtonVariant::Filled},     {"Elevated"_str, ButtonVariant::Elevated},
    {"Tonal"_str, ButtonVariant::FilledTonal}, {"Outlined"_str, ButtonVariant::Outlined},
    {"Text"_str, ButtonVariant::Text},
};

auto sample_action(OnSample on_sample, ref<str> name) -> ClickAction {
    return ClickAction{[on_sample, name] { on_sample(name); }};
}

auto variants_group(const Theme &theme, Scalar width, bool across, bool enabled, OnSample on_sample) -> Element {
    Vec<Element> examples;
    const auto cell_width = across ? (width - 4 * 8) / 5 : width;
    for (const auto &variant : variants) {
        auto item = button(String::make(variant.label), sample_action(on_sample, variant.label),
                           {
                               .variant = variant.variant,
                               .enabled = enabled,
                           });
        examples.push(center_in_row(rstd::move(item), Some(Scalar(cell_width))));
    }
    auto items = across ? compose::Row{rstd::move(examples)}.gap(8) : compose::Column{rstd::move(examples)}.gap(5);
    return compose::Column{
        compose::Stack{label(enabled ? "Enabled"_str : "Disabled"_str, theme, TypographyRole::LabelLarge,
                             theme.colors.on_surface_variant)}
            .style(NodeStyleBuilder{}.width(width).padding(4).hit_self(false).build()),
        rstd::move(items),
    }
        .gap(6);
}

auto variants_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    const auto inner = width - padding * 2;
    const auto across = inner >= 580;
    const auto group_width = across ? inner : (inner - 16) / 2;
    auto enabled = variants_group(theme, group_width, across, true, on_sample);
    auto disabled = variants_group(theme, group_width, across, false, on_sample);
    auto content = across ? compose::Column{rstd::move(enabled), rstd::move(disabled)}.gap(18)
                          : compose::Row{rstd::move(enabled), rstd::move(disabled)}.gap(16);
    return panel(rstd::move(content), theme, width, padding);
}

struct SizeSample {
    ref<str> label;
    ButtonSize size;
};

auto size_sample(const Theme &theme, SizeSample sample, OnSample on_sample) -> Element {
    auto item = button(String::make(sample.label), sample_action(on_sample, sample.label),
                       {
                           .variant = ButtonVariant::FilledTonal,
                           .size = Some(sample.size),
                           .shapes = Some(button_metrics(theme, sample.size).shapes),
                       });
    return center_in_row(rstd::move(item));
}

auto sizes_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    auto xs = size_sample(theme, {"XS"_str, ButtonSize::ExtraSmall}, on_sample);
    auto sm = size_sample(theme, {"S"_str, ButtonSize::Small}, on_sample);
    auto md = size_sample(theme, {"M"_str, ButtonSize::Medium}, on_sample);
    auto lg = size_sample(theme, {"L"_str, ButtonSize::Large}, on_sample);
    auto xl = size_sample(theme, {"XL"_str, ButtonSize::ExtraLarge}, on_sample);
    const auto inner = width - padding * 2;
    if (inner >= 520)
        return panel(
            compose::Row{rstd::move(xs), rstd::move(sm), rstd::move(md), rstd::move(lg), rstd::move(xl)}.gap(10), theme,
            width, padding);
    auto small = compose::Row{rstd::move(xs), rstd::move(sm), rstd::move(md)}.gap(8);
    auto large = inner >= 310 ? compose::Row{rstd::move(lg), rstd::move(xl)}.gap(8)
                              : compose::Column{rstd::move(lg), rstd::move(xl)}.gap(8);
    return panel(compose::Column{rstd::move(small), rstd::move(large)}.gap(8), theme, width, padding);
}

auto slots_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    auto leading = button(
        ButtonSlots{
            .label = "Search"_Str,
            .leading = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                return symbol(symbols::search(), scope.icon_size, scope.color).unwrap();
            }}),
        },
        sample_action(on_sample, "Search"_str));
    auto trailing = button(
        ButtonSlots{
            .label = "Continue"_Str,
            .trailing = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                return symbol(symbols::arrow_forward(), scope.icon_size, scope.color).unwrap();
            }}),
        },
        sample_action(on_sample, "Continue"_str), {.variant = ButtonVariant::Outlined});
    auto custom = button(
        ButtonSlots{
            .label = "Accent"_Str,
            .content = Some(ButtonSlot{[accent = theme.colors.tertiary](const ButtonContentScope &scope) {
                auto swatch = native(LayoutKind::Leaf)
                                  .style(NodeStyleBuilder{}
                                             .width(12)
                                             .height(12)
                                             .radius(6)
                                             .background(accent)
                                             .vertical(Alignment::Center)
                                             .hit_test_visible(false)
                                             .build());
                return compose::Row{rstd::move(swatch),
                                    text("Accent"_str).format(scope.text_style.view()).color(scope.color)}
                    .gap(scope.icon_spacing);
            }}),
        },
        sample_action(on_sample, "Accent"_str), {.variant = ButtonVariant::FilledTonal});
    if (width - padding * 2 >= 370)
        return panel(compose::Row{rstd::move(leading), rstd::move(trailing), rstd::move(custom)}.gap(12), theme, width,
                     padding);
    return panel(compose::Column{rstd::move(leading), rstd::move(trailing), rstd::move(custom)}.gap(6), theme, width,
                 padding);
}

auto button_page(const Theme &theme, Scalar width, unsigned clicks, ref<str> last_click, IconModes mode,
                 OnSample on_sample, ClickAction favorite, ClickAction swap_icon) -> Element {
    const Scalar padding = width >= 460 ? 20 : 12;
    auto variants = variants_panel(theme, width, padding, on_sample);
    auto sizes = sizes_panel(theme, width, padding, on_sample);
    auto slots = slots_panel(theme, width, padding, on_sample);
    auto icons = icons_panel(theme, width, padding, mode, rstd::move(favorite), rstd::move(swap_icon));
    auto count = clicks == 0 ? String::make("No clicks yet"_str) : format("{} ({})", last_click, clicks);
    auto status =
        compose::Stack{label(count.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant)}
            .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
    auto heading = compose::Stack{label("Variants"_str, theme, TypographyRole::TitleLarge), rstd::move(status)}.style(
        NodeStyleBuilder{}.width(width).hit_self(false).build());
    return compose::Column{
        compose::Column{label("Icon motion"_str, theme, TypographyRole::TitleLarge), rstd::move(icons)}.gap(10),
        compose::Column{rstd::move(heading), rstd::move(variants)}.gap(10),
        compose::Column{label("Expressive sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(sizes)}.gap(10),
        compose::Column{label("Content slots"_str, theme, TypographyRole::TitleLarge), rstd::move(slots)}.gap(10),
    }
        .gap(22);
}
} // namespace
} // namespace showcase

export namespace showcase {
struct ButtonDemo {
    IconModes icon_modes;
    IconToggleButtonsState icon_buttons;
    ButtonGroupDemo groups;
    unsigned clicks{}, icon_clicks{};
    ref<str> last_click{""_str};
    friend auto operator==(const ButtonDemo &, const ButtonDemo &) -> bool = default;
};

[[vui::compose]]
auto buttons_page(const Theme &theme, Scalar width, State<ButtonDemo> state) -> Element {
    const auto demo = compose::read(state.value()).value();
    auto sample_clicked = OnSample{[state](ref<str> name) {
        state
            .update([name](ButtonDemo next) {
                next.last_click = name;
                ++next.clicks;
                return next;
            })
            .unwrap();
    }};
    const auto toggle_motion = [state](bool IconModes::*member) {
        return ClickAction{[state, member] {
            state
                .update([member](ButtonDemo next) {
                    auto &checked = next.icon_modes.*member;
                    checked = !checked;
                    return next;
                })
                .unwrap();
        }};
    };
    auto standard = button_page(theme, width, demo.clicks, demo.last_click, demo.icon_modes, rstd::move(sample_clicked),
                                toggle_motion(&IconModes::favorite), toggle_motion(&IconModes::alternate));
    const auto toggle_choice = [state](unsigned IconToggleButtonsState::*member) {
        return Action<void(Index, bool)>{[state, member](Index item, bool checked) {
            state
                .update([member, item, checked](ButtonDemo next) {
                    const auto mask = 1u << item;
                    auto &bits = next.icon_buttons.*member;
                    bits = checked ? bits | mask : bits & ~mask;
                    return next;
                })
                .unwrap();
        }};
    };
    auto icon_clicked = ClickAction{[state] {
        state
            .update([](ButtonDemo next) {
                ++next.icon_clicks;
                return next;
            })
            .unwrap();
    }};
    auto icons = icon_toggle_button_examples(theme, width, demo.icon_buttons,
                                             toggle_choice(&IconToggleButtonsState::icon_checked),
                                             toggle_choice(&IconToggleButtonsState::checked), rstd::move(icon_clicked));
    auto group_clicked = OnSample{[state](ref<str> name) {
        state
            .update([name](ButtonDemo next) {
                next.groups.last_action = name;
                return next;
            })
            .unwrap();
    }};
    auto group_selected = Action<void(unsigned)>{[state](unsigned selected) {
        state
            .update([selected](ButtonDemo next) {
                next.groups.selected = selected;
                return next;
            })
            .unwrap();
    }};
    auto grouped = button_group_examples(theme, width, demo.groups.selected, rstd::move(group_clicked),
                                         rstd::move(group_selected));
    return compose::Column{rstd::move(standard), rstd::move(icons), rstd::move(grouped)}.gap(22);
}
} // namespace showcase
