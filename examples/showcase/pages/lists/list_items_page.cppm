export module vui.material3.showcase:pages.lists.list_items_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar preview_padding = 12;

auto preview_panel(Element body, const Theme &theme, Scalar width) -> Element {
    auto content = compose::Stack { rstd::move(body) }.style(
        NodeStyleBuilder {}.width(width - 2 * preview_padding).hit_self(false).build());
    return panel(rstd::move(content), theme, width, preview_padding);
}

auto list_preview(ref<str> title, Element body, const Theme &theme, Scalar width) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleMedium),
                             preview_panel(rstd::move(body), theme, width) }
        .gap(8);
}

auto item_icon(VectorIcon icon) -> ListItemSlot {
    return ListItemSlot {
        [icon](const ListItemScope &scope) {
            return symbol(icon, scope.icon_size, scope.color).unwrap();
        }
    };
}

auto avatar(const Theme &theme) -> ListItemSlot {
    const auto background = theme.colors.primary_container;
    const auto foreground = theme.colors.on_primary_container;
    const auto format = theme.typography.get(TypographyRole::TitleMedium).format();
    return ListItemSlot { [background, foreground, format](const ListItemScope &) {
        auto initials = compose::text("AL"_str)
                            .format(format)
                            .color(foreground)
                            .style(NodeStyleBuilder {}
                                       .horizontal(Alignment::Center)
                                       .vertical(Alignment::Center)
                                       .hit_test_visible(false)
                                       .build());
        return compose::Stack { rstd::move(initials) }.style(
            NodeStyleBuilder {}.width(40).height(40).radius(20).background(background).hit_self(false).build());
    } };
}

struct TrailArtwork {
    using Node = TrailArtwork;
    Color sky, coast, water;

    auto eq(const TrailArtwork &other) const noexcept -> bool { return sky == other.sky && coast == other.coast && water == other.water; }
    auto ne(const TrailArtwork &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (size.width <= 0 || size.height <= 0)
            return context.draw_content();
        auto &canvas = paint.canvas();
        constexpr PathCommand coast_commands[] {
            { PathVerb::Move, { 0, 43 } },
            { PathVerb::Line, { 35, 17 } },
            { PathVerb::Line, { 56, 31 } },
            { PathVerb::Line, { 73, 19 } },
            { PathVerb::Line, { 100, 37 } },
            { PathVerb::Line, { 100, 56 } },
            { PathVerb::Line, { 0, 56 } },
            { PathVerb::Close },
        };
        static const auto ridge = Path::create(slice<PathCommand>::from_array(coast_commands)).unwrap();
        const auto tile = Shape::rounded_rect({ 0, 0, size.width, size.height }, 8);
        canvas.save();
        canvas.clip(tile);
        canvas.transform({ size.width / 100, 0, 0, size.height / 56, 0, 0 });
        canvas.fill(Shape::rectangle({ 0, 0, 100, 56 }), sky);
        canvas.fill(Shape::circle({ 80, 13 }, 6), coast);
        canvas.fill_path(ridge, coast);
        canvas.fill(Shape::rectangle({ 0, 44, 100, 12 }), water);
        canvas.restore();
        return context.draw_content();
    }
};

auto trail_thumbnail(const Theme &theme, Scalar width) -> ListItemSlot {
    const auto &colors = theme.colors;
    const auto artwork = TrailArtwork { colors.tertiary_container, colors.tertiary, colors.secondary };
    return ListItemSlot { [artwork, width](const ListItemScope &) {
        return native(LayoutKind::Leaf)
            .style(NodeStyleBuilder {}.width(width).height(56).hit_test_visible(false).build())
            .behavior(artwork);
    } };
}

[[vui::compose]]
auto standard_items(const Theme &theme, Scalar width) -> Element {
    auto offline = compose::state(true);
    auto opened = compose::state(false);
    const bool available = compose::read(offline.value()).value();
    const bool details_opened = compose::read(opened.value()).value();
    auto one = list_item({ .headline = "Favorites"_Str,
                           .trailing_text = "12 items"_Str,
                           .leading = Some(item_icon(symbols::favorite())) });
    auto two = list_item({ .headline = "Amira Lee"_Str,
                           .supporting = "Shared a folder with you"_Str,
                           .trailing_text = "2 min"_Str,
                           .leading = Some(avatar(theme)) });
    auto three = list_item({ .headline = "Coastal trail"_Str,
                             .overline = "FIELD NOTES"_Str,
                             .supporting = "Map, photos and route details"_Str,
                             .leading = Some(trail_thumbnail(theme, width >= 420 ? 100 : 56)) });
    auto toggle = ListItemSlot { [offline, available] [[vui::compose]] (const ListItemScope &) -> Element {
        return switch_control("Available offline"_Str, available, Action<void(bool)> { [offline](bool next) {
                                  offline.set(next).unwrap();
                              } });
    } };
    auto action_row = list_item({ .headline = "Offline library"_Str,
                                  .supporting = details_opened ? "Library opened"_Str : "Manage downloaded files"_Str,
                                  .leading = Some(item_icon(symbols::settings())),
                                  .trailing = Some(rstd::move(toggle)) },
                                ClickAction { [opened, details_opened] {
                                    opened.set(!details_opened).unwrap();
                                } });
    return list_preview("Standard"_str,
                        compose::Column { rstd::move(one), rstd::move(two), rstd::move(three), rstd::move(action_row) },
                        theme,
                        width);
}

[[vui::compose]]
auto baseline_items(const Theme &theme, Scalar width) -> Element {
    const ListItemOptions style { .variant = ListItemVariant::Baseline };
    auto one = list_item({ .headline = "Downloads"_Str, .leading = Some(item_icon(symbols::arrow_forward())) }, style);
    auto inset = list_item_divider({ .inset = true, .variant = ListItemVariant::Baseline });
    auto two = list_item({ .headline = "Recent files"_Str,
                           .supporting = "Updated today"_Str,
                           .leading = Some(item_icon(symbols::favorite())) },
                         style);
    auto full_width = list_item_divider();
    auto three = list_item({ .headline = "Shared library"_Str,
                             .overline = "COLLECTION"_Str,
                             .supporting = "Files shared with your team"_Str,
                             .leading = Some(avatar(theme)) },
                           style);
    return list_preview(
        "Classic with dividers"_str,
        compose::Column { rstd::move(one), rstd::move(inset), rstd::move(two), rstd::move(full_width), rstd::move(three) },
        theme,
        width);
}

[[vui::compose]]
auto notification_channels(compose::State<unsigned> channels_enabled) -> Element {
    constexpr ref<str> channels[] { "Project updates"_str, "Reminders"_str, "Shared files"_str };
    const auto enabled = compose::read(channels_enabled.value()).value();
    constexpr Index child_count = sizeof(channels) / sizeof(*channels);
    Vec<Element> rows;
    for (Index index {}; index < child_count; ++index) {
        const auto bit = 1u << index;
        const bool checked = (enabled & bit) != 0;
        auto mark =
            ListItemSlot { [checked] [[vui::compose]] (const ListItemScope &) -> Element {
                return checkbox(checked);
            } };
        auto changed = Action<void(bool)> { [channels_enabled, bit](bool next) {
            channels_enabled.update([bit, next](unsigned value) {
                                return next ? value | bit : value & ~bit;
                            })
                .unwrap();
        } };
        rows.push(toggleable_list_item({ .headline = String::make(channels[index]), .trailing = Some(rstd::move(mark)) },
                                       checked,
                                       rstd::move(changed),
                                       { .segment = list_item_segment(index + 1, child_count + 1) })
                      .key(compose::Key { Serial(index) }));
    }
    auto spacer =
        native(LayoutKind::Leaf).style(NodeStyleBuilder {}.height(list_item_segment_gap()).hit_self(false).build());
    return compose::Column { rstd::move(spacer), compose::Column { rstd::move(rows) }.gap(list_item_segment_gap()) };
}

[[vui::compose]]
auto expandable_items(const Theme &theme, Scalar width) -> Element {
    auto expanded = compose::state(false);
    auto channels_enabled = compose::state(1u);
    const bool open = compose::read(expanded.value()).value();
    auto heading = list_item({ .headline = "Notifications"_Str,
                               .leading = Some(item_icon(symbols::settings())),
                               .trailing = Some(item_icon(open ? symbols::expand_more() : symbols::chevron_right())),
                               .state_description = open ? "Expanded"_Str : "Collapsed"_Str },
                             ClickAction { [expanded, open] {
                                 expanded.set(!open).unwrap();
                             } },
                             { .segment = open ? ListItemSegment::First : ListItemSegment::Single });
    auto body = list_item_expansion(open, Content { [channels_enabled] [[vui::compose]] () -> Element {
                                        return notification_channels(channels_enabled);
                                    } });
    return list_preview("Expandable"_str, compose::Column { rstd::move(heading), rstd::move(body) }, theme, width);
}

auto favorite_action(ref<str> label, compose::State<bool> state, bool selected) -> ListItemSlot {
    return ListItemSlot { [label, state, selected] [[vui::compose]] (const ListItemScope &) -> Element {
        return icon_toggle_button(String::make(label), ButtonSlot { [](const ButtonContentScope &scope) {
                                      return symbol(symbols::favorite(), scope.icon_size, scope.color).unwrap();
                                  } },
                                  selected,
                                  Action<void(bool)> { [state](bool next) {
                                      state.set(next).unwrap();
                                  } },
                                  { .variant = IconButtonVariant::FilledTonal, .size = ButtonSize::ExtraSmall });
    } };
}

[[vui::compose]]
auto trailing_action_items(const Theme &theme, Scalar width) -> Element {
    auto downloads = compose::state(false);
    auto notes = compose::state(true);
    const ListItemOptions options { .trailing_fill_height = true };
    auto one = list_item({ .headline = "Downloads"_Str,
                           .trailing = Some(favorite_action("Favorite downloads"_str, downloads, compose::read(downloads.value()).value())) },
                         options);
    auto three = list_item(
        { .headline = "Coastal trail"_Str,
          .overline = "FIELD NOTES"_Str,
          .supporting = "Map, photos and route details"_Str,
          .trailing = Some(favorite_action("Favorite field notes"_str, notes, compose::read(notes.value()).value())) },
        options);
    return list_preview("Trailing actions"_str, compose::Column { rstd::move(one), rstd::move(three) }.gap(2), theme, width);
}

[[vui::compose]]
auto single_selection(const Theme &theme, Scalar width) -> Element {
    constexpr ref<str> choices[] { "System default"_str, "Compact"_str, "Comfortable"_str };
    constexpr Index count = sizeof(choices) / sizeof(*choices);
    auto selected = compose::state(Index(0));
    const auto current = compose::read(selected.value()).value();
    Vec<Element> rows;
    for (Index index {}; index < count; ++index) {
        const bool active = current == index;
        auto mark =
            ListItemSlot { [active] [[vui::compose]] (const ListItemScope &) -> Element {
                return radio_button(active);
            } };
        rows.push(selectable_list_item({ .headline = String::make(choices[index]), .trailing = Some(rstd::move(mark)) },
                                       active,
                                       ClickAction { [selected, index] {
                                           selected.set(index).unwrap();
                                       } },
                                       { .segment = list_item_segment(index, count) })
                      .key(compose::Key { Serial(index) }));
    }
    return list_preview("Single selection"_str,
                        radio_group(compose::Column { rstd::move(rows) }.gap(list_item_segment_gap()), count),
                        theme,
                        width);
}

[[vui::compose]]
auto multiple_selection(const Theme &theme, Scalar width) -> Element {
    constexpr ref<str> choices[] { "Photos"_str, "Route notes"_str, "Offline maps"_str };
    constexpr Index count = sizeof(choices) / sizeof(*choices);
    auto selection = compose::state(1u);
    const auto current = compose::read(selection.value()).value();
    Vec<Element> rows;
    for (Index index {}; index < count; ++index) {
        const auto bit = 1u << index;
        const bool checked = (current & bit) != 0;
        const bool enabled = index != count - 1;
        auto mark = ListItemSlot { [checked, enabled] [[vui::compose]] (const ListItemScope &) -> Element {
            return checkbox(checked, { .enabled = enabled });
        } };
        auto change = Action<void(bool)> { [selection, bit](bool next) {
            selection.update([bit, next](unsigned value) {
                         return next ? value | bit : value & ~bit;
                     })
                .unwrap();
        } };
        rows.push(toggleable_list_item({ .headline = String::make(choices[index]), .trailing = Some(rstd::move(mark)) },
                                       checked,
                                       rstd::move(change),
                                       { .enabled = enabled, .segment = list_item_segment(index, count) })
                      .key(compose::Key { Serial(index) }));
    }
    return list_preview("Multiple selection"_str, compose::Column { rstd::move(rows) }.gap(list_item_segment_gap()), theme, width);
}

[[vui::compose]]
auto lazy_items(const Theme &theme, Scalar width) -> Element {
    auto selected = compose::state(Index(0));
    LazyContent items;
    vui::compose::require(items.items(
        120,
        [selected] [[vui::compose]] (Index index) -> Element {
            const auto current = compose::read(selected.value()).value();
            return selectable_list_item({ .headline = rstd::format("Document {:03}", index + 1),
                                          .supporting = "Reading list"_Str,
                                          .leading = Some(item_icon(symbols::favorite())) },
                                        current == index,
                                        ClickAction { [selected, index] {
                                            selected.set(index).unwrap();
                                        } });
        },
        [](Index index) {
            return LazyItemInfo { .key = Some(compose::Key { Serial(index) }) };
        }));
    auto viewport = lazy_column(rstd::move(items), { .estimated_extent = 72 })
                        .style(NodeStyleBuilder {}.height(240).horizontal(Alignment::Stretch).build());
    return list_preview("Lazy list · 120 items"_str, rstd::move(viewport), theme, width);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto list_items_page(const Theme &theme, Scalar width) -> Element {
    constexpr Scalar gap = 12;
    const bool wide = width >= 560;
    const auto selection_width = wide ? (width - gap) / 2 : width;
    const bool compare_side_by_side = width >= 760;
    const auto comparison_width = compare_side_by_side ? (width - gap) / 2 : width;
    auto standard = standard_items(theme, comparison_width);
    auto baseline = baseline_items(theme, comparison_width);
    auto comparison = native(compare_side_by_side ? LayoutKind::Row : LayoutKind::Column,
                             elements({ rstd::move(standard), rstd::move(baseline) }))
                          .gap(compare_side_by_side ? gap : 20);
    auto single = single_selection(theme, selection_width);
    auto multiple = multiple_selection(theme, selection_width);
    auto selections =
        native(wide ? LayoutKind::Row : LayoutKind::Column, elements({ rstd::move(single), rstd::move(multiple) }))
            .gap(gap);
    auto expandable = expandable_items(theme, width);
    auto actions = trailing_action_items(theme, width);
    auto lazy = lazy_items(theme, width);
    return compose::Column { rstd::move(comparison), rstd::move(selections), rstd::move(expandable), rstd::move(actions), rstd::move(lazy) }
        .gap(20);
}
}
