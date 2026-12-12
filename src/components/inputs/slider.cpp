module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.slider;
import :components.inputs.slider_presentation;
import :icons.vector_icons;
import vui.material3.tokens.slider;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
enum class TrackMode { Standard,
                       Centered,
                       Range };

auto apply_opacity(Color color, float alpha) -> Color { return color.modulate({ alpha, alpha, alpha, alpha }); }

auto disabled_style(SliderStyle style, const Theme &theme, bool enabled,
                    SliderVariant variant = SliderVariant::Expressive) -> SliderStyle {
    using namespace tokens::SliderTokens;
    if (enabled)
        return style;
    const auto &colors = theme.colors;
    style.active = apply_opacity(colors.get(DisabledActiveTrackColor), DisabledActiveTrackOpacity);
    style.inactive = apply_opacity(colors.get(DisabledInactiveTrackColor), DisabledInactiveTrackOpacity);
    style.thumb = apply_opacity(colors.get(DisabledHandleColor), DisabledHandleOpacity);
    style.thumb_outline = apply_opacity(style.thumb_outline, DisabledHandleOpacity);
    style.active_stop = colors.get(DisabledActiveStopIndicatorContainerColor);
    style.inactive_stop =
        apply_opacity(colors.get(DisabledInactiveStopIndicatorContainerColor), DisabledInactiveTrackOpacity);
    style.pressed_thumb_size = None();
    if (variant == SliderVariant::Legacy) {
        style.active_stop = style.inactive;
        style.inactive_stop = style.active;
    }
    return style;
}

auto thumb_cross_axis(const SliderStyle &style) -> Scalar {
    return style.thumb_height ? *style.thumb_height : style.thumb_size;
}

auto drawn_thumb_size(const SliderStyle &style, Scalar available, bool engaged) -> Scalar {
    return engaged && style.pressed_thumb_size ? min(available, *style.pressed_thumb_size) : available;
}

auto valid_style(const SliderStyle &style) -> bool {
    const auto cross = thumb_cross_axis(style);
    const auto pressed = style.pressed_thumb_size ? *style.pressed_thumb_size : style.thumb_size;
    for (const auto length : { style.length, style.thickness, style.thumb_size, cross, pressed, style.gap, style.inner_corner, style.stop_size, style.stop_inset, style.tick_size, style.minimum_interactive_size, style.thumb_outline_width }) {
        if (!finite(length) || length < 0)
            return false;
    }
    const auto bounds = Rect { 0, 0, style.length, style.thickness };
    return style.active.valid() && style.inactive.valid() && style.thumb.valid() && style.focus.valid() && style.thumb_outline.valid() &&
           style.active_stop.valid() && style.inactive_stop.valid() && style.active_shape.resolve(bounds).valid() &&
           style.inactive_shape.resolve(bounds).valid() &&
           style.thumb_shape.resolve({ 0, 0, style.thumb_size, cross }).valid();
}

struct SliderVisualState {
    SliderRange ratios { 0, 0 };
    Option<RangeSliderThumb> dragging, focused;
    UiId start, end;

    auto engaged(RangeSliderThumb thumb) const -> bool {
        return dragging == Some(RangeSliderThumb(thumb)) || focused == Some(RangeSliderThumb(thumb));
    }
};

auto visual_state(const NodeRef &reference, UiSession *session, bool range) -> SliderVisualState {
    if (!session)
        return {};
    auto id = reference.id();
    if (id.is_err())
        return {};
    auto &document = session->document();
    if (range) {
        auto value = RangeSlider::status(document, *id);
        if (value.is_err())
            return {};
        const auto parts = RangeSlider::parts(document, *id).unwrap_or(RangeSliderParts {});
        return { value->ratios, value->dragging, value->focused, parts.start, parts.end };
    }
    auto value = Slider::status(document, *id);
    if (value.is_err())
        return {};
    const auto parts = Slider::parts(document, *id).unwrap_or(SliderParts {});
    const auto focused = session->input().focused() == Some(UiId(*id));
    return { { 0, value->ratio },
             value->dragging ? Some(RangeSliderThumb::End) : None<RangeSliderThumb>(),
             focused ? Some(RangeSliderThumb::End) : None<RangeSliderThumb>(),
             {},
             parts.handle };
}

auto thumb_extent(UiSession *session, UiId id, bool vertical, Scalar fallback) -> Scalar {
    if (session && id.valid()) {
        const auto bounds = session->document().layout_slot(id);
        if (bounds.is_ok() && bounds->is_some()) {
            const auto &slot = **bounds;
            return vertical ? slot.height : slot.width;
        }
    }
    return fallback;
}

struct Span {
    Scalar begin {}, end {};

    auto contains(Scalar position, Scalar radius) const -> bool {
        return position - radius >= begin && position + radius <= end;
    }
};

struct TrackDrawing {
    Canvas &canvas;
    const SliderStyle &style;
    Scalar length, thickness;
    bool vertical, reversed;

    auto segment_shape(Span span, bool active, bool rounded_start, bool rounded_end) const -> Shape {
        const auto extent = span.end - span.begin;
        const auto offset = reversed ? length - span.end : span.begin;
        const auto bounds = vertical ? Rect { 0, offset, thickness, extent } : Rect { offset, 0, extent, thickness };
        const auto &spec = active ? style.active_shape : style.inactive_shape;
        auto outline = spec.resolve(bounds, !vertical && reversed);
        if (outline.kind == ShapeKind::RoundedRectangle) {
            const auto inner = min(style.inner_corner, min(extent, thickness) / 2);
            const auto inside_first = !(reversed ? rounded_end : rounded_start);
            const auto inside_last = !(reversed ? rounded_start : rounded_end);
            if (inside_first) {
                outline.radii.top_left = inner;
                if (vertical)
                    outline.radii.top_right = inner;
                else
                    outline.radii.bottom_left = inner;
            }
            if (inside_last) {
                outline.radii.bottom_right = inner;
                if (vertical)
                    outline.radii.bottom_left = inner;
                else
                    outline.radii.top_right = inner;
            }
        }
        return outline;
    }

    void segment(Span span, bool active, bool rounded_start, bool rounded_end) const {
        if (span.end > span.begin && thickness > 0)
            canvas.fill(segment_shape(span, active, rounded_start, rounded_end),
                        active ? style.active : style.inactive);
    }

    void dot(Scalar position, Scalar radius, Color color) const {
        const auto offset = reversed ? length - position : position;
        canvas.fill(Shape::circle(vertical ? Point { thickness / 2, offset } : Point { offset, thickness / 2 }, radius),
                    color);
    }

    auto leading_icon(Span span, const SliderTrackIcon &icon, bool rounded_start) const -> Result<empty, UiError> {
        if (icon.size > thickness || span.end - span.begin < icon.size + 2 * icon.padding)
            return Ok(empty {});
        const auto main = reversed ? length - span.begin - icon.padding - icon.size : span.begin + icon.padding;
        const auto cross = (thickness - icon.size) / 2;
        const auto origin = vertical ? Point { cross, main } : Point { main, cross };
        canvas.save();
        canvas.clip(segment_shape(span, true, rounded_start, false));
        auto result = draw_symbol(canvas, icon.icon, origin, icon.size, icon.color);
        canvas.restore();
        return result;
    }
};

struct TrackPaint {
    using Node = TrackPaint;
    NodeRef slider;
    SliderStyle style;
    vui::SliderOptions input;
    TrackMode mode;
    bool custom_start {}, custom_end {};
    Option<SliderTrackIcon> active_start_icon;
    UiSession *session {};

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        auto *session = state.session;
        state = *this;
        state.session = session;
        return Ok(empty {});
    }
    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        session = &context.session();
        return Ok(EffectLease {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const bool vertical = input.axis == SliderAxis::Vertical;
        const auto length = vertical ? size.height : size.width;
        const auto thickness = vertical ? size.width : size.height;
        if (length <= 0 || thickness <= 0)
            return Ok(empty {});

        const auto values = visual_state(slider, session, mode == TrackMode::Range);
        auto clearance = [&](RangeSliderThumb thumb, UiId id, bool custom) {
            if (style.gap <= 0)
                return Scalar(0);
            const auto extent = thumb_extent(session, id, vertical, style.thumb_size);
            return drawn_thumb_size(style, extent, !custom && values.engaged(thumb)) / 2 + style.gap;
        };
        const auto from = values.ratios.start * length, to = values.ratios.end * length;
        const auto from_gap =
            mode == TrackMode::Range ? clearance(RangeSliderThumb::Start, values.start, custom_start) : 0;
        const auto to_gap = clearance(RangeSliderThumb::End, values.end, custom_end);
        Span left { 0, from - from_gap }, right { to + to_gap, length }, active { from + from_gap, to - to_gap };
        if (mode == TrackMode::Centered) {
            const auto center = length / 2;
            left.end = min(center, to) - (to > center ? style.gap : to_gap);
            right.begin = max(center, to) + (to < center ? style.gap : to_gap);
            active = { to < center ? to + to_gap : center, to > center ? to - to_gap : center };
        }
        const TrackDrawing drawing { canvas, style, length, thickness, vertical, input.reversed };
        drawing.segment(left, false, true, false);
        drawing.segment(right, false, false, true);
        drawing.segment(active, true, mode == TrackMode::Standard, false);

        const auto stop_radius = min(style.stop_size, thickness) / 2;
        const auto stop_inset = min(length / 2, max(style.stop_inset, stop_radius));
        if (stop_radius > 0) {
            if (left.contains(stop_inset, stop_radius))
                drawing.dot(stop_inset, stop_radius, style.inactive_stop);
            if (right.contains(length - stop_inset, stop_radius))
                drawing.dot(length - stop_inset, stop_radius, style.inactive_stop);
        }

        const auto tick_radius = min(style.tick_size, thickness) / 2;
        if (tick_radius > 0 && input.step > 0 && input.valid()) {
            const auto first_tick = max(tick_radius, style.stop_inset);
            const bool draw_first =
                !style.inactive_ticks && mode == TrackMode::Standard && active.contains(first_tick, tick_radius);
            if (draw_first)
                drawing.dot(first_tick, tick_radius, style.active_stop);
            const auto ratio = input.step / (input.maximum - input.minimum);
            const auto min_ratio = max(4 * tick_radius / length, 1. / 512);
            const auto tick_step = f64(max(1., min_ratio / ratio)).ceil().to_primitive() * ratio;
            if (finite(tick_step) && tick_step > 0) {
                for (unsigned tick = 1; tick <= 512; ++tick) {
                    const auto position = tick * tick_step * length;
                    if (position >= length)
                        break;
                    if (draw_first && position - first_tick < 2 * tick_radius)
                        continue;
                    if (stop_radius > 0 &&
                        ((left.contains(stop_inset, stop_radius) &&
                          f64(position - stop_inset).abs().to_primitive() < tick_radius + stop_radius) ||
                         (right.contains(length - stop_inset, stop_radius) &&
                          f64(position - (length - stop_inset)).abs().to_primitive() < tick_radius + stop_radius)))
                        continue;
                    if (active.contains(position, tick_radius))
                        drawing.dot(position, tick_radius, style.active_stop);
                    else if (style.inactive_ticks &&
                             (left.contains(position, tick_radius) || right.contains(position, tick_radius)))
                        drawing.dot(position, tick_radius, style.inactive_stop);
                }
            }
        }
        if (active_start_icon)
            rstd_try(drawing.leading_icon(active, *active_start_icon, mode == TrackMode::Standard));
        return Ok(empty {});
    }
};

struct ThumbPaint {
    using Node = ThumbPaint;
    NodeRef slider;
    SliderStyle style;
    SliderVariant variant;
    bool vertical, range, enabled;
    RangeSliderThumb thumb;
    UiSession *session {};

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        auto *session = state.session;
        state = *this;
        state.session = session;
        return Ok(empty {});
    }
    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        session = &context.session();
        return Ok(EffectLease {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const auto state = visual_state(slider, session, range);
        const auto along = vertical ? size.height : size.width;
        const auto width = drawn_thumb_size(style, along, enabled && state.engaged(thumb));
        const auto offset = (along - width) / 2;
        const auto bounds = vertical ? Rect { 0, offset, size.width, width } : Rect { offset, 0, width, size.height };
        const auto outline = style.thumb_shape.resolve(bounds);
        if (enabled && variant == SliderVariant::Legacy)
            canvas.shadow(outline, { .color = { 0, 0, 0, .24f }, .offset = { 0, 2 }, .sigma = 1.5 });
        if (style.thumb_outline_width > 0 && style.thumb_outline.a > 0) {
            canvas.fill(outline, style.thumb_outline);
            canvas.fill(outline.inset(style.thumb_outline_width), style.thumb);
        } else {
            canvas.fill(outline, style.thumb);
        }
        if (variant == SliderVariant::Expressive && enabled && style.focus.a > 0 &&
            state.focused == Some(RangeSliderThumb(thumb)))
            canvas.border(Shape::capsule({ bounds.x - 2, bounds.y - 2, bounds.width + 4, bounds.height + 4 }), 1, style.focus);
        return Ok(empty {});
    }
};

auto track_element(TrackPaint track) -> Element {
    const auto &style = track.style;
    const bool vertical = track.input.axis == SliderAxis::Vertical;
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}
                   .width(vertical ? style.thickness : style.length)
                   .height(vertical ? style.length : style.thickness)
                   .build())
        .behavior(rstd::move(track));
}

auto thumb_element(ThumbPaint thumb) -> Element {
    const auto &style = thumb.style;
    const auto cross = thumb_cross_axis(style);
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}
                   .width(thumb.vertical ? cross : style.thumb_size)
                   .height(thumb.vertical ? style.thumb_size : cross)
                   .build())
        .behavior(rstd::move(thumb));
}

template <class Scope>
auto slider_part(const ContentFor<const Scope &> &slot, const Scope &scope) -> Element {
    return compose::Stack { slot.compose(compose::Key { "content"_str }, scope) }.style(
        NodeStyleBuilder {}.hit_self(false).build());
}
}

auto slider_style(const Theme &theme, SliderVariant variant) -> SliderStyle {
    const auto &colors = theme.colors;
    using namespace tokens::SliderTokens;
    SliderStyle style { .active = colors.get(ActiveTrackColor),
                        .inactive = colors.get(InactiveTrackColor),
                        .thumb = colors.get(HandleColor),
                        .active_shape = theme.shapes.get(ActiveTrackShape),
                        .inactive_shape = theme.shapes.get(InactiveTrackShape),
                        .thumb_shape = theme.shapes.get(HandleShape) };
    if (variant == SliderVariant::Legacy) {
        style.inactive = colors.surface_container_highest;
        style.thickness = 4;
        style.active_stop = style.inactive;
        style.inactive_stop = style.active;
        style.tick_size = 2;
        return style;
    }
    style.thickness = InactiveTrackHeight;
    style.thumb_size = HandleWidth;
    style.thumb_height = Some(Scalar(HandleHeight));
    style.pressed_thumb_size = Some(Scalar(PressedHandleWidth));
    style.gap = ActiveHandleLeadingSpace;
    style.inner_corner = 2;
    style.stop_size = StopIndicatorSize;
    style.stop_inset = StopIndicatorTrailingSpace + StopIndicatorSize / 2;
    style.tick_size = StopIndicatorSize;
    style.active_stop = colors.get(ActiveStopIndicatorContainerColor);
    style.inactive_stop = colors.get(InactiveStopIndicatorContainerColor);
    return style;
}

auto slider_style(const Theme &theme, SliderSize size) -> SliderStyle {
    struct Dimensions {
        Scalar track, thumb, radius;
    };
    constexpr Dimensions sizes[] { { 16, 44, 8 }, { 24, 44, 8 }, { 40, 44, 12 }, { 56, 68, 16 }, { 96, 108, 28 } };
    auto style = slider_style(theme);
    const auto index = unsigned(size);
    if (index >= sizeof(sizes) / sizeof(sizes[0]))
        return style;
    const auto [track, thumb, radius] = sizes[index];
    style.thickness = track;
    style.thumb_height = Some(Scalar(thumb));
    style.active_shape = style.inactive_shape = ShapeSpec::rounded(radius);
    return style;
}

auto slider(SliderArgs options) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto value = options.value;
    const auto theme = current_theme();
    const auto style = disabled_style(options.style.unwrap_or(slider_style(theme, options.variant)), theme,
                                      options.enabled, options.variant);
    if (!valid_style(style))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto &icon = options.active_start_icon;
    if (icon &&
        (!finite(icon->size) || !finite(icon->padding) || icon->size <= 0 || icon->padding < 0 || !icon->color.valid()))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto reference = options.reference.unwrap_or(NodeRef {});
    const bool vertical = options.input.axis == SliderAxis::Vertical;
    const auto mode = options.centered ? TrackMode::Centered : TrackMode::Standard;
    auto track =
        options.track
            ? slider_part(
                  *options.track,
                  { style, options.input, { options.input.minimum, value }, false, options.centered, options.enabled })
            : track_element(
                  { reference, style, options.input, mode, false, options.thumb.is_some(), rstd::move(icon) });
    auto thumb = options.thumb ? slider_part(*options.thumb, { style, options.input, value, options.enabled })
                               : thumb_element({ reference, style, options.variant, vertical, false, options.enabled,
                                                 RangeSliderThumb::End });
    auto control = compose::slider(rstd::move(track), rstd::move(thumb), value, rstd::move(options.on_change),
                                   options.input, options.label, rstd::move(options.interaction), source)
                       .style(NodeStyleBuilder {}
                                  .min_height(vertical ? 0 : style.minimum_interactive_size)
                                  .min_width(vertical ? style.minimum_interactive_size : 0)
                                  .enabled(options.enabled)
                                  .build())
                       .reference(NodeRef(reference));
    if (options.variant == SliderVariant::Legacy || options.label_visibility == SliderLabelVisibility::Automatic ||
        options.label_visibility == SliderLabelVisibility::Always ||
        options.label_visibility == SliderLabelVisibility::Floating)
        return slider_presentation(rstd::move(control), theme, options, style);
    return control;
}

auto range_slider(RangeSliderArgs options) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto values = options.values;
    const auto theme = current_theme();
    const auto style = disabled_style(options.style.unwrap_or(slider_style(theme)), theme, options.enabled);
    if (!valid_style(style))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto reference = options.reference.unwrap_or(NodeRef {});
    const bool vertical = options.input.axis == SliderAxis::Vertical;
    auto track = options.track
                     ? slider_part(*options.track, { style, options.input, values, true, false, options.enabled })
                     : track_element({ reference, style, options.input, TrackMode::Range, options.start_thumb.is_some(),
                                       options.end_thumb.is_some() });
    auto start = options.start_thumb
                     ? slider_part(*options.start_thumb, { style, options.input, values.start, options.enabled })
                     : thumb_element({ reference, style, SliderVariant::Expressive, vertical, true, options.enabled,
                                       RangeSliderThumb::Start });
    auto end = options.end_thumb
                   ? slider_part(*options.end_thumb, { style, options.input, values.end, options.enabled })
                   : thumb_element({ reference, style, SliderVariant::Expressive, vertical, true, options.enabled,
                                     RangeSliderThumb::End });
    auto control = compose::range_slider(rstd::move(track), rstd::move(start), rstd::move(end), values,
                                         rstd::move(options.on_change), options.input, options.label,
                                         rstd::move(options.interaction), source)
                       .style(NodeStyleBuilder {}
                                  .min_height(vertical ? 0 : style.minimum_interactive_size)
                                  .min_width(vertical ? style.minimum_interactive_size : 0)
                                  .enabled(options.enabled)
                                  .build())
                       .reference(rstd::move(reference));
    if (options.label_visibility == SliderLabelVisibility::Automatic ||
        options.label_visibility == SliderLabelVisibility::Always ||
        options.label_visibility == SliderLabelVisibility::Floating)
        return range_slider_presentation(rstd::move(control), theme, options, style);
    return control;
}
}
