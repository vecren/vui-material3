module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:switches_page;
import :style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
auto switch_row(ref<str> name, Element control, const Theme &theme, Scalar width) -> Element {
    return stack({center_in_row(label(name, theme, TypographyRole::BodyLarge)),
        stack({rstd::move(control)}).style(NodeStyleBuilder{}.horizontal(Alignment::End)
            .vertical(Alignment::Center).hit_self(false).build())})
        .style(NodeStyleBuilder{}.width(width).min_height(48).hit_self(false).build());
}
} // namespace
}

export namespace showcase {
struct SwitchDemo {
    bool wifi{true}, bluetooth{}, notifications{true}, data_saver{true}, mirrored{};

    auto screen(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        constexpr Scalar padding = 12;
        const auto row_width = width - 2 * padding;
        auto update = [invalidate](bool &state) {
            return Action<void(bool)>{[&state, invalidate](bool value) {
                state = value;
                invalidate();
            }};
        };
        auto sample = [&](ref<str> name, bool &state, SwitchOptions options = {}) -> ComposeResult<Element> {
            auto control = rstd_try(switch_control(name, state, update(state), rstd::move(options)));
            return Ok(switch_row(name, rstd::move(control), theme, row_width).key(compose::Key{name}));
        };
        auto check = SwitchThumbContent{[](const SwitchThumbScope &scope) -> Option<Element> {
            return scope.checked ? Some(symbol(symbols::check(), scope.size, scope.color).unwrap()) : None<Element>();
        }};
        auto wifi_row = rstd_try(sample("Wi-Fi"_str, wifi));
        auto bluetooth_row = rstd_try(sample("Bluetooth"_str, bluetooth));
        auto notification_row = rstd_try(sample("Notifications"_str, notifications,
            {.thumb_content = Some(SwitchThumbContent(check))}));
        auto disabled_on = rstd_try(switch_control("Disabled on"_str, true, Action<void(bool)>{[](bool) {}},
            {.enabled = false, .thumb_content = Some(rstd::move(check))}));
        auto disabled_off = rstd_try(switch_control("Disabled off"_str, false, Action<void(bool)>{[](bool) {}},
            {.enabled = false}));
        auto colors = switch_colors(theme);
        colors.checked.track = theme.colors.tertiary;
        colors.checked.thumb = theme.colors.on_tertiary;
        auto custom = rstd_try(sample("Data saver"_str, data_saver, {.colors = Some(colors)}));
        auto rtl = rstd_try(sample("Right-to-left"_str, mirrored, {.right_to_left = true}));

        return Ok(column({
            label("Switch"_str, theme, TypographyRole::DisplaySmall),
            label("Standard"_str, theme, TypographyRole::TitleMedium),
            panel(column({rstd::move(wifi_row), rstd::move(bluetooth_row)}), theme, width, padding),
            label("Thumb icon"_str, theme, TypographyRole::TitleMedium),
            panel(rstd::move(notification_row), theme, width, padding),
            label("Disabled"_str, theme, TypographyRole::TitleMedium),
            panel(column({switch_row("Disabled on"_str, rstd::move(disabled_on), theme, row_width),
                switch_row("Disabled off"_str, rstd::move(disabled_off), theme, row_width)}), theme, width, padding),
            label("Color and direction"_str, theme, TypographyRole::TitleMedium),
            panel(column({rstd::move(custom), rstd::move(rtl)}), theme, width, padding),
        }).gap(10));
    }
};
}
