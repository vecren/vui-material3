module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.inputs.switches_page;
import :shared.style;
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
                  stack({rstd::move(control)})
                      .style(NodeStyleBuilder{}
                                 .horizontal(Alignment::End)
                                 .vertical(Alignment::Center)
                                 .hit_self(false)
                                 .build())})
        .style(NodeStyleBuilder{}.width(width).min_height(48).hit_self(false).build());
}

auto switch_sample(ref<str> name, bool selected, Action<void(bool)> changed, const Theme &theme, Scalar width,
                   SwitchOptions options = {}) -> Element {
    auto control = switch_control(String::make(name), selected, rstd::move(changed), rstd::move(options));
    return switch_row(name, rstd::move(control), theme, width).key(compose::Key{name});
}
} // namespace
}

export namespace showcase {
struct SwitchDemo {
    bool wifi{true}, bluetooth{}, notifications{true}, data_saver{true}, mirrored{};
    friend auto operator==(const SwitchDemo &, const SwitchDemo &) -> bool = default;
};

[[vui::compose]]
auto switches_page(const Theme &theme, Scalar width, State<SwitchDemo> demo) -> Element {
    const auto snapshot = compose::read(demo.value());
    const auto &selection = snapshot.value();
    auto change = [demo](bool SwitchDemo::*member) {
        return Action<void(bool)>{[demo, member](bool checked) {
            demo.update([member, checked](SwitchDemo next) {
                    next.*member = checked;
                    return next;
                })
                .unwrap();
        }};
    };
    constexpr Scalar padding = 12;
    const auto row_width = width - 2 * padding;
    auto check = SwitchThumbContent{[](const SwitchThumbScope &scope) -> Element {
        return vui::compose::require(symbol(symbols::check(), scope.size, scope.color),
                                     [&](auto _e) { return ComposeError(ComposeStage::Evaluation, Some(_e)); });
    }};
    auto wifi_row = switch_sample("Wi-Fi"_str, selection.wifi, change(&SwitchDemo::wifi), theme, row_width);
    auto bluetooth_row =
        switch_sample("Bluetooth"_str, selection.bluetooth, change(&SwitchDemo::bluetooth), theme, row_width);
    auto notification_row = switch_sample(
        "Notifications"_str, selection.notifications, change(&SwitchDemo::notifications), theme, row_width,
        {.thumb_content = selection.notifications ? Some(SwitchThumbContent(check)) : None<SwitchThumbContent>()});
    auto disabled_on = switch_control("Disabled on"_Str, true, Action<void(bool)>{[](bool) {}},
                                      {.enabled = false, .thumb_content = Some(rstd::move(check))});
    auto disabled_off = switch_control("Disabled off"_Str, false, Action<void(bool)>{[](bool) {}}, {.enabled = false});
    auto colors = switch_colors(theme);
    colors.checked.track = theme.colors.tertiary;
    colors.checked.thumb = theme.colors.on_tertiary;
    auto custom = switch_sample("Data saver"_str, selection.data_saver, change(&SwitchDemo::data_saver), theme,
                                row_width, {.colors = Some(colors)});
    auto rtl = switch_sample("Right-to-left"_str, selection.mirrored, change(&SwitchDemo::mirrored), theme, row_width,
                             {.right_to_left = true});

    return column({
                      label("Standard"_str, theme, TypographyRole::TitleMedium),
                      panel(column({rstd::move(wifi_row), rstd::move(bluetooth_row)}), theme, width, padding),
                      label("Thumb icon"_str, theme, TypographyRole::TitleMedium),
                      panel(rstd::move(notification_row), theme, width, padding),
                      label("Disabled"_str, theme, TypographyRole::TitleMedium),
                      panel(column({switch_row("Disabled on"_str, rstd::move(disabled_on), theme, row_width),
                                    switch_row("Disabled off"_str, rstd::move(disabled_off), theme, row_width)}),
                            theme, width, padding),
                      label("Color and direction"_str, theme, TypographyRole::TitleMedium),
                      panel(column({rstd::move(custom), rstd::move(rtl)}), theme, width, padding),
                  })
        .gap(10);
}
}
