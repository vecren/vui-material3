module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.inputs.sliders_page;
import :icons;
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

auto slider_sample(const Theme &theme, ref<str> title, Scalar width, Element control, Scalar gap = 8) -> Element {
    auto content = column({
                              label(title, theme, TypographyRole::TitleMedium),
                              rstd::move(control),
                          })
                       .gap(gap);
    return panel(rstd::move(content), theme, width, inset);
}

auto sample_style(const Theme &theme, Scalar width, SliderVariant variant = SliderVariant::Expressive) -> SliderStyle {
    auto style = slider_style(theme, variant);
    style.length = width - 2 * inset - style.thumb_size;
    return style;
}

auto sized_style(const Theme &theme, Scalar width, SliderSize size) -> SliderStyle {
    auto style = slider_style(theme, size);
    style.length = width - 2 * inset - style.thumb_size;
    return style;
}

auto sample_slider(ref<str> name, Scalar &value, ClickAction invalidate, vui::material3::SliderOptions options)
    -> ComposeResult<Element> {
    return vui::material3::slider(String::make(name), value, ValueAction{[&value, invalidate](Scalar next) {
                                      value = next;
                                      invalidate();
                                  }},
                                  rstd::move(options));
}
}
}

export namespace showcase {
struct SlidersDemo {
    Scalar standard{.5}, centered{-.5}, discrete{.6}, legacy{50}, labeled{50};
    SliderRange interval{.22, .66};
    Scalar horizontal{.5}, vertical{.5}, volume{.5}, filled_ticks{.5}, indicator{50};
    Scalar sizes[5]{.5, .5, .5, .5, .5};

    auto screen(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        const auto wide = width >= 618;
        const auto cell = wide ? (width - 2 * spacing) / 3 : width;
        const auto expressive = sample_style(theme, cell);
        auto standard_slider = rstd_try(
            sample_slider("Standard slider"_str, standard, invalidate, {.style = Some(SliderStyle(expressive))}));
        auto centered_slider = rstd_try(sample_slider("Centered slider"_str, centered, invalidate,
                                                      {
                                                          .input = {.minimum = -1},
                                                          .style = Some(SliderStyle(expressive)),
                                                          .centered = true,
                                                      }));
        auto range = rstd_try(vui::material3::range_slider(
            "Range slider"_Str, interval, Action<void(SliderRange)>{[this, invalidate](SliderRange next) {
                interval = next;
                invalidate();
            }},
            {.style = Some(SliderStyle(expressive))}));
        auto variants = native(wide ? LayoutKind::Row : LayoutKind::Column,
                               elements({
                                   slider_sample(theme, "Standard"_str, cell, rstd::move(standard_slider)),
                                   slider_sample(theme, "Centered"_str, cell, rstd::move(centered_slider)),
                                   slider_sample(theme, "Range"_str, cell, rstd::move(range)),
                               }))
                            .gap(spacing);
        auto stepped = rstd_try(sample_slider("Discrete slider"_str, discrete, invalidate,
                                              {
                                                  .input = {.step = .2},
                                                  .style = Some(sample_style(theme, width)),
                                              }));

        const bool paired = width >= 500;
        const auto legacy_width = paired ? (width - spacing) / 2 : width;
        auto oriented = sized_style(theme, legacy_width, SliderSize::Medium);
        auto across = rstd_try(
            sample_slider("Horizontal slider"_str, horizontal, invalidate, {.style = Some(SliderStyle(oriented))}));
        oriented.length = 176;
        auto upright = rstd_try(sample_slider("Vertical slider"_str, vertical, invalidate,
                                              {
                                                  .input = {.axis = SliderAxis::Vertical, .reversed = true},
                                                  .style = Some(oriented),
                                              }));
        auto orientations =
            panel(column({
                             label("Horizontal"_str, theme, TypographyRole::TitleMedium),
                             rstd::move(across),
                             label("Vertical"_str, theme, TypographyRole::TitleMedium),
                             stack({rstd::move(upright)})
                                 .style(NodeStyleBuilder{}.horizontal(Alignment::Center).hit_self(false).build()),
                         })
                      .gap(spacing),
                  theme, legacy_width, inset);

        struct SizeSample {
            SliderSize size;
            ref<str> label, accessible_name;
        };
        constexpr SizeSample size_samples[]{
            {SliderSize::ExtraSmall, "Extra small"_str, "Extra small slider"_str},
            {SliderSize::Small, "Small"_str, "Small slider"_str},
            {SliderSize::Medium, "Medium"_str, "Medium slider"_str},
            {SliderSize::Large, "Large"_str, "Large slider"_str},
            {SliderSize::ExtraLarge, "Extra large"_str, "Extra large slider"_str},
        };
        Vec<Element> size_controls;
        for (unsigned i{}; i < sizeof(size_samples) / sizeof(size_samples[0]); ++i) {
            const auto &sample = size_samples[i];
            auto control = rstd_try(sample_slider(sample.accessible_name, sizes[i], invalidate,
                                                  {
                                                      .style = Some(sized_style(theme, legacy_width, sample.size)),
                                                  }));
            size_controls.push(
                column({label(sample.label, theme, TypographyRole::LabelLarge), rstd::move(control)}).gap(4));
        }
        auto size_panel = panel(column(rstd::move(size_controls)).gap(8), theme, legacy_width, inset);
        auto geometry = native(paired ? LayoutKind::Row : LayoutKind::Column,
                               elements({rstd::move(orientations), rstd::move(size_panel)}))
                            .gap(spacing);

        auto icon_style = sized_style(theme, cell, SliderSize::Medium);
        icon_style.stop_size = 0;
        auto with_icon = rstd_try(sample_slider("Volume slider"_str, volume, invalidate,
                                                {
                                                    .style = Some(icon_style),
                                                    .slots = {.active_start_icon = Some(SliderTrackIcon{
                                                                  symbols::volume_up(), theme.colors.on_primary, 20})},
                                                }));
        auto ticks_style = sample_style(theme, cell);
        ticks_style.inactive_ticks = false;
        ticks_style.stop_size = 0;
        auto with_ticks = rstd_try(sample_slider("Active tick slider"_str, filled_ticks, invalidate,
                                                 {
                                                     .input = {.step = .1},
                                                     .style = Some(ticks_style),
                                                 }));
        auto indicator_style = sample_style(theme, cell);
        indicator_style.stop_size = 0;
        indicator_style.tick_size = 0;
        auto with_indicator =
            rstd_try(sample_slider("Expressive slider with value indicator"_str, indicator, invalidate,
                                   {
                                       .input = {.maximum = 100, .step = 1},
                                       .style = Some(indicator_style),
                                       .label_visibility = SliderLabelVisibility::Always,
                                   }));
        auto details = native(wide ? LayoutKind::Row : LayoutKind::Column,
                              elements({
                                  slider_sample(theme, "Track icon"_str, cell, rstd::move(with_icon), wide ? 52 : 8),
                                  slider_sample(theme, "Active ticks"_str, cell, rstd::move(with_ticks), wide ? 52 : 8),
                                  slider_sample(theme, "Value indicator"_str, cell, rstd::move(with_indicator), 52),
                              }))
                           .gap(spacing);

        const auto legacy_style = sample_style(theme, legacy_width, SliderVariant::Legacy);
        auto round_slider = rstd_try(sample_slider("Legacy slider"_str, legacy, invalidate,
                                                   {
                                                       .input = {.maximum = 100, .keyboard_step = 1},
                                                       .style = Some(SliderStyle(legacy_style)),
                                                       .variant = SliderVariant::Legacy,
                                                   }));
        auto value_slider = rstd_try(sample_slider("Legacy slider with visible value"_str, labeled, invalidate,
                                                   {
                                                       .input = {.maximum = 100, .step = 10},
                                                       .style = Some(SliderStyle(legacy_style)),
                                                       .variant = SliderVariant::Legacy,
                                                       .label_visibility = SliderLabelVisibility::Always,
                                                   }));
        auto round = native(paired ? LayoutKind::Row : LayoutKind::Column,
                            elements({
                                slider_sample(theme, "Continuous"_str, legacy_width, rstd::move(round_slider), 28),
                                slider_sample(theme, "Value label"_str, legacy_width, rstd::move(value_slider), 28),
                            }))
                         .gap(spacing);
        return Ok(
            column({
                       column({
                                  label("Expressive"_str, theme, TypographyRole::TitleLarge),
                                  rstd::move(variants),
                                  slider_sample(theme, "Discrete"_str, width, rstd::move(stepped)),
                              })
                           .gap(spacing),
                       column({label("Orientation and sizes"_str, theme, TypographyRole::TitleLarge),
                               rstd::move(geometry)})
                           .gap(spacing),
                       column({label("Track and value"_str, theme, TypographyRole::TitleLarge), rstd::move(details)})
                           .gap(spacing),
                       column({label("Legacy"_str, theme, TypographyRole::TitleLarge), rstd::move(round)}).gap(spacing),
                   })
                .gap(20));
    }
};
}
