module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.pickers.color_picker;
import :components.pickers.color_picker_surfaces;
import :components.buttons.segmented_button;
import :components.inputs.slider;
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
    auto create() const -> ComposeResult<Node> { return Ok(*this); }
    auto update(Node &value, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        if (value == *this)
            return Ok(ModifierChange::None);
        value = *this;
        return Ok(ModifierChange::Draw);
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
            canvas.fill(Shape::rectangle(bounds), color_from_argb(0xfff5f5f5_u32));
            constexpr Scalar tile = 5;
            for (Scalar y = 0; y < size.height; y += tile) {
                const auto offset = unsigned(y / tile) % 2 == 0 ? tile : 0;
                for (Scalar x = offset; x < size.width; x += 2 * tile)
                    canvas.fill(Shape::rectangle({ x, y, tile, tile }), color_from_argb(0xffb9b9b9_u32));
            }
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
        .behavior(compose::Key { "color-swatch-paint"_str }, ColorSwatchPaint { color_from_argb(value), outline, circle });
}

auto color_button(String label, Argb value, ClickAction click, const Theme &theme, source_location source) -> Element {
    auto style = button_style(theme, ButtonVariant::Outlined);
    style.content_padding = {};
    style.container_height = style.minimum_width = 40;
    auto face = compose::Stack { swatch(value, theme.colors.outline_variant, 28, true) }.style(
        NodeStyleBuilder {}.width(32).height(32).horizontal(Alignment::Center).vertical(Alignment::Center).build());
    auto entry = button(rstd::move(face), rstd::move(click), { .variant = ButtonVariant::Outlined, .style = Some(style), .indication = { .focus = ButtonFocusIndication::InsetRing } }, source);
    auto semantics = Button::default_semantics();
    semantics.label = rstd::move(label);
    semantics.value = hex_color(value);
    semantics.merge_descendants = true;
    return with_semantics(rstd::move(entry), rstd::move(semantics));
}

auto caption(ref<str> value, TypographyRole role, Color color) -> Element {
    return vui::material3::text(value, { .role = role, .color = Some(color) });
}

struct PickerChannel {
    ref<str> name;
    unsigned shift;
    Argb accent;
};
constexpr PickerChannel rgb_channels[] {
    { "Red"_str, 16, 0xffff3b30_u32 },
    { "Green"_str, 8, 0xff34c759_u32 },
    { "Blue"_str, 0, 0xff007aff_u32 },
};
constexpr PickerChannel alpha_channel { "Opacity"_str, 24, {} };

[[vui::compose]]
auto channel_slider(PickerChannel channel, Argb value, ColorPickerChange changed, Scalar width) -> Element {
    const bool alpha = channel.shift == alpha_channel.shift;
    const auto shift = u64(channel.shift);
    const auto mask = 0xff_u32 << shift;
    const auto current = ((value & mask) >> shift).to_primitive();
    const auto limit = alpha ? Scalar(100) : Scalar(255);
    const auto theme = require(current_theme());
    auto style = slider_style(theme, SliderSize::ExtraSmall);
    style.length = max(Scalar(1), width - style.thumb_size);
    style.tick_size = 0;
    style.active = color_from_argb(alpha ? value | 0xff000000_u32 : channel.accent);
    const auto amount = alpha ? current * limit / 255 : Scalar(current);
    auto formatted = alpha ? rstd::format("{:.0}%", amount) : rstd::format("{}", current);
    auto labels = compose::Stack {
        caption(channel.name, TypographyRole::LabelLarge, theme.colors.on_surface),
        caption(formatted.as_str(), TypographyRole::LabelMedium, theme.colors.on_surface_variant)
            .align_x(Alignment::End)
            .align_y(Alignment::Center),
    }
                      .width(width);
    auto control = slider(String::make(channel.name), amount, ValueAction { [changed, value, mask, shift, limit](Scalar next) {
                              const auto byte = u32(static_cast<unsigned>(next * 255 / limit + .5));
                              changed((value & ~mask) | (byte << shift));
                          } },
                          { .input = { .maximum = limit, .keyboard_step = 1 }, .style = Some(style), .label_visibility = SliderLabelVisibility::Never });
    return compose::Column { rstd::move(labels), rstd::move(control) }.gap(2);
}

enum class PickerMode { Grid,
                        Spectrum,
                        Rgb };

[[vui::compose]]
auto picker_body(Argb value, ColorPickerChange changed, ColorPickerOptions options, Rc<Vec<Argb>> recent,
                 Scalar width, source_location source) -> Element {
    auto mode = compose::state(PickerMode::Grid);
    const auto selected = compose::read(mode).value();
    const auto theme = require(current_theme(), source);
    constexpr ref<str> labels[] { "Grid"_str, "Spectrum"_str, "RGB"_str };
    Vec<SegmentedButtonItem> modes;
    for (unsigned i {}; i < sizeof(labels) / sizeof(labels[0]); ++i)
        modes.push({ compose::Key { Serial(i) }, String::make(labels[i]), unsigned(selected) == i });
    auto switch_mode = single_choice_segmented_button_row(
        rstd::move(modes),
        Action<void(compose::Key)> { [mode](compose::Key key) {
            for (unsigned i {}; i < 3; ++i)
                if (key == compose::Key { Serial(i) })
                    (void)mode.set(PickerMode(i));
        } },
        { .show_default_icon = false, .size = Some(ButtonSize::ExtraSmall) },
        source);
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
                                       source));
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
        if (next == BottomSheetValue::Hidden)
            well.get()->record();
        value = next;
        invalidate();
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
}

auto color_picker(Argb value, ColorPickerChange changed, ColorPickerOptions options, Vec<Argb> recents,
                  source_location source) -> Element {
    require(finite(options.max_width) && options.max_width > 0, "color picker width is invalid"_str, source);
    auto recent = make_rc<Vec<Argb>>(rstd::move(recents));
    return with_constraints(compose::Key { "color-picker"_str }, [value, changed, options, recent, source](CompositionContext &, LayoutConstraints limits) {
        const auto width = min(options.max_width, limits.max_width.unwrap_or(options.max_width));
        return width > 0 ? picker_body(value, changed, options, recent.clone(), width, source) : fragment();
    },
                            source);
}

auto color_picker_sheet(BottomSheetValue value, String title, Argb color, ColorPickerChange changed,
                        Action<void(BottomSheetValue)> set_value, ColorPickerOptions options,
                        Vec<Argb> recents, source_location source) -> Element {
    auto name = make_rc<String>(rstd::move(title));
    auto recent = make_rc<Vec<Argb>>(rstd::move(recents));
    auto body = Content { [name, recent, color, changed, set_value, options, source] [[vui::compose]] () -> Element {
        const auto theme = require(current_theme(), source);
        auto done = button("Done"_Str, ClickAction { [set_value] {
                               set_value(BottomSheetValue::Hidden);
                           } },
                           { .variant = ButtonVariant::Text },
                           source);
        auto heading = compose::Row {
            caption(name->as_str(), TypographyRole::TitleLarge, theme.colors.on_surface)
                .style(NodeStyleBuilder {}.vertical(Alignment::Center).build()),
            rstd::move(done),
        }
                           .gap(12);
        auto picker = color_picker(color, changed, options, recent->clone(), source);
        return compose::Column { rstd::move(heading), rstd::move(picker) }
            .style(NodeStyleBuilder {}.padding(sheet_padding).horizontal(Alignment::Stretch).hit_self(false).build())
            .gap(8);
    } };
    return modal_bottom_sheet(value, rstd::move(body), rstd::move(set_value), { .max_width = options.max_width + 2 * sheet_padding, .top_margin = 8, .scroll_content = true }, {}, source);
}

auto color_picker_host(Content body, source_location source) -> Element {
    auto revision = compose::state(Serial(0));
    (void)compose::read(revision);
    auto host = require(remember<Rc<ColorPickerHost>>([revision] {
                            return make_rc<ColorPickerHost>(ColorPickerHost { revision });
                        }).get(),
                        source)
                    ->clone();
    Vec<Element> overlays;
    if (host->well) {
        const auto generation = host->generation;
        auto group = compose::group(compose::Key { generation });
        const auto &well = *host->well;
        overlays.push(color_picker_sheet(host->value, well.title.clone(), well.value, well.changed, Action<void(BottomSheetValue)> { [receiver = host.downgrade(), generation](BottomSheetValue value) {
                                             if (auto current = receiver.upgrade())
                                                 current->get()->set_value(generation, value);
                                         } },
                                         well.options,
                                         well.recent.clone(),
                                         source)
                          .key(compose::Key { generation }));
    }
    return window_popup_host(provide({ local_color_picker_host.provides(StableValue { ColorPickerEnvironment { host } }) },
                                     rstd::move(body),
                                     source),
                             rstd::move(overlays),
                             source);
}

auto color_well(String title, Argb value, ColorPickerChange changed, ColorPickerOptions options, source_location source) -> Element {
    auto host = compose::read(local_color_picker_host).value().value.host.clone();
    require(bool(host), "color well requires color_picker_host"_str, source);
    const auto theme = require(current_theme(), source);
    const auto change = remember_action(rstd::move(changed));
    auto well = require(remember<Rc<ColorWell>>([change, name = title.clone(), value, options] {
                            return make_rc<ColorWell>(ColorWell { change, name.clone(), value, options });
                        }).get(),
                        source)
                    ->clone();
    on_commit([host, well, name = title.clone(), value, options](CommittedContext &) mutable -> ComposeResult<empty> {
        auto &model = *well.get();
        if (model.value != value || model.title.as_str() != name.as_str() ||
            model.options.max_width != options.max_width || model.options.supports_alpha != options.supports_alpha) {
            model.value = value;
            model.title = rstd::move(name);
            model.options = options;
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
                        source);
}
}
