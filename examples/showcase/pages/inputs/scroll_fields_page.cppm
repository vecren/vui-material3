export module vui.material3.showcase:pages.inputs.scroll_fields_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;

namespace showcase {
namespace {
constexpr Scalar tray_padding = 12, field_gap = 8, section_gap = 24;
constexpr Scalar separator_width = 20;

auto field_width(Scalar available, Scalar preferred, Index count, Scalar extra = 0) -> Scalar {
    const auto insets = 2 * tray_padding + (count - 1) * field_gap + extra;
    return max(Scalar(1), min(preferred, (available - insets) / count));
}

auto tray(Element content, const Theme &theme) -> Element {
    return compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}
                                                            .padding(tray_padding)
                                                            .radius(28)
                                                            .background(theme.colors.surface_container_highest)
                                                            .hit_self(false)
                                                            .build());
}

auto section(ref<str> title, Vec<Element> content, Scalar width, const Theme &theme) -> Element {
    auto body = compose::Column { rstd::move(content) }.gap(8);
    return compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(body) }.style(
        NodeStyleBuilder {}.width(width).gap(8).hit_self(false).build());
}

auto formatted_item(String value, const ScrollFieldItemScope &scope) -> Element {
    return compose::text(value.as_str()).color(scope.color).format(scope.format.view());
}

auto number_value(Index index) -> String { return rstd::format("{}", 1000 + index); }

auto amount_value(Index index) -> String {
    const auto tenths = index + 1;
    return rstd::format("{}.{}", tenths / 10, tenths % 10);
}

auto time_separator(const Theme &theme) -> Element {
    auto colon = compose::text(":"_str)
                     .color(theme.colors.on_surface_variant)
                     .format(theme.typography.get(TypographyRole::DisplayLarge).format())
                     .style(NodeStyleBuilder {}.horizontal(Alignment::Center).hit_test_visible(false).build());
    return with_semantics(center_in_row(rstd::move(colon), Some(Scalar(separator_width))), { .exclude_subtree = true });
}

[[vui::compose]]
auto numbers_example(const Theme &theme, Scalar width) -> Element {
    auto remembered = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(1001).unwrap();
    });
    auto state = *remembered.get().unwrap();
    auto wheel =
        scroll_field(state, "Number between 1000 and 2000"_Str, { .width = field_width(width, 192, 1) }, { .item = Some(ScrollFieldItem { [](const ScrollFieldItemScope &scope) {
                                                                                                               return formatted_item(number_value(scope.index), scope);
                                                                                                           } }),
                                                                                                           .describe = Some(Action<String(Index)> { [](Index index) {
                                                                                                               return number_value(index);
                                                                                                           } }) });
    auto set_middle =
        button("Set to 1500"_Str, ClickAction { [state]() mutable {
                   state.scroll_to_option(500).unwrap();
               } },
               { .variant = ButtonVariant::Text });
    return section("Number"_str, elements({ tray(rstd::move(wheel), theme), rstd::move(set_middle) }), width, theme);
}

[[vui::compose]]
auto disabled_example(const Theme &theme, Scalar width) -> Element {
    auto remembered = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(60, 30).unwrap();
    });
    auto wheel = scroll_field(*remembered.get().unwrap(), "Disabled value"_Str, { .width = field_width(width, 100, 1), .enabled = false });
    return section("Disabled"_str, elements({ tray(rstd::move(wheel), theme) }), width, theme);
}

[[vui::compose]]
auto time_example(const Theme &theme, Scalar width) -> Element {
    const auto wheel_width = field_width(width, 100, 2, separator_width + field_gap);
    auto hours = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(24, 12).unwrap();
    });
    auto minutes = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(60, 30).unwrap();
    });
    auto hour = scroll_field(*hours.get().unwrap(), "Hours"_Str, { .width = wheel_width }, { .describe = Some(Action<String(Index)> { [](Index index) {
                                                                                                 return index == 1 ? "1 hour"_Str : rstd::format("{} hours", index);
                                                                                             } }) });
    auto minute = scroll_field(*minutes.get().unwrap(), "Minutes"_Str, { .width = wheel_width }, { .describe = Some(Action<String(Index)> { [](Index index) {
                                                                                                       return index == 1 ? "1 minute"_Str : rstd::format("{} minutes", index);
                                                                                                   } }) });
    auto wheels = compose::Row { rstd::move(hour), time_separator(theme), rstd::move(minute) }.gap(field_gap);
    return section("Time"_str, elements({ tray(rstd::move(wheels), theme) }), width, theme);
}

[[vui::compose]]
auto quantity_example(const Theme &theme, Scalar width) -> Element {
    const auto wheel_width = field_width(width, 120, 2);
    auto amount = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(100, 26).unwrap();
    });
    auto units = compose::remember<ScrollFieldState>([] {
        return ScrollFieldState::create(2).unwrap();
    });
    auto value =
        scroll_field(*amount.get().unwrap(), "Amount"_Str, { .width = wheel_width }, { .item = Some(ScrollFieldItem { [](const ScrollFieldItemScope &scope) {
                                                                                           return formatted_item(amount_value(scope.index), scope);
                                                                                       } }),
                                                                                       .describe = Some(Action<String(Index)> { [](Index index) {
                                                                                           return amount_value(index);
                                                                                       } }) });
    auto unit = scroll_field(*units.get().unwrap(), "Unit"_Str, { .width = wheel_width }, { .item = Some(ScrollFieldItem { [](const ScrollFieldItemScope &scope) {
                                                                                                return formatted_item(scope.index == 0 ? "L"_Str : "oz"_Str, scope);
                                                                                            } }),
                                                                                            .describe = Some(Action<String(Index)> { [](Index index) {
                                                                                                return index == 0 ? "Liters"_Str : "Fluid ounces"_Str;
                                                                                            } }) });
    auto wheels = compose::Row { rstd::move(value), rstd::move(unit) }.gap(field_gap);
    return section("Amount and unit"_str, elements({ tray(rstd::move(wheels), theme) }), width, theme);
}
}
}

export namespace showcase {
[[vui::compose]]
auto scroll_fields_page(const Theme &theme, Scalar width) -> Element {
    const auto layout = width >= 580 ? LayoutKind::Row : LayoutKind::Column;
    const auto cell = layout == LayoutKind::Row ? (width - section_gap) / 2 : width;
    auto numbers = numbers_example(theme, cell);
    auto disabled = disabled_example(theme, cell);
    auto time = time_example(theme, cell);
    auto quantity = quantity_example(theme, cell);
    auto first = native(layout, elements({ rstd::move(numbers), rstd::move(disabled) })).gap(section_gap);
    auto second = native(layout, elements({ rstd::move(time), rstd::move(quantity) })).gap(section_gap);
    return compose::Column { rstd::move(first), rstd::move(second) }.gap(section_gap);
}
}
