export module vui.material3.showcase:pages.inputs.split_view_page;
import :shared.style;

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

constexpr Note notes[]{
    {"Design notes"_str, "Draft"_str, "Use the same spacing and color roles across the workspace."_str},
    {"Release checklist"_str, "In review"_str,
     "Check keyboard navigation, try a narrow window, and review dark mode."_str},
    {"Keyboard shortcuts"_str, "Quick reference"_str,
     "Press Tab to move between controls and Enter to open a note."_str},
};

auto note_pane_style(Color background, Scalar padding) -> NodeStyle {
    return NodeStyleBuilder{}
        .horizontal(Alignment::Stretch)
        .vertical(Alignment::Stretch)
        .padding(padding)
        .radius(16)
        .background(background)
        .hit_self(false)
        .build();
}
}
}

export namespace showcase {
[[vui::compose]]
auto split_view_page(const Theme &theme, Scalar width) -> Element {
    auto selection = compose::state(Index{});
    const auto selected = compose::read(selection.value()).value();
    const auto &colors = theme.colors;
    Vec<Element> items;
    constexpr Index count = sizeof(notes) / sizeof(notes[0]);
    for (Index i{}; i < count; ++i) {
        auto group = compose::group(compose::Key{i});
        auto item = selectable_list_item({.headline = String::make(notes[i].title)}, i == selected,
                                         ClickAction{[selection, i] { selection.set(i).unwrap(); }},
                                         {.segment = list_item_segment(i, count)});
        items.push(rstd::move(item));
    }
    auto list =
        compose::Column{
            label("Notes"_str, theme, TypographyRole::TitleMedium),
            compose::Column{rstd::move(items)}.gap(list_item_segment_gap()),
        }
            .gap(8)
            .style(note_pane_style(colors.surface_container_low, 12));

    const auto &note = notes[selected];
    auto detail =
        compose::Column{
            label(note.category, theme, TypographyRole::LabelLarge, colors.primary),
            label(note.title, theme, TypographyRole::HeadlineSmall),
            label(note.preview, theme, TypographyRole::BodyMedium, colors.on_surface_variant),
        }
            .gap(8)
            .style(note_pane_style(colors.surface_container, 16));

    const bool across = width >= 500;
    const Scalar padding = across ? 16 : 12;
    const SplitLayout layout{
        .axis =
            {
                .leading =
                    {
                        .minimum = across ? 196.0 : 216.0,
                        .preferred = across ? 232.0 : 226.0,
                        .maximum = Some(across ? 320.0 : 260.0),
                    },
                .trailing = {.minimum = across ? 192.0 : 140.0},
                .divider = SplitDividerExtent,
            },
        .orientation = across ? SplitOrientation::Horizontal : SplitOrientation::Vertical,
    };
    auto workspace = vui::material3::split_view(rstd::move(list), rstd::move(detail), {.control = {.layout = layout}})
                         .style(NodeStyleBuilder{}.width(width - padding * 2).height(across ? 300 : 460).build());
    return compose::Column{
        label("List and detail"_str, theme, TypographyRole::TitleLarge),
        panel(rstd::move(workspace), theme, width, padding),
    }
        .gap(10);
}
}
