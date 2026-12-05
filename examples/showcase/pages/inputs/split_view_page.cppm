export module vui.material3.showcase:pages.inputs.split_view_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
struct Note {
    ref<str> title, category, preview;
};

constexpr Note notes[] {
    { "Design notes"_str, "Draft"_str, "Use the same spacing and color roles across the workspace."_str },
    { "Release checklist"_str, "In review"_str, "Check keyboard navigation, try a narrow window, and review dark mode."_str },
    { "Keyboard shortcuts"_str, "Quick reference"_str, "Press Tab to move between controls and Enter to open a note."_str },
};

auto note_pane_style(Color background, Scalar padding) -> NodeStyle {
    return NodeStyleBuilder {}
        .horizontal(Alignment::Stretch)
        .vertical(Alignment::Stretch)
        .padding(padding)
        .radius(16)
        .background(background)
        .hit_self(false)
        .build();
}

[[vui::compose]]
auto adaptive_workspace(const Theme &theme, Scalar width) -> Element {
    auto current = compose::state(Index {});
    auto active = compose::state(AdaptivePane::Primary);
    auto archive = compose::state(false);
    const auto selected = compose::read(current.value()).value();
    const auto showing_archive = compose::read(archive.value()).value();
    const auto destination = [archive, active](compose::Key key) {
        archive.set(key == compose::Key { "archive"_str }).unwrap();
        active.set(AdaptivePane::Primary).unwrap();
    };
    auto icon = [](VectorIcon glyph) {
        return ButtonSlot { [glyph](const ButtonContentScope &context) {
            return symbol(glyph, context.icon_size, context.color).unwrap();
        } };
    };
    Vec<NavigationDestination> destinations;
    destinations.push({ compose::Key { "notes"_str }, "Notebook"_Str, icon(symbols::home()) });
    destinations.push({ compose::Key { "archive"_str }, "Saved"_Str, icon(symbols::favorite()) });
    const auto pane = compose::read(active.value()).value();
    auto primary = Content { [theme, showing_archive, selected, current, active] -> Element {
        const auto &colors = theme.colors;
        Vec<Element> entries;
        for (Index i {}; i < sizeof(notes) / sizeof(notes[0]); ++i) {
            if (showing_archive && i != 1)
                continue;
            entries.push(selectable_list_item(
                             { .headline = String::make(notes[i].title) },
                             selected == i,
                             ClickAction { [current, active, i] {
                                 current.set(i).unwrap();
                                 active.set(AdaptivePane::Secondary).unwrap();
                             } })
                             .key(compose::Key { Serial(i) }));
        }
        return compose::Column { label(showing_archive ? "Saved note"_str : "Notebook"_str, theme, TypographyRole::TitleMedium),
                                 compose::Column { rstd::move(entries) }.gap(4) }
            .gap(6)
            .style(note_pane_style(colors.surface_container_low, 12));
    } };
    auto secondary = Content { [theme, selected, active] -> Element {
        const auto &note = notes[selected];
        auto back = button("Back to notebook"_Str, ClickAction { [active] {
                               active.set(AdaptivePane::Primary).unwrap();
                           } },
                           { .variant = ButtonVariant::Text });
        return compose::Column { label(note.title, theme, TypographyRole::TitleLarge),
                                 label(note.preview, theme, TypographyRole::BodyMedium),
                                 rstd::move(back) }
            .gap(8)
            .style(note_pane_style(theme.colors.surface_container, 12));
    } };
    auto extra = Content { [theme, selected] {
        return compose::Column { label("Status"_str, theme, TypographyRole::TitleMedium),
                                 label(notes[selected].category, theme, TypographyRole::BodyMedium) }
            .gap(6)
            .style(note_pane_style(theme.colors.surface_container_low, 12));
    } };
    auto suite = navigation_suite_scaffold(
                     compose::Key { "workspace-suite"_str },
                     rstd::move(destinations),
                     Some(compose::Key { showing_archive ? "archive"_str : "notes"_str }),
                     Action<void(compose::Key)> { destination },
                     NavigationSuiteBody { [primary, secondary, extra, pane](const NavigationSuiteScope &) {
                         return list_detail_pane_scaffold(compose::Key { "workspace-panes"_str },
                                                          { primary, secondary, Some(Content(extra)) },
                                                          pane,
                                                          { .two_pane_threshold = 400,
                                                            .three_pane_threshold = 560,
                                                            .list_width = 172,
                                                            .supporting_width = 120,
                                                            .minimum_widths = { .primary = 148, .secondary = 208, .extra = 104 } });
                     } },
                     { .rail_threshold = 515 })
                     .style(NodeStyleBuilder {}.width(width - 24).height(350).hit_self(false).build());
    return panel(rstd::move(suite), theme, width, 12);
}
}
}

export namespace showcase {
[[vui::compose]]
auto split_view_page(const Theme &theme, Scalar width) -> Element {
    auto selection = compose::state(Index {});
    const auto selected = compose::read(selection.value()).value();
    const auto &colors = theme.colors;
    Vec<Element> items;
    constexpr Index count = sizeof(notes) / sizeof(notes[0]);
    for (Index i {}; i < count; ++i) {
        auto group = compose::group(compose::Key { i });
        auto item = selectable_list_item({ .headline = String::make(notes[i].title) }, i == selected, ClickAction { [selection, i] {
                                             selection.set(i).unwrap();
                                         } },
                                         { .segment = list_item_segment(i, count) });
        items.push(rstd::move(item));
    }
    auto list =
        compose::Column {
            label("Notes"_str, theme, TypographyRole::TitleMedium),
            compose::Column { rstd::move(items) }.gap(list_item_segment_gap()),
        }
            .gap(8)
            .style(note_pane_style(colors.surface_container_low, 12));

    const auto &note = notes[selected];
    auto detail =
        compose::Column {
            label(note.category, theme, TypographyRole::LabelLarge, colors.primary),
            label(note.title, theme, TypographyRole::HeadlineSmall),
            label(note.preview, theme, TypographyRole::BodyMedium, colors.on_surface_variant),
        }
            .gap(8)
            .style(note_pane_style(colors.surface_container, 16));

    const bool across = width >= 500;
    const Scalar padding = across ? 16 : 12;
    const SplitLayout layout {
        .axis = {
            .leading = {
                .minimum = across ? 196.0 : 216.0,
                .preferred = across ? 232.0 : 226.0,
            },
            .trailing = { .minimum = across ? 192.0 : 140.0 },
            .divider = SplitDividerExtent,
        },
        .orientation = across ? SplitOrientation::Horizontal : SplitOrientation::Vertical,
    };
    auto workspace = vui::material3::split_view(rstd::move(list), rstd::move(detail),
                                               { .control = { .layout = layout,
                                                              .transition = Some(SpringSpec { .stiffness = 250, .damping_ratio = .85 }),
                                                              .collapse_anchors = { .leading = true, .trailing = true } } })
                         .style(NodeStyleBuilder {}.width(width - padding * 2).height(across ? 300 : 460).build());
    return compose::Column {
        label("Collapsible panes"_str, theme, TypographyRole::TitleLarge),
        panel(rstd::move(workspace), theme, width, padding),
        label("Adaptive workspace"_str, theme, TypographyRole::TitleLarge),
        adaptive_workspace(theme, width),
    }
        .gap(10);
}
}
