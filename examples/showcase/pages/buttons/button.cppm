module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.button;
import :shared.style;
import :icons;
import :pages.buttons.icon_motion;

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

auto variants_group(const Theme &theme, Scalar width, bool across, bool enabled, OnSample on_sample)
    -> ComposeResult<Element> {
    Vec<Element> examples;
    const auto cell_width = across ? (width - 4 * 8) / 5 : width;
    for (const auto &variant : variants) {
        auto item = rstd_try(button(String::make(variant.label), sample_action(on_sample, variant.label),
                                    {
                                        .variant = variant.variant,
                                        .enabled = enabled,
                                    }));
        examples.push(center_in_row(rstd::move(item), Some(Scalar(cell_width))));
    }
    auto items = across ? row(rstd::move(examples)).gap(8) : column(rstd::move(examples)).gap(5);
    return Ok(column({
                         stack({label(enabled ? "Enabled"_str : "Disabled"_str, theme, TypographyRole::LabelLarge,
                                      theme.colors.on_surface_variant)})
                             .style(NodeStyleBuilder{}.width(width).padding(4).hit_self(false).build()),
                         rstd::move(items),
                     })
                  .gap(6));
}

auto variants_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> ComposeResult<Element> {
    const auto inner = width - padding * 2;
    const auto across = inner >= 580;
    const auto group_width = across ? inner : (inner - 16) / 2;
    auto enabled = rstd_try(variants_group(theme, group_width, across, true, on_sample));
    auto disabled = rstd_try(variants_group(theme, group_width, across, false, on_sample));
    auto content = across ? column({rstd::move(enabled), rstd::move(disabled)}).gap(18)
                          : row({rstd::move(enabled), rstd::move(disabled)}).gap(16);
    return Ok(panel(rstd::move(content), theme, width, padding));
}

struct SizeSample {
    ref<str> label;
    ButtonSize size;
};

auto size_sample(const Theme &theme, SizeSample sample, OnSample on_sample) -> ComposeResult<Element> {
    auto item = rstd_try(button(String::make(sample.label), sample_action(on_sample, sample.label),
                                {
                                    .variant = ButtonVariant::FilledTonal,
                                    .size = Some(sample.size),
                                    .shapes = Some(button_metrics(theme, sample.size).shapes),
                                }));
    return Ok(center_in_row(rstd::move(item)));
}

auto sizes_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> ComposeResult<Element> {
    auto xs = rstd_try(size_sample(theme, {"XS"_str, ButtonSize::ExtraSmall}, on_sample));
    auto sm = rstd_try(size_sample(theme, {"S"_str, ButtonSize::Small}, on_sample));
    auto md = rstd_try(size_sample(theme, {"M"_str, ButtonSize::Medium}, on_sample));
    auto lg = rstd_try(size_sample(theme, {"L"_str, ButtonSize::Large}, on_sample));
    auto xl = rstd_try(size_sample(theme, {"XL"_str, ButtonSize::ExtraLarge}, on_sample));
    const auto inner = width - padding * 2;
    if (inner >= 520)
        return Ok(panel(row({rstd::move(xs), rstd::move(sm), rstd::move(md), rstd::move(lg), rstd::move(xl)}).gap(10),
                        theme, width, padding));
    auto small = row({rstd::move(xs), rstd::move(sm), rstd::move(md)}).gap(8);
    auto large =
        inner >= 310 ? row({rstd::move(lg), rstd::move(xl)}).gap(8) : column({rstd::move(lg), rstd::move(xl)}).gap(8);
    return Ok(panel(column({rstd::move(small), rstd::move(large)}).gap(8), theme, width, padding));
}

auto slots_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> ComposeResult<Element> {
    auto leading = rstd_try(button(
        ButtonSlots{
            .label = "Search"_Str,
            .leading = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                return symbol(symbols::search(), scope.icon_size, scope.color).unwrap();
            }}),
        },
        sample_action(on_sample, "Search"_str)));
    auto trailing = rstd_try(button(
        ButtonSlots{
            .label = "Continue"_Str,
            .trailing = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                return symbol(symbols::arrow_forward(), scope.icon_size, scope.color).unwrap();
            }}),
        },
        sample_action(on_sample, "Continue"_str), {.variant = ButtonVariant::Outlined}));
    auto custom = rstd_try(button(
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
                return row({rstd::move(swatch), text("Accent"_str).format(scope.text_style.view()).color(scope.color)})
                    .gap(scope.icon_spacing);
            }}),
        },
        sample_action(on_sample, "Accent"_str), {.variant = ButtonVariant::FilledTonal}));
    if (width - padding * 2 >= 370)
        return Ok(
            panel(row({rstd::move(leading), rstd::move(trailing), rstd::move(custom)}).gap(12), theme, width, padding));
    return Ok(
        panel(column({rstd::move(leading), rstd::move(trailing), rstd::move(custom)}).gap(6), theme, width, padding));
}
} // namespace
} // namespace showcase

export namespace showcase {
auto button_page(const Theme &theme, Scalar width, unsigned clicks, ref<str> last_click, IconModes mode,
                 OnSample on_sample, ClickAction favorite, ClickAction swap_icon) -> ComposeResult<Element> {
    const Scalar padding = width >= 460 ? 20 : 12;
    auto variants = rstd_try(variants_panel(theme, width, padding, on_sample));
    auto sizes = rstd_try(sizes_panel(theme, width, padding, on_sample));
    auto slots = rstd_try(slots_panel(theme, width, padding, on_sample));
    auto icons = rstd_try(icons_panel(theme, width, padding, mode, rstd::move(favorite), rstd::move(swap_icon)));
    auto count = clicks == 0 ? String::make("No clicks yet"_str) : format("{} ({})", last_click, clicks);
    auto status =
        stack({label(count.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant)})
            .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
    auto heading = stack({label("Variants"_str, theme, TypographyRole::TitleLarge), rstd::move(status)})
                       .style(NodeStyleBuilder{}.width(width).hit_self(false).build());
    return Ok(
        column(
            {
                column({label("Icon motion"_str, theme, TypographyRole::TitleLarge), rstd::move(icons)}).gap(10),
                column({rstd::move(heading), rstd::move(variants)}).gap(10),
                column({label("Expressive sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(sizes)}).gap(10),
                column({label("Content slots"_str, theme, TypographyRole::TitleLarge), rstd::move(slots)}).gap(10),
            })
            .gap(22));
}
} // namespace showcase
