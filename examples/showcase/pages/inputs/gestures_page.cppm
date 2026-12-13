export module vui.material3.showcase:pages.inputs.gestures_page;
import :shared.style;
import :icons;
import vui.controls;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar padding = 16;

[[vui::compose]]
auto refresh_preview(const Theme &theme, Scalar width) -> Element {
    auto refreshing = compose::state(false);
    auto updates = compose::state(Index(0));
    const auto loading = compose::read(refreshing.value());
    const auto refreshed = compose::read(updates.value());
    auto start = vui::material3::ClickAction { [refreshing] {
        refreshing.set(true).unwrap();
    } };
    auto complete = vui::material3::ClickAction { [refreshing, updates] {
        refreshing.set(false).unwrap();
        updates.update([](Index previous) {
                   return previous + 1;
               })
            .unwrap();
    } };
    auto files = compose::Column {
        list_item({ .headline = "Field notes"_Str, .supporting = "Yesterday"_Str }),
        list_item({ .headline = "Maps and sketches"_Str, .supporting = "Monday"_Str }),
        list_item({ .headline = "Reference photos"_Str, .supporting = "Monday"_Str }),
        list_item({ .headline = "First draft"_Str, .supporting = "Last week"_Str }),
        list_item({ .headline = "Trip summary"_Str, .supporting = "Last week"_Str }),
    };
    auto list = scroll_view(rstd::move(files), { .motion = { .enabled = true, .synchronous_drag = true }, .viewport_layout = { .fit_width = true } })
                    .style(NodeStyleBuilder {}.width(width - 2 * padding).height(184).build());
    auto control = pull_to_refresh(
        { .refreshing = loading, .on_refresh = start, .content = [list = rstd::move(list)] {
             return list;
         } });
    auto action =
        loading
            ? button({ .label = "Finish refresh"_Str,
                       .on_click = rstd::move(complete),
                       .variant = ButtonVariant::Text })
            : button(
                  { .label = "Refresh files"_Str, .on_click = rstd::move(start), .variant = ButtonVariant::Text });
    auto status = loading ? "Syncing files"_Str : rstd::format("Refreshes completed: {}", refreshed);
    auto body =
        compose::Column {
            rstd::move(control),
            horizontal_divider(),
            label(status.as_str(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
            rstd::move(action),
        }
            .gap(8);
    return compose::Column { label("Pull to refresh"_str, theme, TypographyRole::TitleMedium),
                             panel(rstd::move(body), theme, width, padding) }
        .gap(8);
}

[[vui::compose]]
auto dismiss_preview(const Theme &theme, Scalar width) -> Element {
    constexpr ref<str> items[] { "Check the trail map"_str, "Pack a camera"_str, "Download directions"_str };
    auto removed = compose::state(unsigned {});
    const auto hidden = compose::read(removed.value());
    Vec<Element> rows;
    for (Index index {}; index < sizeof(items) / sizeof(*items); ++index) {
        const auto mask = 1u << index;
        if (hidden & mask)
            continue;
        auto group = compose::group(compose::Key { index });
        auto remove = vui::material3::ClickAction { [removed, mask] {
            removed.update([mask](unsigned value) {
                       return value | mask;
                   })
                .unwrap();
        } };
        auto trailing =
            ListItemSlot { [remove, name = items[index]] [[vui::compose]] (const ListItemScope &) -> Element {
                return icon_button({ .label = rstd::format("Remove {}", name),
                                     .on_click = remove,
                                     .content = [](const ButtonContentScope &scope) {
                                         return symbol(symbols::close(), scope.icon_size, scope.color).unwrap();
                                     } });
            } };
        auto item = list_item({ .headline = String::make(items[index]), .trailing = Some(rstd::move(trailing)) });
        auto command = label("Remove"_str, theme, TypographyRole::LabelLarge, theme.colors.on_error_container);
        auto right = compose::Stack { rstd::move(command) }.style(
            NodeStyleBuilder {}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
        auto backdrop = compose::Stack { rstd::move(right) }.style(NodeStyleBuilder {}
                                                                       .horizontal(Alignment::Stretch)
                                                                       .vertical(Alignment::Stretch)
                                                                       .padding(8)
                                                                       .background(theme.colors.error_container)
                                                                       .build());
        rows.push(swipe_to_dismiss({ .on_dismiss = [remove](SwipeDismissDirection) {
                                        remove();
                                    },
                                     .options = { .start_to_end = false },
                                     .background = [backdrop = rstd::move(backdrop)] {
                                         return backdrop;
                                     },
                                     .content = [item = rstd::move(item)] {
                                         return item;
                                     } })
                      .key(compose::Key { index }));
    }
    if (rows.is_empty())
        rows.push(label("All tasks cleared"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    rows.push(button({ .label = "Restore tasks"_Str,
                       .on_click = [removed] {
                           removed.set(0).unwrap();
                       },
                       .enabled = hidden != 0,
                       .variant = ButtonVariant::Text }));
    return compose::Column { label("Swipe to dismiss"_str, theme, TypographyRole::TitleMedium),
                             panel(compose::Column { rstd::move(rows) }.gap(4), theme, width, padding) }
        .gap(8);
}
}
}

export namespace showcase {
[[vui::compose]]
auto gestures_page(const Theme &theme, Scalar width) -> Element {
    return compose::Column { refresh_preview(theme, width), dismiss_preview(theme, width) }.gap(20);
}
}
