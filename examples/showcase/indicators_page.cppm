module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:indicators_page;
import :style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar panel_padding = 14;
constexpr Scalar specimen_gap = 10;

auto specimen(const Theme &theme, Element content, Scalar width) -> Element {
    auto center = stack({rstd::move(content)})
        .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
    return stack({rstd::move(center)})
        .style(NodeStyleBuilder{}.width(width).height(66).radius(14)
            .background(theme.colors.surface_container_low).hit_self(false).build());
}

auto loading_samples(const Theme &theme, Scalar width, Option<Scalar> progress, bool animate)
    -> ComposeResult<Element> {
    const auto cell = (width - 2 * panel_padding - specimen_gap) / 2;
    LoadingIndicatorOptions options;
    options.progress = progress;
    options.animate = animate;
    options.label = progress ? "Determinate loading"_str : "Indeterminate loading"_str;
    auto uncontained = rstd_try(loading_indicator(options));
    options.label = progress ? "Determinate contained loading"_str : "Indeterminate contained loading"_str;
    auto contained = rstd_try(contained_loading_indicator(options));
    auto plain = column({
        specimen(theme, rstd::move(uncontained), cell),
        label("Uncontained"_str, theme, TypographyRole::LabelMedium),
    }).gap(4);
    auto decorated = column({
        specimen(theme, rstd::move(contained), cell),
        label("Contained"_str, theme, TypographyRole::LabelMedium),
    }).gap(4);
    auto samples = column({
        label(progress ? "Determinate"_str : "Indeterminate"_str, theme, TypographyRole::TitleMedium),
        row({rstd::move(plain), rstd::move(decorated)}).gap(specimen_gap),
    }).gap(8);
    return Ok(panel(rstd::move(samples), theme, width, panel_padding));
}

auto loading_examples(const Theme &theme, Scalar width, Scalar progress, bool animate) -> ComposeResult<Element> {
    const bool paired = width >= 512;
    const auto cell = paired ? (width - specimen_gap) / 2 : width;
    auto determinate = rstd_try(loading_samples(theme, cell, Some(Scalar(progress)), animate));
    auto indeterminate = rstd_try(loading_samples(theme, cell, {}, animate));
    return Ok(native(paired ? LayoutKind::Row : LayoutKind::Column,
        elements({rstd::move(determinate), rstd::move(indeterminate)})).gap(specimen_gap));
}

auto progress_row(const Theme &theme, Scalar width, Option<Scalar> progress, bool animate, bool wavy)
    -> ComposeResult<Element> {
    constexpr Scalar circular_width = 68;
    const auto linear_width = width - circular_width - specimen_gap;
    ProgressIndicatorOptions options;
    options.progress = progress;
    options.animate = animate;
    options.extent = Some(Scalar(linear_width - 24));
    if (wavy)
        options.label = progress ? "Determinate wavy linear progress"_str : "Indeterminate wavy linear progress"_str;
    else
        options.label = progress ? "Determinate linear progress"_str : "Indeterminate linear progress"_str;
    auto linear = rstd_try(wavy ? linear_wavy_progress_indicator(options) : linear_progress_indicator(options));
    options.extent = None();
    if (wavy)
        options.label = progress ? "Determinate wavy circular progress"_str : "Indeterminate wavy circular progress"_str;
    else
        options.label = progress ? "Determinate circular progress"_str : "Indeterminate circular progress"_str;
    auto circular = rstd_try(wavy ? circular_wavy_progress_indicator(options) : circular_progress_indicator(options));
    auto tiles = row({specimen(theme, rstd::move(linear), linear_width),
        specimen(theme, rstd::move(circular), circular_width)}).gap(specimen_gap);
    return Ok(column({
        label(progress ? "Determinate"_str : "Indeterminate"_str, theme, TypographyRole::LabelLarge),
        rstd::move(tiles),
    }).gap(5));
}

auto progress_examples(const Theme &theme, Scalar width, Scalar progress, bool animate, bool wavy)
    -> ComposeResult<Element> {
    const auto body = width - 2 * panel_padding;
    auto determinate = rstd_try(progress_row(theme, body, Some(Scalar(progress)), animate, wavy));
    auto indeterminate = rstd_try(progress_row(theme, body, {}, animate, wavy));
    return Ok(panel(column({
        label(wavy ? "Wavy"_str : "Flat"_str, theme, TypographyRole::TitleMedium),
        rstd::move(determinate), rstd::move(indeterminate),
    }).gap(12), theme, width, panel_padding));
}
}
}

export namespace showcase {
struct IndicatorsDemo {
    Scalar progress{.42};
    bool animate{true};

    auto screen(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        const auto body = width - 2 * panel_padding;
        auto track = slider_style(theme);
        track.length = body - track.thumb_size;
        auto slider = rstd_try(vui::material3::slider("Sample progress"_str, progress,
            ValueAction{[this, invalidate](Scalar value) {
                progress = value;
                invalidate();
            }}, {.style = Some(track)}));
        auto pause = rstd_try(button(animate ? "Pause motion"_str : "Resume motion"_str,
            ClickAction{[this, invalidate] {
                animate = !animate;
                invalidate();
            }}, {.variant = ButtonVariant::Outlined}));
        const auto percent = rstd::format("{}%", unsigned(progress * 100 + .5));
        auto amount = center_in_row(label(percent.as_str(), theme, TypographyRole::TitleLarge));
        auto toggle = stack({rstd::move(pause)})
            .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
        auto toolbar = stack({rstd::move(amount), rstd::move(toggle)})
            .style(NodeStyleBuilder{}.width(body).height(44).hit_self(false).build());
        auto controls = panel(column({rstd::move(toolbar), rstd::move(slider)}).gap(4), theme, width, panel_padding);
        auto loading = rstd_try(loading_examples(theme, width, progress, animate));
        auto flat = rstd_try(progress_examples(theme, width, progress, animate, false));
        auto wavy = rstd_try(progress_examples(theme, width, progress, animate, true));
        auto title = [&](ref<str> name) { return label(name, theme, TypographyRole::TitleLarge); };
        return Ok(column({
            label("Loading & Progress"_str, theme,
                width >= 512 ? TypographyRole::DisplayMedium : TypographyRole::HeadlineLarge),
            rstd::move(controls),
            column({title("Loading indicator"_str), rstd::move(loading)}).gap(10),
            column({title("Progress indicators"_str), rstd::move(flat), rstd::move(wavy)}).gap(10),
        }).gap(20));
    }
};
}
