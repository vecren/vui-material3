export module vui.material3.showcase:pages.styles.typography_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::format;

namespace showcase {
namespace {
using enum TypographyRole;

struct Specimen {
    ref<str> name;
    ref<str> size;
    TypographyRole standard, emphasized;
};

constexpr Specimen specimens[] {
    { "Display"_str, "L"_str, DisplayLarge, DisplayLargeEmphasized },
    { "Display"_str, "M"_str, DisplayMedium, DisplayMediumEmphasized },
    { "Display"_str, "S"_str, DisplaySmall, DisplaySmallEmphasized },
    { "Headline"_str, "L"_str, HeadlineLarge, HeadlineLargeEmphasized },
    { "Headline"_str, "M"_str, HeadlineMedium, HeadlineMediumEmphasized },
    { "Headline"_str, "S"_str, HeadlineSmall, HeadlineSmallEmphasized },
    { "Title"_str, "L"_str, TitleLarge, TitleLargeEmphasized },
    { "Title"_str, "M"_str, TitleMedium, TitleMediumEmphasized },
    { "Title"_str, "S"_str, TitleSmall, TitleSmallEmphasized },
    { "Label"_str, "L"_str, LabelLarge, LabelLargeEmphasized },
    { "Label"_str, "M"_str, LabelMedium, LabelMediumEmphasized },
    { "Label"_str, "S"_str, LabelSmall, LabelSmallEmphasized },
    { "Body"_str, "L"_str, BodyLarge, BodyLargeEmphasized },
    { "Body"_str, "M"_str, BodyMedium, BodyMediumEmphasized },
    { "Body"_str, "S"_str, BodySmall, BodySmallEmphasized },
};

constexpr auto standard_name = "Standard"_str;
constexpr auto emphasized_name = "Emphasized"_str;

auto size_badge(const Theme &theme, ref<str> size) -> Element {
    constexpr Scalar side = 20;
    auto type = label(size, theme, LabelMedium, theme.colors.on_tertiary_container)
                    .style(NodeStyleBuilder {}
                               .horizontal(Alignment::Center)
                               .vertical(Alignment::Center)
                               .hit_test_visible(false)
                               .build());
    return compose::Stack { rstd::move(type) }.style(NodeStyleBuilder {}
                                                         .width(side)
                                                         .height(side)
                                                         .radius(5)
                                                         .vertical(Alignment::Center)
                                                         .background(theme.colors.tertiary_container)
                                                         .hit_test_visible(false)
                                                         .build());
}

auto specimen_card(const Theme &theme, const Specimen &specimen, TypographyRole role, Scalar width, ref<str> variant)
    -> Element {
    const auto style = theme.typography.get(role);
    const auto metrics = format("{} / {} · {}", style.size, style.line_height, style.weight);
    auto caption = label(metrics.as_str(), theme, LabelMedium, theme.colors.on_surface_variant);
    auto sample = label(specimen.name, theme, role, theme.colors.on_surface_variant)
                      .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
    auto badge = size_badge(theme, specimen.size);
    if (!variant.is_empty()) {
        auto name = label(variant, theme, LabelMedium, theme.colors.on_surface_variant);
        caption = compose::Row { rstd::move(name), rstd::move(caption), rstd::move(badge) }.gap(8);
    } else {
        sample = compose::Row { rstd::move(sample), rstd::move(badge) }.gap(10);
    }
    auto content = compose::Column { rstd::move(caption), rstd::move(sample) }.style(
        NodeStyleBuilder {}
            .padding(12)
            .gap(8)
            .horizontal(Alignment::Stretch)
            .radius(7)
            .background(theme.colors.surface_container_lowest)
            .hit_self(false)
            .build());
    return compose::Stack { rstd::move(content) }.style(
        NodeStyleBuilder {}.width(width).padding(1).radius(8).background(theme.colors.tertiary).hit_self(false).build());
}
}
}

export namespace showcase {
auto typography_artwork(const Theme &theme, Scalar width) -> Element {
    auto standard = label("Aa"_str, theme, DisplaySmall, theme.colors.on_secondary_container);
    auto emphasized = label("Aa"_str, theme, DisplaySmallEmphasized, theme.colors.on_secondary_container);
    auto center = [](Element type) {
        return rstd::move(type).style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
    };
    auto type = compose::Row { center(rstd::move(standard)), center(rstd::move(emphasized)) }.style(
        NodeStyleBuilder {}.gap(14).horizontal(Alignment::Center).vertical(Alignment::Center).build());
    return compose::Stack { rstd::move(type) }.style(NodeStyleBuilder {}
                                                         .width(width)
                                                         .height(56)
                                                         .radius(12)
                                                         .background(theme.colors.secondary_container)
                                                         .hit_self(false)
                                                         .build());
}

auto typography_page(const Theme &theme, Scalar width) -> Element {
    constexpr Scalar gap = 10;
    const bool paired = width >= 560;
    const auto card_width = paired ? (width - gap) / 2 : width;
    Vec<Element> rows;
    if (paired) {
        Vec<Element> headings;
        for (const auto title : { standard_name, emphasized_name }) {
            headings.push(compose::Stack { label(title, theme, TitleMedium) }.style(
                NodeStyleBuilder {}.width(card_width).hit_self(false).build()));
        }
        rows.push(compose::Row { rstd::move(headings) }.gap(gap));
    }
    for (const auto &specimen : specimens) {
        auto baseline = specimen_card(theme, specimen, specimen.standard, card_width, paired ? ""_str : standard_name);
        auto expressive =
            specimen_card(theme, specimen, specimen.emphasized, card_width, paired ? ""_str : emphasized_name);
        rows.push(native(paired ? LayoutKind::Row : LayoutKind::Column,
                         elements({ rstd::move(baseline), rstd::move(expressive) }))
                      .gap(paired ? gap : 4));
    }
    return compose::Column {
        label("Size / line height · weight"_str, theme, BodyMedium, theme.colors.on_surface_variant),
        compose::Column { rstd::move(rows) }.gap(gap),
    }
        .gap(12);
}
}
