export module vui.material3.showcase:pages.inputs.scrollbars_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar inset = 16;
constexpr Scalar spacing = 12;

constexpr ref<str> topics[]{"Overview"_str,       "Requirements"_str, "Design"_str,  "Prototypes"_str, "Feedback"_str,
                            "Implementation"_str, "Testing"_str,      "Release"_str, "Follow-up"_str,  "Archive"_str};

auto vertical_content(const Theme &theme, slice<ref<str>> titles) -> Element {
    Vec<Element> entries;
    for (const auto title : titles) {
        auto leading = native(LayoutKind::Leaf).style(NodeStyleBuilder{}.width(12).hit_test_visible(false).build());
        entries.push(compose::Row{rstd::move(leading), center_in_row(label(title, theme, TypographyRole::BodyMedium))}
                         .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).height(40).hit_self(false).build())
                         .key(compose::Key{title}));
    }
    return compose::Column{rstd::move(entries)}
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build())
        .gap(2);
}

auto horizontal_content(const Theme &theme) -> Element {
    Vec<Element> entries;
    for (const auto title : topics) {
        entries.push(compose::Row{center_in_row(label(title, theme, TypographyRole::LabelLarge))}
                         .style(NodeStyleBuilder{}
                                    .width(124)
                                    .height(68)
                                    .padding(12)
                                    .radius(12)
                                    .background(theme.colors.surface_container_high)
                                    .hit_self(false)
                                    .build())
                         .key(compose::Key{title}));
    }
    return compose::Row{rstd::move(entries)}.style(NodeStyleBuilder{}.padding(8).hit_self(false).build()).gap(8);
}

[[vui::compose]]
auto scrollbar_sample(const Theme &theme, ref<str> title, Scalar width, Scalar height, Element content,
                      vui::material3::ScrollbarOptions options, bool interactive) -> Element {
    auto viewport_ref = compose::node();
    const bool horizontal = options.axis == ScrollbarAxis::Horizontal;
    const auto viewport_width = width - 2 * inset;
    constexpr Scalar radius = 12;
    auto viewport = scroll_view(rstd::move(content), {.axes = {.horizontal = horizontal, .vertical = !horizontal},
                                                      .wheel_mode = ScrollWheelMode::SingleAxis,
                                                      .motion = {.enabled = true}})
                        .style(NodeStyleBuilder{}.width(viewport_width).height(height).build())
                        .reference(viewport_ref);
    auto scrollbar = interactive ? interactive_scrollbar(rstd::move(viewport), viewport_ref, options)
                                 : non_interactive_scrollbar(rstd::move(viewport), viewport_ref, options);
    auto frame = compose::Stack{rstd::move(scrollbar)}.style(NodeStyleBuilder{}
                                                                 .width(viewport_width)
                                                                 .height(height)
                                                                 .radius(radius)
                                                                 .clip({true, {0, 0, viewport_width, height}, radius})
                                                                 .background(theme.colors.surface_container_low)
                                                                 .hit_self(false)
                                                                 .build());
    return panel(compose::Column{label(title, theme, TypographyRole::TitleMedium), rstd::move(frame)}.gap(spacing),
                 theme, width, inset);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto scrollbars_page(const Theme &theme, Scalar width) -> Element {
    const auto paired = width >= 510;
    const auto cell_width = paired ? (width - spacing) / 2 : width;
    const auto titles = slice<ref<str>>::from_array(topics);

    auto indicator =
        scrollbar_sample(theme, "Fading indicator"_str, cell_width, 176, vertical_content(theme, titles), {}, false);
    auto interactive = scrollbar_sample(theme, "Interactive"_str, cell_width, 176, vertical_content(theme, titles),
                                        {.fade = false}, true);
    auto vertical = native(paired ? LayoutKind::Row : LayoutKind::Column,
                           elements({rstd::move(indicator), rstd::move(interactive)}))
                        .gap(spacing);
    auto horizontal = scrollbar_sample(theme, "Horizontal"_str, width, 96, horizontal_content(theme),
                                       {.axis = ScrollbarAxis::Horizontal, .fade = false}, true);
    constexpr ref<str> short_list[]{"Overview"_str};
    auto no_overflow =
        scrollbar_sample(theme, "No overflow"_str, width, 48,
                         vertical_content(theme, slice<ref<str>>::from_array(short_list)), {.fade = false}, true);
    return compose::Column{rstd::move(vertical), rstd::move(horizontal), rstd::move(no_overflow)}.gap(spacing);
}
} // namespace showcase
