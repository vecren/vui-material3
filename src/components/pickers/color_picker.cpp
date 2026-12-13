module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.pickers.color_picker;
import :components.pickers.color_picker_icons;
import :components.pickers.color_picker_slider;
import :components.pickers.color_picker_surfaces;
import :components.pickers.color_wheel_picker;
import :components.buttons.segmented_button;
import :styles.text;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::make_rc;
using rstd::rc::Rc;

namespace vui::material3 {
namespace {
constexpr usize recent_limit { 8 };
constexpr Scalar sheet_padding = 16;

auto hex_color(Argb color) -> String { return rstd::format("#{:08X}", color); }

struct ColorSwatchPaint {
    using Node = ColorSwatchPaint;
    Color color, outline;
    bool circle;

    auto operator==(const ColorSwatchPaint &) const -> bool = default;
    auto eq(const ColorSwatchPaint &other) const noexcept -> bool { return *this == other; }
    auto ne(const ColorSwatchPaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(*this); }
    auto update(Node &value, BehaviorContext &) const -> ComposeResult<empty> {
        value = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        if (size.width <= 2 || size.height <= 2)
            return Ok(empty {});
        const Rect bounds { 0, 0, size.width, size.height };
        const auto shape = circle ? Shape::ellipse(bounds) : Shape::rounded_rect(bounds, 8);
        if (color.a < 1) {
            const Rect inset { 1, 1, size.width - 2, size.height - 2 };
            canvas.save();
            canvas.clip(circle ? Shape::ellipse(inset) : Shape::rounded_rect(inset, 7));
            color_picker_detail::draw_color_checker(canvas, bounds, 5);
            canvas.restore();
        }
        canvas.fill(shape, color);
        canvas.border(shape, 1, outline);
        return Ok(empty {});
    }
};

auto swatch(Argb value, Color outline, Scalar size, bool circle) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}.width(size).height(size).hit_test_visible(false).build())
        .behavior(ColorSwatchPaint { color_from_argb(value), outline, circle });
}

constexpr Scalar well_diameter = 28, well_ring = 3, well_gap = 2;

struct WellFace {
    using Node = WellFace;
    Color color;

    auto operator==(const WellFace &) const -> bool = default;
    auto eq(const WellFace &other) const noexcept -> bool { return *this == other; }
    auto ne(const WellFace &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(*this); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const Point center { size.width / 2, size.height / 2 };
        const auto diameter = min(well_diameter, min(size.width, size.height));
        if (diameter <= 0)
            return Ok(empty {});
        static const auto ring = color_picker_detail::make_rainbow_ring(128, .5 - well_ring / well_diameter, .5, true);
        const auto radius = diameter / 2;
        canvas.image(ring, { center.x - radius, center.y - radius, diameter, diameter }, { 0, 0, Scalar(ring.width()), Scalar(ring.height()) });
        const auto swatch_radius = max(Scalar(0), radius - well_ring - well_gap);
        if (color.a < 1 && swatch_radius > 1) {
            const auto checker = Shape::circle(center, swatch_radius - 1);
            canvas.save();
            canvas.clip(checker);
            color_picker_detail::draw_color_checker(canvas, checker.bounds, 4);
            canvas.restore();
        }
        canvas.fill(Shape::circle(center, swatch_radius), color);
        return Ok(empty {});
    }
};

auto wheel_button_face(Argb value, const Theme &theme) -> Element {
    constexpr Scalar width = 80, height = 32, trailing = height + 6, gap = 2;
    constexpr Scalar leading = width - trailing - gap, radius = 8;
    const TonalPalette palette(Hct::from_argb(value));
    const auto tone = Hct::from_argb(argb_from_color(theme.colors.surface).unwrap()).tone();
    const auto dark = tone < 50_f64;
    auto face = native(LayoutKind::Leaf).style(NodeStyleBuilder {}.width(leading).height(height).clip({ true, Shape::rounded_rect({ 0, 0, leading, height }, CornerRadii { radius, 0, 0, radius }) }).background(color_from_argb(value)).hit_test_visible(false).build());
    auto ink = color_from_argb(palette.tone(dark ? 80_f64 : 30_f64));
    auto icon = symbol(color_picker_detail::colorize, 16, ink).unwrap();
    auto tail = compose::Stack { rstd::move(icon).align_x(Alignment::Center).align_y(Alignment::Center) }.style(
        NodeStyleBuilder {}.width(trailing).height(height).clip({ true, Shape::rounded_rect({ 0, 0, trailing, height }, CornerRadii { 0, radius, radius, 0 }) }).background(color_from_argb(palette.tone(dark ? 30_f64 : 90_f64))).hit_test_visible(false).build());
    return compose::Row { rstd::move(face), rstd::move(tail) }.gap(gap);
}

enum class PickerButtonFace { Well,
                              Wheel,
                              Recent };

auto color_button(String label, Argb value, ClickAction click, const Theme &theme, source_location source,
                  PickerButtonFace shape) -> Element {
    auto style = button_style(theme, ButtonVariant::Text);
    style.content_padding = {};
    const bool wheel = shape == PickerButtonFace::Wheel;
    style.minimum_width = wheel ? 80 : well_diameter;
    style.container_height = wheel ? 32 : well_diameter;
    const auto corners = ShapeSpec::rounded(wheel ? 8 : well_diameter / 2);
    auto face = shape == PickerButtonFace::Recent ? swatch(value, theme.colors.outline_variant, well_diameter, true)
                : wheel                           ? wheel_button_face(value, theme)
                                                  : native(LayoutKind::Leaf).width(well_diameter).height(well_diameter).hit_test_visible(false).behavior(WellFace { color_from_argb(value) });
    auto entry = button({ .label = label.clone(),
                          .on_click = rstd::move(click),
                          .variant = ButtonVariant::Text,
                          .style = Some(style),
                          .shapes = Some(ButtonShapes { corners, corners }),
                          .indication = { .focus = ButtonFocusIndication::InsetRing },
                          .content = [face = rstd::move(face)] {
                              return face;
                          } });
    return rstd::move(entry).modifier(compose::Modifier {}.then(semantics({ .label = Some(rstd::move(label)),
                                                                            .value = Some(hex_color(value)) })));
}

auto caption(ref<str> value, TypographyRole role, Color color) -> Element {
    return vui::material3::text({ .value = String::make(value), .role = role, .color = Some(color) });
}

struct PickerChannel {
    ref<str> name;
    unsigned shift;
};
constexpr PickerChannel rgb_channels[] {
    { "Red"_str, 16 },
    { "Green"_str, 8 },
    { "Blue"_str, 0 },
};
constexpr PickerChannel alpha_channel { "Opacity"_str, 24 };

[[vui::compose]]
auto channel_slider(PickerChannel channel, Argb value, ColorPickerChange changed, Scalar width) -> Element {
    const bool alpha = channel.shift == alpha_channel.shift;
    const auto shift = u64(channel.shift);
    const auto mask = 0xff_u32 << shift;
    const auto current = ((value & mask) >> shift).to_primitive();
    const auto limit = alpha ? Scalar(100) : Scalar(255);
    const auto theme = current_theme();
    const auto high = value | mask;
    using color_picker_detail::ColorPickerTrack;
    const auto colors = color_picker_detail::ColorPickerSliderColors {
        value & ~mask,
        high,
        alpha ? value : high | 0xff000000_u32,
        alpha ? ColorPickerTrack::Alpha : ColorPickerTrack::Channel,
    };
    const auto amount = alpha ? current * limit / 255 : Scalar(current);
    auto formatted = alpha ? rstd::format("{:.0}%", amount) : rstd::format("{}", current);
    auto labels = compose::Stack {
        caption(channel.name, TypographyRole::LabelLarge, theme.colors.on_surface),
        caption(formatted.as_str(), TypographyRole::LabelMedium, theme.colors.on_surface_variant)
            .align_x(Alignment::End)
            .align_y(Alignment::Center),
    }
                      .width(width);
    auto control = color_picker_detail::picker_slider(String::make(channel.name), amount, ValueAction { [changed, value, mask, shift, limit](Scalar next) {
                                                          const auto byte = u32(static_cast<unsigned>(next * 255 / limit + .5));
                                                          changed((value & ~mask) | (byte << shift));
                                                      } },
                                                      { .maximum = limit, .keyboard_step = 1 },
                                                      width,
                                                      colors);
    return compose::Column { rstd::move(labels), rstd::move(control) }.gap(2);
}

enum class PickerMode { Grid,
                        Spectrum,
                        Rgb };

[[vui::compose]]
auto picker_body(Argb value, ColorPickerChange changed, ColorPickerOptions options, Rc<Vec<Argb>> recent,
                 Scalar width, source_location source) -> Element {
    auto mode = compose::state(PickerMode::Grid);
    const auto selected = compose::read(mode);
    const auto theme = current_theme();
    constexpr ref<str> labels[] { "Grid"_str, "Spectrum"_str, "RGB"_str };
    Vec<SegmentedButtonItem> modes;
    for (unsigned i {}; i < sizeof(labels) / sizeof(labels[0]); ++i)
        modes.push({ compose::Key { Serial(i) }, String::make(labels[i]), unsigned(selected) == i });
    auto switch_mode = single_choice_segmented_button_row(
        { .items = rstd::move(modes),
          .on_selected =
              [mode](compose::Key key) {
                  for (unsigned i {}; i < 3; ++i)
                      if (key == compose::Key { Serial(i) })
                          (void)mode.set(PickerMode(i));
              },
          .options = { .show_default_icon = false, .size = Some(ButtonSize::ExtraSmall) } });
    switch_mode = rstd::move(switch_mode).style(NodeStyleBuilder {}.width(width).build());

    Vec<Element> children;
    children.push(rstd::move(switch_mode));
    if (selected == PickerMode::Grid)
        children.push(color_picker_detail::picker_grid(value, changed, width, source));
    else if (selected == PickerMode::Spectrum)
        children.push(color_picker_detail::picker_spectrum(value, changed, width, source));
    else {
        Vec<Element> channels;
        for (const auto &channel : rgb_channels) {
            auto group = compose::group(compose::Key { Serial(channel.shift) });
            channels.push(channel_slider(channel, value, changed, width));
        }
        children.push(compose::Column { rstd::move(channels) }.gap(4));
    }
    if (options.supports_alpha)
        children.push(channel_slider(alpha_channel, value, changed, width));

    children.push(compose::Row {
        swatch(value, theme.colors.outline_variant, 40, false),
        compose::Column {
            caption("Selected color"_str, TypographyRole::LabelMedium, theme.colors.on_surface_variant),
            caption(hex_color(value).as_str(), TypographyRole::BodyMedium, theme.colors.on_surface),
        }
            .style(NodeStyleBuilder {}.vertical(Alignment::Center).build())
            .gap(2),
    }
                      .gap(12));

    if (!recent->is_empty()) {
        Vec<Element> swatches;
        const auto count = min(recent->len(), recent_limit);
        for (usize i {}; i < count; ++i) {
            const auto previous = (*recent)[i];
            const auto applied = options.supports_alpha ? previous : (previous & 0xffffff_u32) | (value & 0xff000000_u32);
            auto group = compose::group(compose::Key { Serial(i.to_primitive()) });
            swatches.push(color_button(rstd::format("Recent color {}", hex_color(previous).as_str()), previous, ClickAction { [changed, applied] {
                                           changed(applied);
                                       } },
                                       theme,
                                       source,
                                       PickerButtonFace::Recent));
        }
        auto entries = flow_row(rstd::move(swatches), { .column_spacing = 4, .row_spacing = 4 }, source);
        children.push(compose::Column {
            caption("Recent colors"_str, TypographyRole::LabelLarge, theme.colors.on_surface),
            rstd::move(entries),
        }
                          .gap(4));
    }
    return compose::Column { rstd::move(children) }.width(width).gap(10);
}

struct ColorWell {
    ColorPickerChange changed;
    String title;
    Argb value;
    ColorPickerOptions options;
    Option<ColorWheelPickerOptions> wheel;
    Vec<Argb> recent;

    void record() {
        Vec<Argb> next;
        next.push(Argb(value));
        for (const auto previous : recent)
            if (previous != value && next.len() < recent_limit)
                next.push(Argb(previous));
        recent = rstd::move(next);
    }
};

struct ColorPickerHost {
    compose::State<Serial> revision;
    Rc<ColorWell> well;
    Serial generation {}, current_revision {};
    BottomSheetValue value { BottomSheetValue::Hidden };

    void invalidate() { (void)revision.set(++current_revision); }

    void open(const Rc<ColorWell> &next) {
        if (value != BottomSheetValue::Hidden && well.get() == next.get())
            return;
        well = next.clone();
        ++generation;
        value = BottomSheetValue::Expanded;
        invalidate();
    }

    void set_value(Serial owner, BottomSheetValue next) {
        if (owner != generation || !well || value == next)
            return;
        if (next == BottomSheetValue::Hidden && !well->wheel)
            well.get()->record();
        value = next;
        invalidate();
    }

    void confirm(Serial owner, Argb selected) {
        if (owner != generation || !well || value == BottomSheetValue::Hidden)
            return;
        const auto changed = well->changed;
        set_value(owner, BottomSheetValue::Hidden);
        changed(selected);
    }

    void detach(const ColorWell *owner) {
        if (well.get() == owner) {
            well = {};
            value = BottomSheetValue::Hidden;
            invalidate();
        }
    }
};

struct ColorPickerEnvironment {
    Rc<ColorPickerHost> host;
    auto operator==(const ColorPickerEnvironment &other) const -> bool { return host.get() == other.host.get(); }
};

const CompositionLocal<StableValue<ColorPickerEnvironment>> local_color_picker_host {
    StableValue { ColorPickerEnvironment {} }
};

[[vui::compose]]
auto picker_button(String title, Argb value, ColorPickerChange changed, ColorPickerOptions options,
                   Option<ColorWheelPickerOptions> wheel, source_location source) -> Element {
    auto host = compose::read(local_color_picker_host).value.host.clone();
    require(bool(host), "color picker button requires color_picker_host"_str, source);
    const auto theme = current_theme();
    const auto change = remember_action(rstd::move(changed));
    auto well = remember([change, name = title.clone(), value, options, wheel] {
        return make_rc<ColorWell>(ColorWell { change, name.clone(), value, options, wheel });
    });
    on_commit([host, well, name = title.clone(), value, options, wheel](CommittedContext &) mutable -> ComposeResult<empty> {
        auto &model = *well.get();
        if (model.value != value || model.title.as_str() != name.as_str() || model.wheel != wheel ||
            model.options.max_width != options.max_width || model.options.supports_alpha != options.supports_alpha) {
            model.value = value;
            model.title = rstd::move(name);
            model.options = options;
            model.wheel = wheel;
            if (host->value != BottomSheetValue::Hidden && host->well.get() == well.get())
                host.get()->invalidate();
        }
        return Ok(empty {});
    });
    effect(EffectKeys {}, [host, well]() mutable {
        return EffectLease([host, well]() mutable {
            host.get()->detach(well.get());
        });
    });
    return color_button(rstd::move(title), value, ClickAction { [host, well]() mutable {
                            host.get()->open(well);
                        } },
                        theme,
                        source,
                        wheel ? PickerButtonFace::Wheel : PickerButtonFace::Well);
}
}

auto color_picker(ColorPickerArgs args) -> Element {
    auto [value, changed, options, recents] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    require(finite(options.max_width) && options.max_width > 0, "color picker width is invalid"_str, source);
    auto recent = make_rc<Vec<Argb>>(rstd::move(recents));
    return with_constraints(compose::Key { "color-picker"_str }, [value, changed, options, recent, source](CompositionContext &, LayoutConstraints limits) {
        const auto width = min(options.max_width, limits.max_width.unwrap_or(options.max_width));
        return width > 0 ? picker_body(value, changed, options, recent.clone(), width, source) : fragment();
    },
                            source);
}

auto color_picker_sheet(ColorPickerSheetArgs args) -> Element {
    auto [value, title, color, changed, set_value, options, recents] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    auto name = make_rc<String>(rstd::move(title));
    auto recent = make_rc<Vec<Argb>>(rstd::move(recents));
    auto body = Content { [name, recent, color, changed, set_value, options, source] [[vui::compose]] ()
                              -> Element {
        const auto theme = current_theme();
        auto done = button({ .label = "Done"_Str,
                             .on_click = [set_value] {
                                 set_value(BottomSheetValue::Hidden);
                             },
                             .variant = ButtonVariant::Text });
        auto heading = compose::Row {
            caption(name->as_str(), TypographyRole::TitleLarge, theme.colors.on_surface)
                .style(NodeStyleBuilder {}.vertical(Alignment::Center).build()),
            rstd::move(done),
        }
                           .gap(12);
        auto picker =
            color_picker({ .value = color, .on_change = changed, .options = options, .recents = recent->clone() });
        return compose::Column { rstd::move(heading), rstd::move(picker) }
            .style(NodeStyleBuilder {}.padding(sheet_padding).horizontal(Alignment::Stretch).hit_self(false).build())
            .gap(8);
    } };
    return modal_bottom_sheet({ .value = value,
                                .on_value_change = rstd::move(set_value),
                                .options = { .max_width = options.max_width + 2 * sheet_padding,
                                             .top_margin = 8,
                                             .scroll_content = true },
                                .modal = {},
                                .sheet = rstd::move(body) });
}

auto color_picker_host(ColorPickerHostArgs args) -> Element {
    auto [body] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    auto revision = compose::state(Serial(0));
    (void)compose::read(revision);
    auto host = remember([revision] {
        return make_rc<ColorPickerHost>(ColorPickerHost { revision });
    });
    Vec<Element> overlays;
    if (host->well) {
        const auto generation = host->generation;
        auto group = compose::group(compose::Key { generation });
        const auto &well = *host->well;
        if (!well.wheel) {
            overlays.push(
                color_picker_sheet({ .value = host->value,
                                     .title = well.title.clone(),
                                     .color = well.value,
                                     .on_change = well.changed,
                                     .on_value_change =
                                         [receiver = host.downgrade(), generation](BottomSheetValue value) {
                                             if (auto current = receiver.upgrade())
                                                 current->get()->set_value(generation, value);
                                         },
                                     .options = well.options,
                                     .recents = well.recent.clone() })
                    .key(compose::Key { generation }));
        } else if (host->value != BottomSheetValue::Hidden) {
            overlays.push(color_wheel_picker_dialog(
                              { .title = well.title.clone(),
                                .initial = well.value,
                                .on_confirm =
                                    [receiver = host.downgrade(), generation](Argb color) {
                                        if (auto current = receiver.upgrade())
                                            current->get()->confirm(generation, color);
                                    },
                                .on_dismiss_request =
                                    [receiver = host.downgrade(), generation] {
                                        if (auto current = receiver.upgrade())
                                            current->get()->set_value(generation, BottomSheetValue::Hidden);
                                    },
                                .options = *well.wheel })
                              .key(compose::Key { generation }));
        }
    }
    return window_popup_host(provide({ local_color_picker_host.provides(StableValue { ColorPickerEnvironment { host } }) },
                                     rstd::move(body),
                                     source),
                             rstd::move(overlays),
                             source);
}

auto color_well(ColorWellArgs args) -> Element {
    auto [title, value, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    return picker_button(rstd::move(title), value, rstd::move(changed), options, {}, source);
}

auto color_wheel_picker_button(ColorWheelPickerButtonArgs args) -> Element {
    auto [title, value, confirmed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    return picker_button(rstd::move(title), value, rstd::move(confirmed), {}, Some(options), source);
}
}
