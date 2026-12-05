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
    auto content =
        compose::Column {
            label(title, theme, TypographyRole::TitleMedium),
            rstd::move(control),
        }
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

auto sample_slider(ref<str> name, Scalar value, ValueAction changed, vui::material3::SliderOptions options) -> Element {
    return vui::material3::slider(String::make(name), value, rstd::move(changed), rstd::move(options));
}
}
}

export namespace showcase {
struct SlidersDemo {
    Scalar standard { .5 }, centered { -.5 }, discrete { .6 }, legacy { 50 }, labeled { 50 };
    SliderRange interval { .22, .66 };
    Scalar horizontal { .5 }, vertical { .5 }, volume { .5 }, filled_ticks { .5 }, indicator { 50 };
    Scalar sizes[5] { .5, .5, .5, .5, .5 };
    friend auto operator==(const SlidersDemo &, const SlidersDemo &) -> bool = default;
};

[[vui::compose]]
auto sliders_page(const Theme &theme, Scalar width, State<SlidersDemo> demo) -> Element {
    const auto snapshot = compose::read(demo.value());
    const auto &values = snapshot.value();
    auto change = [demo](Scalar SlidersDemo::*member) {
        return ValueAction { [demo, member](Scalar value) {
            demo.update([member, value](SlidersDemo next) {
                    next.*member = value;
                    return next;
                })
                .unwrap();
        } };
    };
    const auto wide = width >= 618;
    const auto cell = wide ? (width - 2 * spacing) / 3 : width;
    const auto expressive = sample_style(theme, cell);
    auto standard_slider = sample_slider("Standard slider"_str, values.standard, change(&SlidersDemo::standard), { .style = Some(SliderStyle(expressive)) });
    auto centered_slider = sample_slider("Centered slider"_str, values.centered, change(&SlidersDemo::centered), {
                                                                                                                     .input = { .minimum = -1 },
                                                                                                                     .style = Some(SliderStyle(expressive)),
                                                                                                                     .centered = true,
                                                                                                                 });
    auto range = vui::material3::range_slider("Range slider"_Str, values.interval, Action<void(SliderRange)> { [demo](SliderRange value) {
                                                  demo.update([value](SlidersDemo next) {
                                                          next.interval = value;
                                                          return next;
                                                      })
                                                      .unwrap();
                                              } },
                                              { .style = Some(SliderStyle(expressive)), .label_visibility = SliderLabelVisibility::Floating, .format_value = Some(Action<String(Scalar)> { [](Scalar value) {
                                                                                                                                                 return rstd::format("{:.0}%", value * 100);
                                                                                                                                             } }) });
    auto variants = native(wide ? LayoutKind::Row : LayoutKind::Column,
                           elements({
                               slider_sample(theme, "Standard"_str, cell, rstd::move(standard_slider)),
                               slider_sample(theme, "Centered"_str, cell, rstd::move(centered_slider)),
                               slider_sample(theme, "Range"_str, cell, rstd::move(range)),
                           }))
                        .gap(spacing);
    auto stepped = sample_slider("Discrete slider"_str, values.discrete, change(&SlidersDemo::discrete), {
                                                                                                             .input = { .step = .2 },
                                                                                                             .style = Some(sample_style(theme, width)),
                                                                                                         });

    const bool paired = width >= 500;
    const auto legacy_width = paired ? (width - spacing) / 2 : width;
    auto oriented = sized_style(theme, legacy_width, SliderSize::Medium);
    auto across = sample_slider("Horizontal slider"_str, values.horizontal, change(&SlidersDemo::horizontal), { .style = Some(SliderStyle(oriented)) });
    oriented.length = 176;
    auto upright = sample_slider("Vertical slider"_str, values.vertical, change(&SlidersDemo::vertical), {
                                                                                                             .input = { .axis = SliderAxis::Vertical, .reversed = true },
                                                                                                             .style = Some(oriented),
                                                                                                         });
    auto orientations = panel(
        compose::Column {
            label("Horizontal"_str, theme, TypographyRole::TitleMedium),
            rstd::move(across),
            label("Vertical"_str, theme, TypographyRole::TitleMedium),
            compose::Stack { rstd::move(upright) }.style(
                NodeStyleBuilder {}.horizontal(Alignment::Center).hit_self(false).build()),
        }
            .gap(spacing),
        theme,
        legacy_width,
        inset);

    struct SizeSample {
        SliderSize size;
        ref<str> label, accessible_name;
    };
    constexpr SizeSample size_samples[] {
        { SliderSize::ExtraSmall, "Extra small"_str, "Extra small slider"_str },
        { SliderSize::Small, "Small"_str, "Small slider"_str },
        { SliderSize::Medium, "Medium"_str, "Medium slider"_str },
        { SliderSize::Large, "Large"_str, "Large slider"_str },
        { SliderSize::ExtraLarge, "Extra large"_str, "Extra large slider"_str },
    };
    Vec<Element> size_controls;
    for (unsigned i {}; i < sizeof(size_samples) / sizeof(size_samples[0]); ++i) {
        const auto &sample = size_samples[i];
        auto changed = ValueAction { [demo, i](Scalar value) {
            demo.update([i, value](SlidersDemo next) {
                    next.sizes[i] = value;
                    return next;
                })
                .unwrap();
        } };
        auto control = sample_slider(sample.accessible_name, values.sizes[i], rstd::move(changed), { .style = Some(sized_style(theme, legacy_width, sample.size)) });
        size_controls.push(
            compose::Column { label(sample.label, theme, TypographyRole::LabelLarge), rstd::move(control) }.gap(4));
    }
    auto size_panel = panel(compose::Column { rstd::move(size_controls) }.gap(8), theme, legacy_width, inset);
    auto geometry = native(paired ? LayoutKind::Row : LayoutKind::Column,
                           elements({ rstd::move(orientations), rstd::move(size_panel) }))
                        .gap(spacing);

    auto icon_style = sized_style(theme, cell, SliderSize::Medium);
    icon_style.stop_size = 0;
    auto with_icon = sample_slider(
        "Volume slider"_str,
        values.volume,
        change(&SlidersDemo::volume),
        {
            .style = Some(icon_style),
            .slots = { .active_start_icon = Some(SliderTrackIcon { symbols::volume_up(), theme.colors.on_primary, 20 }) },
        });
    auto ticks_style = sample_style(theme, cell);
    ticks_style.inactive_ticks = false;
    ticks_style.stop_size = 0;
    auto with_ticks = sample_slider("Active tick slider"_str, values.filled_ticks, change(&SlidersDemo::filled_ticks), {
                                                                                                                           .input = { .step = .1 },
                                                                                                                           .style = Some(ticks_style),
                                                                                                                       });
    auto indicator_style = sample_style(theme, cell);
    indicator_style.stop_size = 0;
    indicator_style.tick_size = 0;
    auto with_indicator =
        sample_slider("Expressive slider with value indicator"_str, values.indicator, change(&SlidersDemo::indicator), {
                                                                                                                           .input = { .maximum = 100, .step = 1 },
                                                                                                                           .style = Some(indicator_style),
                                                                                                                           .label_visibility = SliderLabelVisibility::Always,
                                                                                                                       });
    auto details = native(wide ? LayoutKind::Row : LayoutKind::Column,
                          elements({
                              slider_sample(theme, "Track icon"_str, cell, rstd::move(with_icon), wide ? 52 : 8),
                              slider_sample(theme, "Active ticks"_str, cell, rstd::move(with_ticks), wide ? 52 : 8),
                              slider_sample(theme, "Value indicator"_str, cell, rstd::move(with_indicator), 52),
                          }))
                       .gap(spacing);

    const auto legacy_style = sample_style(theme, legacy_width, SliderVariant::Legacy);
    auto round_slider = sample_slider("Legacy slider"_str, values.legacy, change(&SlidersDemo::legacy), {
                                                                                                            .input = { .maximum = 100, .keyboard_step = 1 },
                                                                                                            .style = Some(SliderStyle(legacy_style)),
                                                                                                            .variant = SliderVariant::Legacy,
                                                                                                        });
    auto value_slider =
        sample_slider("Legacy slider with visible value"_str, values.labeled, change(&SlidersDemo::labeled), {
                                                                                                                 .input = { .maximum = 100, .step = 10 },
                                                                                                                 .style = Some(SliderStyle(legacy_style)),
                                                                                                                 .variant = SliderVariant::Legacy,
                                                                                                                 .label_visibility = SliderLabelVisibility::Always,
                                                                                                             });
    auto round = native(paired ? LayoutKind::Row : LayoutKind::Column,
                        elements({
                            slider_sample(theme, "Continuous"_str, legacy_width, rstd::move(round_slider), 28),
                            slider_sample(theme, "Value label"_str, legacy_width, rstd::move(value_slider), 28),
                        }))
                     .gap(spacing);
    return compose::Column {
        compose::Column {
            label("Expressive"_str, theme, TypographyRole::TitleLarge),
            rstd::move(variants),
            slider_sample(theme, "Discrete"_str, width, rstd::move(stepped)),
        }
            .gap(spacing),
        compose::Column { label("Orientation and sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(geometry) }
            .gap(spacing),
        compose::Column { label("Track and value"_str, theme, TypographyRole::TitleLarge), rstd::move(details) }.gap(
            spacing),
        compose::Column { label("Legacy"_str, theme, TypographyRole::TitleLarge), rstd::move(round) }.gap(spacing),
    }
        .gap(20);
}
}
