module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.indicators.indicators_page;
import :shared.style;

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
    auto center = compose::Stack { rstd::move(content) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
    return compose::Stack { rstd::move(center) }.style(NodeStyleBuilder {}
                                                           .width(width)
                                                           .height(66)
                                                           .radius(14)
                                                           .background(theme.colors.surface_container_low)
                                                           .hit_self(false)
                                                           .build());
}

auto loading_samples(const Theme &theme, Scalar width, Option<Scalar> progress, bool animate) -> Element {
    const auto cell = (width - 2 * panel_padding - specimen_gap) / 2;
    auto uncontained =
        loading_indicator({ .progress = progress,
                            .animate = animate,
                            .label = Some(progress ? "Determinate loading"_Str : "Indeterminate loading"_Str) });
    auto contained = contained_loading_indicator(
        { .progress = progress,
          .animate = animate,
          .label = Some(progress ? "Determinate contained loading"_Str : "Indeterminate contained loading"_Str) });
    auto plain =
        compose::Column {
            specimen(theme, rstd::move(uncontained), cell),
            label("Uncontained"_str, theme, TypographyRole::LabelMedium),
        }
            .gap(4);
    auto decorated =
        compose::Column {
            specimen(theme, rstd::move(contained), cell),
            label("Contained"_str, theme, TypographyRole::LabelMedium),
        }
            .gap(4);
    auto samples =
        compose::Column {
            label(progress ? "Determinate"_str : "Indeterminate"_str, theme, TypographyRole::TitleMedium),
            compose::Row { rstd::move(plain), rstd::move(decorated) }.gap(specimen_gap),
        }
            .gap(8);
    return panel(rstd::move(samples), theme, width, panel_padding);
}

auto loading_examples(const Theme &theme, Scalar width, Scalar progress, bool animate) -> Element {
    const bool paired = width >= 512;
    const auto cell = paired ? (width - specimen_gap) / 2 : width;
    auto determinate = loading_samples(theme, cell, Some(Scalar(progress)), animate);
    auto indeterminate = loading_samples(theme, cell, {}, animate);
    return native(paired ? LayoutKind::Row : LayoutKind::Column,
                  elements({ rstd::move(determinate), rstd::move(indeterminate) }))
        .gap(specimen_gap);
}

auto fit_examples(const Theme &theme, Scalar width, Scalar progress) -> Element {
    const auto available = width - 2 * panel_padding;
    const bool horizontal = available >= 390;
    const auto cell = horizontal ? (available - 2 * specimen_gap) / 3 : available;
    struct FitSample {
        ref<str> title, semantic_label;
        LoadingIndicatorFit fit;
        Scalar active_size;
    };
    constexpr FitSample samples[] {
        { "Conservative"_str, "Conservative loading fit"_str, LoadingIndicatorFit::Conservative, 34 },
        { "Radial"_str, "Radial loading fit"_str, LoadingIndicatorFit::Radial, 34 },
        { "Larger active shape"_str, "Large active loading shape"_str, LoadingIndicatorFit::Radial, 48 },
    };
    Vec<Element> tiles;
    for (const auto &sample : samples) {
        auto indicator = contained_loading_indicator({ .progress = Some(Scalar(progress)),
                                                       .size = Some(Scalar(56)),
                                                       .label = Some(String::make(sample.semantic_label)),
                                                       .active_size = Some(Scalar(sample.active_size)),
                                                       .fit = sample.fit });
        tiles.push(compose::Column { specimen(theme, rstd::move(indicator), cell),
                                     label(sample.title, theme, TypographyRole::LabelMedium) }
                       .gap(4));
    }
    auto comparison = native(horizontal ? LayoutKind::Row : LayoutKind::Column, rstd::move(tiles)).gap(specimen_gap);
    return panel(
        compose::Column { label("Shape fitting"_str, theme, TypographyRole::TitleMedium), rstd::move(comparison) }.gap(8),
        theme,
        width,
        panel_padding);
}

auto progress_row(const Theme &theme, Scalar width, Option<Scalar> progress, bool animate, bool wavy) -> Element {
    constexpr Scalar circular_width = 68;
    const auto linear_width = width - circular_width - specimen_gap;
    auto linear_options = ProgressIndicatorOptions { .progress = progress,
                                                     .extent = Some(Scalar(linear_width - 24)),
                                                     .animate = animate,
                                                     .label = wavy       ? progress ? "Determinate wavy linear progress"_Str
                                                                                    : "Indeterminate wavy linear progress"_Str
                                                              : progress ? "Determinate linear progress"_Str
                                                                         : "Indeterminate linear progress"_Str };
    auto circular_options = ProgressIndicatorOptions {
        .progress = progress,
        .animate = animate,
        .label = wavy       ? progress ? "Determinate wavy circular progress"_Str : "Indeterminate wavy circular progress"_Str
                 : progress ? "Determinate circular progress"_Str
                            : "Indeterminate circular progress"_Str
    };
    auto linear = wavy ? linear_wavy_progress_indicator(rstd::move(linear_options))
                       : linear_progress_indicator(rstd::move(linear_options));
    auto circular = wavy ? circular_wavy_progress_indicator(rstd::move(circular_options))
                         : circular_progress_indicator(rstd::move(circular_options));
    auto tiles = compose::Row { specimen(theme, rstd::move(linear), linear_width),
                                specimen(theme, rstd::move(circular), circular_width) }
                     .gap(specimen_gap);
    return compose::Column {
        label(progress ? "Determinate"_str : "Indeterminate"_str, theme, TypographyRole::LabelLarge),
        rstd::move(tiles),
    }
        .gap(5);
}

auto progress_examples(const Theme &theme, Scalar width, Scalar progress, bool animate, bool wavy) -> Element {
    const auto body = width - 2 * panel_padding;
    auto determinate = progress_row(theme, body, Some(Scalar(progress)), animate, wavy);
    auto indeterminate = progress_row(theme, body, {}, animate, wavy);
    return panel(
        compose::Column {
            label(wavy ? "Wavy"_str : "Flat"_str, theme, TypographyRole::TitleMedium),
            rstd::move(determinate),
            rstd::move(indeterminate),
        }
            .gap(12),
        theme,
        width,
        panel_padding);
}

auto linear_motion_examples(const Theme &theme, Scalar width, Scalar progress, bool animate) -> Element {
    const auto body = width - 2 * panel_padding;
    const auto extent = body - 24;
    auto tween = linear_progress_indicator(
        { .progress = Some(Scalar(progress)),
          .extent = Some(Scalar(extent)),
          .animate = animate,
          .label = "Animated progress value"_Str,
          .linear_motion = { .determinate = Some(ProgressIndicatorTween { 300'000'000, MotionEasing::Standard }) } });
    auto disjoint =
        linear_progress_indicator({ .extent = Some(Scalar(extent)),
                                    .animate = animate,
                                    .label = "Disjoint indeterminate progress"_Str,
                                    .linear_motion = { .indeterminate = LinearIndeterminateMotion::Disjoint } });
    return panel(
        compose::Column {
            label("Linear motion"_str, theme, TypographyRole::TitleMedium),
            label("Animated value"_str, theme, TypographyRole::LabelLarge),
            specimen(theme, rstd::move(tween), body),
            label("Indeterminate disjoint"_str, theme, TypographyRole::LabelLarge),
            specimen(theme, rstd::move(disjoint), body),
        }
            .gap(8),
        theme,
        width,
        panel_padding);
}
}
}

export namespace showcase {
struct IndicatorsDemo {
    Scalar progress { .42 };
    bool animate { true };
    friend auto operator==(const IndicatorsDemo &, const IndicatorsDemo &) -> bool = default;
};

[[vui::compose]]
auto indicators_page(const Theme &theme, Scalar width, State<IndicatorsDemo> demo) -> Element {
    const auto [progress, animate] = compose::read(demo.value()).value();
    const auto body = width - 2 * panel_padding;
    auto track = slider_style(theme);
    track.length = body - track.thumb_size;
    auto slider = vui::material3::slider("Sample progress"_Str, progress, ValueAction { [demo](Scalar value) {
                                             demo.update([value](IndicatorsDemo next) {
                                                     next.progress = value;
                                                     return next;
                                                 })
                                                 .unwrap();
                                         } },
                                         { .style = Some(track) });
    auto pause = button(animate ? "Pause motion"_Str : "Resume motion"_Str, ClickAction { [demo] {
                            demo.update([](IndicatorsDemo next) {
                                    next.animate = !next.animate;
                                    return next;
                                })
                                .unwrap();
                        } },
                        { .variant = ButtonVariant::Outlined });
    const auto percent = rstd::format("{}%", unsigned(progress * 100 + .5));
    auto amount = center_in_row(label(percent.as_str(), theme, TypographyRole::TitleLarge));
    auto toggle = compose::Stack { rstd::move(pause) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
    auto toolbar = compose::Stack { rstd::move(amount), rstd::move(toggle) }.style(
        NodeStyleBuilder {}.width(body).height(44).hit_self(false).build());
    auto controls = panel(compose::Column { rstd::move(toolbar), rstd::move(slider) }.gap(4), theme, width, panel_padding);
    auto loading = loading_examples(theme, width, progress, animate);
    auto flat = progress_examples(theme, width, progress, animate, false);
    auto wavy = progress_examples(theme, width, progress, animate, true);
    auto title = [&](ref<str> name) {
        return label(name, theme, TypographyRole::TitleLarge);
    };
    return compose::Column {
        rstd::move(controls),
        compose::Column { title("Loading indicator"_str), rstd::move(loading), fit_examples(theme, width, progress) }.gap(
            10),
        compose::Column { title("Progress indicators"_str), rstd::move(flat), rstd::move(wavy), linear_motion_examples(theme, width, progress, animate) }
            .gap(10),
    }
        .gap(20);
}
}
