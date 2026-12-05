export module vui.material3.showcase:pages.navigation.tabs_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar sample_padding = 12;

struct Choice {
    ref<str> name, panel_title;
    VectorIcon (*icon)() {};
    bool enabled { true };
};

auto make_tabs(slice<Choice> choices, State<Index> selected, TabIconPosition position = TabIconPosition::Top)
    -> Vec<TabItem> {
    Vec<TabItem> items;
    for (Index index {}; usize(index) < choices.len(); ++index) {
        const auto &choice = choices[usize(index)];
        auto item = TabItem {
            .key = compose::Key { choice.name },
            .label = String::make(choice.name),
            .activated = ClickAction { [selected, index] {
                selected.set(index).unwrap();
            } },
            .enabled = choice.enabled,
            .icon_position = position,
        };
        if (choice.icon)
            item.icon = Some(ButtonSlot { [icon = choice.icon()](const ButtonContentScope &scope) {
                return symbol(icon, scope.icon_size, scope.color).unwrap();
            } });
        items.push(rstd::move(item));
    }
    return items;
}

auto tab_preview(ref<str> heading, Element tabs, Element content, const Theme &theme, Scalar width) -> Element {
    auto sized_tabs = compose::Stack { rstd::move(tabs) }.style(
        NodeStyleBuilder {}.width(width - 2 * sample_padding).hit_self(false).build());
    auto preview =
        panel(compose::Column { rstd::move(sized_tabs), rstd::move(content) }.gap(12), theme, width, sample_padding);
    return compose::Column { label(heading, theme, TypographyRole::TitleMedium), rstd::move(preview) }.gap(8);
}

[[vui::compose]]
auto primary_preview(const Theme &theme, Scalar width) -> Element {
    constexpr Choice choices[] {
        { "Browse"_str, "Recently opened files"_str, symbols::home },
        { "Saved"_str, "Favorite files"_str, symbols::favorite },
        { "Archive"_str, "Archived files"_str, symbols::settings, false },
    };
    auto selected = compose::state(Index(0));
    const auto current = compose::read(selected.value()).value();
    auto tabs = primary_tab_row(current, make_tabs(slice<Choice>::from_array(choices), selected));
    return tab_preview("Fixed primary"_str, rstd::move(tabs), label(choices[current].panel_title, theme, TypographyRole::BodyMedium), theme, width);
}

[[vui::compose]]
auto secondary_preview(const Theme &theme, Scalar width) -> Element {
    constexpr Choice choices[] {
        { "Albums"_str, "Album collection"_str },
        { "Artists"_str, "Artists in your library"_str },
        { "Tracks"_str, "All tracks"_str },
    };
    auto selected = compose::state(Index(0));
    const auto current = compose::read(selected.value()).value();
    auto tabs = secondary_tab_row(current, make_tabs(slice<Choice>::from_array(choices), selected));
    return tab_preview("Fixed secondary"_str, rstd::move(tabs), label(choices[current].panel_title, theme, TypographyRole::BodyMedium), theme, width);
}

[[vui::compose]]
auto scrollable_primary_preview(const Theme &theme, Scalar width) -> Element {
    constexpr Choice choices[] {
        { "Explore"_str, "Explore all collections"_str, symbols::search },
        { "For you"_str, "Recommended collections"_str, symbols::home },
        { "Favorites"_str, "Your favorites"_str, symbols::favorite },
        { "Recent activity"_str, "Recently visited collections"_str, symbols::check },
        { "Listening history"_str, "Played tracks"_str, symbols::volume_up },
        { "Preferences"_str, "Library preferences"_str, symbols::settings },
    };
    constexpr Index last { sizeof(choices) / sizeof(*choices) - 1 };
    auto selected = compose::state(Index(0));
    const auto current = compose::read(selected.value()).value();
    auto tabs = primary_scrollable_tab_row(
        current,
        make_tabs(slice<Choice>::from_array(choices), selected, TabIconPosition::Leading));
    auto jump =
        button("Jump to Preferences"_Str, ClickAction { [selected, index = last] {
                   selected.set(index).unwrap();
               } },
               { .variant = ButtonVariant::Text });
    auto body =
        compose::Column { label(choices[current].panel_title, theme, TypographyRole::BodyMedium), rstd::move(jump) }.gap(
            4);
    return tab_preview("Scrollable primary"_str, rstd::move(tabs), rstd::move(body), theme, width);
}

[[vui::compose]]
auto scrollable_secondary_preview(const Theme &theme, Scalar width) -> Element {
    constexpr Choice choices[] {
        { "All"_str, "All notifications"_str },
        { "Unread"_str, "Three unread notifications"_str },
        { "Downloads"_str, "Ready for offline use"_str },
        { "Shared with me"_str, "Shared notifications"_str },
        { "System updates"_str, "Updates to your library"_str },
        { "Muted conversations"_str, "Muted notifications"_str },
    };
    auto selected = compose::state(Index(0));
    const auto current = compose::read(selected.value()).value();
    auto items = make_tabs(slice<Choice>::from_array(choices), selected);
    items[usize(1)].content = Some(ButtonSlot { [] [[vui::compose]] (const ButtonContentScope &scope) -> Element {
        auto title = compose::text("Unread"_str).color(scope.color).format(scope.text_style.view());
        auto mark = badge(BadgeOptions { .semantic_label = "New notifications"_Str });
        return badged_box(rstd::move(title), rstd::move(mark));
    } });
    auto indicator = TabIndicatorSlot { [](const TabIndicatorScope &scope) {
        return native(LayoutKind::Leaf)
            .style(NodeStyleBuilder {}
                       .horizontal(Alignment::Stretch)
                       .height(scope.height)
                       .radius(scope.height / 2)
                       .background(scope.color)
                       .build());
    } };
    const auto divider_color = theme.colors.outline_variant;
    auto divider = Content { [divider_color] [[vui::compose]] () -> Element {
        return horizontal_divider({ .color = Some(Color(divider_color)) });
    } };
    auto tabs = secondary_scrollable_tab_row(current, rstd::move(items), { .indicator_color = Some(Color(theme.colors.tertiary)), .indicator = Some(rstd::move(indicator)), .divider = Some(rstd::move(divider)), .indicator_full_width = Some(false), .edge_padding = 20 });
    return tab_preview("Scrollable secondary · Custom slots"_str, rstd::move(tabs), label(choices[current].panel_title, theme, TypographyRole::BodyMedium), theme, width);
}

[[vui::compose]]
auto badge_preview(const Theme &theme, Scalar width) -> Element {
    auto unread = compose::state(Index(9));
    auto selected = compose::state(false);
    const auto count = compose::read(unread.value()).value();
    const auto saved_selected = compose::read(selected.value()).value();
    auto browse_icon = ButtonSlot { [] [[vui::compose]] (const ButtonContentScope &scope) -> Element {
        auto icon = symbol(symbols::home(), scope.icon_size, scope.color).unwrap();
        return badged_box(rstd::move(icon), badge(BadgeOptions { .semantic_label = "New activity"_Str }));
    } };
    auto saved_icon = ButtonSlot { [count] [[vui::compose]] (const ButtonContentScope &scope) -> Element {
        auto icon = symbol(symbols::favorite(), scope.icon_size, scope.color).unwrap();
        if (!count)
            return icon;
        return badged_box(rstd::move(icon), badge(count, { .semantic_label = rstd::format("{} unread updates", count), .max_count = Some(Index(99)) }));
    } };
    auto browse = short_navigation_bar_item("Activity"_Str, rstd::move(browse_icon), !saved_selected, ClickAction { [selected] {
                                                selected.set(false).unwrap();
                                            } });
    auto saved = short_navigation_bar_item("Saved"_Str, rstd::move(saved_icon), saved_selected, ClickAction { [selected] {
                                               selected.set(true).unwrap();
                                           } });
    auto bar = short_navigation_bar(elements({ rstd::move(browse), rstd::move(saved) }));
    auto add =
        button("Add unread"_Str, ClickAction { [unread] {
                   unread.update([](Index n) {
                             return n + 1;
                         })
                       .unwrap();
               } },
               { .variant = ButtonVariant::Text });
    auto clear = button("Mark read"_Str, ClickAction { [unread] {
                            unread.set(0).unwrap();
                        } },
                        { .variant = ButtonVariant::Text, .enabled = count > 0 });
    auto actions =
        compose::Row { rstd::move(add), vertical_divider({ .start_inset = 8, .end_inset = 8 }), rstd::move(clear) }.style(
            NodeStyleBuilder {}.height(44).gap(6).build());
    auto sample = panel(
        compose::Column { rstd::move(bar), horizontal_divider({ .start_inset = 12, .end_inset = 12 }), rstd::move(actions) }
            .gap(8),
        theme,
        width,
        sample_padding);
    return compose::Column { label("Badges in navigation"_str, theme, TypographyRole::TitleMedium), rstd::move(sample) }
        .gap(8);
}
}
}

export namespace showcase {
[[vui::compose]]
auto tabs_page(const Theme &theme, Scalar width) -> Element {
    auto primary = primary_preview(theme, width);
    auto secondary = secondary_preview(theme, width);
    auto scrollable_primary = scrollable_primary_preview(theme, width);
    auto scrollable_secondary = scrollable_secondary_preview(theme, width);
    return compose::Column { rstd::move(primary), rstd::move(secondary), rstd::move(scrollable_primary), rstd::move(scrollable_secondary), badge_preview(theme, width) }
        .gap(20);
}
}
