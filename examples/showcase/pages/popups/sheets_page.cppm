export module vui.material3.showcase:pages.popups.sheets_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

namespace showcase {
namespace {
auto sample(ref<str> title, Element content, const Theme &theme) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(content) }.gap(8);
}

auto viewport(Element content, const Theme &theme, Scalar width, Scalar height) -> Element {
    constexpr Scalar radius = 24;
    return compose::Stack { rstd::move(content) }.style(
        NodeStyleBuilder {}
            .width(width)
            .height(height)
            .clip({ true, Shape::rounded_rect({ 0, 0, width, height }, radius) })
            .background(theme.colors.surface_container_lowest)
            .hit_self(false)
            .build());
}

auto preview_body(ref<str> title, Element content, const Theme &theme) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(content) }.gap(8).style(
        NodeStyleBuilder {}.padding(16).horizontal(Alignment::Stretch).hit_self(false).build());
}

[[vui::compose]]
auto standard_bottom_example(const Theme &theme, Scalar width) -> Element {
    auto value = compose::state(BottomSheetValue::PartiallyExpanded);
    auto track = compose::state(false);
    const auto current = compose::read(value.value()).value();
    const bool next = compose::read(track.value()).value();
    const auto track_name = next ? "Morning light"_str : "Blue hour"_str;
    auto next_track = button("Next track"_Str, ClickAction { [track, next] {
                                 (void)track.set(!next);
                             } },
                             { .variant = ButtonVariant::Outlined });
    Vec<Element> actions;
    actions.push(rstd::move(next_track));
    if (current == BottomSheetValue::Hidden) {
        actions.push(button("Show player"_Str,
                            ClickAction { [value] {
                                (void)value.set(BottomSheetValue::PartiallyExpanded);
                            } },
                            { .variant = ButtonVariant::Text }));
    }
    auto body = preview_body("Playlist"_str, compose::Column { rstd::move(actions) }.gap(6), theme);
    auto content = Content { [theme, value, current, track_name] [[vui::compose]] () -> Element {
        const bool open = current == BottomSheetValue::Expanded;
        const auto next_value = open ? BottomSheetValue::PartiallyExpanded : BottomSheetValue::Expanded;
        auto toggle =
            button(String::make(open ? "Collapse"_str : "Expand"_str),
                   ClickAction { [value, next_value] {
                       (void)value.set(next_value);
                   } },
                   { .variant = ButtonVariant::Text });
        auto header = compose::Row { center_in_row(label("Now playing"_str, theme, TypographyRole::TitleMedium)),
                                     rstd::move(toggle) }
                          .gap(4);
        auto hide = button("Hide player"_Str, ClickAction { [value] {
                               (void)value.set(BottomSheetValue::Hidden);
                           } },
                           { .variant = ButtonVariant::Text });
        return compose::Column { rstd::move(header), label(track_name, theme, TypographyRole::HeadlineSmall), rstd::move(hide) }
            .gap(6)
            .style(NodeStyleBuilder {}.padding(12).horizontal(Alignment::Stretch).hit_self(false).build());
    } };
    auto sheet = bottom_sheet_scaffold(
        rstd::move(body),
        current,
        rstd::move(content),
        Action<void(BottomSheetValue)> { [value](BottomSheetValue next_value) {
            (void)value.set(next_value);
        } },
        { .peek_height = 104 });
    return sample("Standard bottom sheet"_str, viewport(rstd::move(sheet), theme, width, 300), theme);
}

[[vui::compose]]
auto filter_choice(ref<str> name, State<bool> state, const Theme &theme) -> Element {
    auto mark = checkbox(String::make(name), compose::read(state.value()).value(), Action<void(bool)> { [state](bool checked) {
                             (void)state.set(checked);
                         } });
    auto caption =
        with_semantics(center_in_row(label(name, theme, TypographyRole::BodyLarge)), { .exclude_subtree = true });
    return compose::Row { rstd::move(mark), rstd::move(caption) }.gap(6);
}

[[vui::compose]]
auto standard_side_example(const Theme &theme, Scalar width) -> Element {
    auto opened = compose::state(false);
    auto offline = compose::state(false);
    const bool visible = compose::read(opened.value()).value();
    auto trigger =
        button(String::make(visible ? "Hide"_str : "Filters"_str),
               ClickAction { [opened, visible] {
                   (void)opened.set(!visible);
               } },
               { .variant = ButtonVariant::Outlined });
    auto status = label(compose::read(offline.value()).value() ? "Offline only"_str : "All items"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant);
    auto body = preview_body("Library"_str, compose::Column { rstd::move(status), rstd::move(trigger) }.gap(8), theme);
    auto close = ClickAction { [opened] {
        (void)opened.set(false);
    } };
    auto content = Content { [theme, offline, close] [[vui::compose]] () -> Element {
        auto filter = filter_choice("Offline"_str, offline, theme);
        auto done = button("Done"_Str, close, { .variant = ButtonVariant::Text });
        return compose::Column { label("Filters"_str, theme, TypographyRole::TitleLarge), rstd::move(filter), rstd::move(done) }
            .gap(8)
            .style(NodeStyleBuilder {}.padding(12).horizontal(Alignment::Stretch).hit_self(false).build());
    } };
    auto sheet = standard_side_sheet(rstd::move(body), visible, rstd::move(content), close, { .layout = SideSheetLayout::Coplanar, .width = min(Scalar(256), width * .52) });
    return sample("Standard side sheet"_str, viewport(rstd::move(sheet), theme, width, 230), theme);
}

[[vui::compose]]
auto save_sheet(const Theme &theme, ClickAction close) -> Element {
    auto favorites = button("Favorites"_Str, close, { .variant = ButtonVariant::FilledTonal });
    auto reading = button("Read later"_Str, close, { .variant = ButtonVariant::Outlined });
    auto cancel = button("Cancel"_Str, close, { .variant = ButtonVariant::Text });
    return compose::Column { label("Save to collection"_str, theme, TypographyRole::HeadlineSmall), rstd::move(favorites), rstd::move(reading), rstd::move(cancel) }
        .gap(8)
        .style(NodeStyleBuilder {}.padding(20).horizontal(Alignment::Stretch).hit_self(false).build());
}

[[vui::compose]]
auto download_queue(const Theme &theme, ClickAction close) -> Element {
    auto files = compose::Column { list_item({ .headline = "Atlas.pdf"_Str, .trailing_text = "8 MB"_Str }),
                                   list_item({ .headline = "Field notes.txt"_Str, .trailing_text = "16 KB"_Str }),
                                   list_item({ .headline = "Reference photos.zip"_Str, .trailing_text = "42 MB"_Str }),
                                   list_item({ .headline = "Route map.svg"_Str, .trailing_text = "328 KB"_Str }),
                                   list_item({ .headline = "Trail markers.png"_Str, .trailing_text = "3 MB"_Str }),
                                   list_item({ .headline = "Trip summary.pdf"_Str, .trailing_text = "2 MB"_Str }) };
    auto list = scroll_view(rstd::move(files), { .motion = { .enabled = true, .synchronous_drag = true }, .viewport_layout = { .fit_width = true } })
                    .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).height(220).build());
    auto done = button("Done"_Str, close, { .variant = ButtonVariant::Text });
    return compose::Column { label("Download queue"_str, theme, TypographyRole::HeadlineSmall), rstd::move(list), rstd::move(done) }
        .gap(8)
        .style(NodeStyleBuilder {}.padding(20).horizontal(Alignment::Stretch).hit_self(false).build());
}

[[vui::compose]]
auto filter_sheet(const Theme &theme, ClickAction close) -> Element {
    auto starred = compose::state(false);
    auto offline = compose::state(false);
    auto starred_choice = filter_choice("Starred"_str, starred, theme);
    auto offline_choice = filter_choice("Offline"_str, offline, theme);
    auto apply = button("Apply filters"_Str, close);
    auto cancel = button("Cancel"_Str, close, { .variant = ButtonVariant::Text });
    return compose::Column { label("Filters"_str, theme, TypographyRole::HeadlineSmall), rstd::move(starred_choice), rstd::move(offline_choice), rstd::move(apply), rstd::move(cancel) }
        .gap(8)
        .style(NodeStyleBuilder {}.padding(16).horizontal(Alignment::Stretch).hit_self(false).build());
}
} // namespace
} // namespace showcase

export namespace showcase {
struct SheetShowcaseState {
    BottomSheetValue bottom { BottomSheetValue::Hidden };
    bool side {};
    bool download_queue {};

    friend auto operator==(const SheetShowcaseState &, const SheetShowcaseState &) -> bool = default;
};

[[vui::compose]]
auto sheets_page(const Theme &theme, Scalar width, State<SheetShowcaseState> state) -> Element {
    auto modal_bottom = button("Open bottom sheet"_Str,
                               ClickAction { [state] {
                                   (void)state.set({ .bottom = BottomSheetValue::Expanded });
                               } });
    auto modal_scrollable = button("Open scrollable sheet"_Str, ClickAction { [state] {
                                       (void)state.set({ .bottom = BottomSheetValue::Expanded, .download_queue = true });
                                   } },
                                   { .variant = ButtonVariant::FilledTonal });
    auto modal_side = button("Open side sheet"_Str, ClickAction { [state] {
                                 (void)state.set({ .side = true });
                             } },
                             { .variant = ButtonVariant::FilledTonal });
    constexpr Scalar padding = 16;
    auto buttons = flow_row(elements({ rstd::move(modal_bottom), rstd::move(modal_scrollable), rstd::move(modal_side) }),
                            { .column_spacing = 8, .row_spacing = 8 })
                       .style(NodeStyleBuilder {}.width(width - 2 * padding).hit_self(false).build());
    auto modals = sample("Modal sheets"_str, panel(rstd::move(buttons), theme, width, padding), theme);
    auto bottom = standard_bottom_example(theme, width);
    auto side = standard_side_example(theme, width);
    return compose::Column { rstd::move(modals), rstd::move(bottom), rstd::move(side) }.gap(18);
}

[[vui::compose]]
auto sheet_overlays(const Theme &theme, State<SheetShowcaseState> state) -> Element {
    const auto current = compose::read(state.value()).value();
    auto close = ClickAction { [state] {
        (void)state.set(SheetShowcaseState {});
    } };
    auto close_bottom =
        ClickAction { [state, queued = current.download_queue] {
            (void)state.set({ .download_queue = queued });
        } };
    auto bottom_body = Content { [theme, close_bottom, queued = current.download_queue] [[vui::compose]] () -> Element {
        if (queued)
            return download_queue(theme, close_bottom);
        return save_sheet(theme, close_bottom);
    } };
    auto bottom = modal_bottom_sheet(
        current.bottom,
        rstd::move(bottom_body),
        Action<void(BottomSheetValue)> { [state, queued = current.download_queue](BottomSheetValue value) {
            (void)state.set({ .bottom = value, .download_queue = queued });
        } },
        { .allow_partial = false, .nested_drag = current.download_queue });
    auto side_body = Content { [theme, close] [[vui::compose]] () -> Element {
        return filter_sheet(theme, close);
    } };
    auto side = modal_side_sheet(current.side, rstd::move(side_body), close);
    return fragment(elements({ rstd::move(bottom), rstd::move(side) }));
}
} // namespace showcase
