module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.button_surface;
import :components.buttons.button;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
using tokens::MotionTokens::EasingLegacyCubicBezier;
using tokens::StateLayerTokens::FocusOpacity;
using tokens::StateLayerTokens::HoverOpacity;
using tokens::StateLayerTokens::PressedOpacity;
namespace {
constexpr Serial ms = 1'000'000;
constexpr Serial ripple_grow = 225 * ms;
constexpr Serial ripple_fade = 150 * ms;
constexpr Serial frame_interval = 16'666'667;

auto fraction(Serial now, Serial since, Serial duration) -> Scalar {
    return now <= since ? 0 : min(Scalar(1), Scalar(now - since) / Scalar(duration));
}

auto mix_value(Scalar from, Scalar to, Scalar fraction) -> Scalar { return from + (to - from) * fraction; }

auto mix_color(Color from, Color to, Scalar fraction) -> Color {
    return { float(mix_value(from.r, to.r, fraction)), float(mix_value(from.g, to.g, fraction)), float(mix_value(from.b, to.b, fraction)), float(mix_value(from.a, to.a, fraction)) };
}

auto mix_radii(CornerRadii from, CornerRadii to, Scalar fraction) -> CornerRadii {
    return { mix_value(from.top_left, to.top_left, fraction), mix_value(from.top_right, to.top_right, fraction), mix_value(from.bottom_right, to.bottom_right, fraction), mix_value(from.bottom_left, to.bottom_left, fraction) };
}

constexpr CubicBezier outgoing_elevation_easing { .4, 0, .6, 1 };

auto opacity(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

enum class Interpolation { Linear,
                           Incoming,
                           Outgoing };
struct Tween {
    Scalar from {}, target {};
    Serial since {}, duration {};
    Interpolation interpolation {};

    auto running(Serial now) const -> bool { return duration && (now <= since || now - since < duration); }
    auto value(Serial now) const -> Scalar {
        if (!running(now))
            return target;
        auto progress = fraction(now, since, duration);
        if (interpolation != Interpolation::Linear)
            progress = (interpolation == Interpolation::Incoming ? EasingLegacyCubicBezier : outgoing_elevation_easing)
                           .sample(progress);
        return mix_value(from, target, progress);
    }
    void set(Scalar value, Serial now, Serial time, Interpolation curve = Interpolation::Linear) {
        if (target == value && time)
            return;
        auto current = this->value(now);
        *this = { current, value, now, current == value ? 0 : time, curve };
    }
};

auto shape_progress(const SpringTransition &motion, Serial time) -> Scalar {
    return min(Scalar(1), max(Scalar(0), motion.sample(time).value));
}

void retarget_shape(SpringTransition &motion, Scalar target, Serial time, SpringSpec spec, bool snap) {
    if (snap)
        motion.snap(target, time);
    else
        motion.retarget(target, time, spec);
}

using Kind = ButtonInteractionKind;

auto beginning(Kind kind) -> Kind {
    using enum Kind;
    switch (kind) {
    case Release:
    case Cancel:
        return Press;
    case HoverExit:
        return HoverEnter;
    case Unfocus:
        return Focus;
    default:
        return kind;
    }
}

auto ending(Kind kind) -> Kind {
    if (kind == Kind::Press)
        return Kind::Cancel;
    return kind == Kind::HoverEnter ? Kind::HoverExit : Kind::Unfocus;
}

auto track(Vec<ButtonInteraction> &active, const ButtonInteraction &event) -> bool {
    auto start = beginning(event.kind);
    auto previous = active.len();
    active.retain([&](const ButtonInteraction &item) {
        return item.source != event.source || item.kind != start;
    });
    if (start != event.kind)
        return previous != active.len();
    active.push(ButtonInteraction(event));
    return true;
}

struct Ripple {
    UiId source;
    Option<Point> origin;
    Serial since;
    Option<Serial> ended;

    auto exit_progress(Serial now) const -> Scalar {
        if (!ended || now < *ended || now <= since || now - since <= ripple_grow)
            return 0;
        const auto elapsed = min(now - *ended, now - since - ripple_grow);
        return min(Scalar(1), Scalar(elapsed) / Scalar(ripple_fade));
    }
    auto faded(Serial now) const -> bool { return exit_progress(now) == 1; }
    auto moving(Serial now) const -> bool { return fraction(now, since, ripple_grow) < 1 || (ended && !faded(now)); }
    void draw(Canvas &canvas, Rect box, Color color, Serial time) const {
        const auto grow = fraction(time, since, ripple_grow);
        const auto alpha = ended ? 1 - exit_progress(time) : fraction(time, since, 75 * ms);
        if (alpha <= 0)
            return;
        const Point center { box.x + box.width / 2, box.y + box.height / 2 };
        const auto p = origin ? *origin : center;
        const Point at { mix_value(p.x, center.x, grow), mix_value(p.y, center.y, grow) };
        const auto diagonal = f64(box.width).hypot(f64(box.height)).to_primitive();
        const auto radius =
            mix_value(.3 * max(box.width, box.height), diagonal / 2 + 10, EasingLegacyCubicBezier.sample(grow));
        canvas.fill(Shape::circle(at, radius), opacity(color, float(PressedOpacity * alpha)));
    }
};

struct SurfaceConfig {
    ButtonSurfaceSpec spec;
    Option<ButtonInteractionSource> source;
    ButtonIndication indication;
    bool enabled, right_to_left;
    bool fill_bounds {}, interactive { true };
    Option<Scalar> elevation_override;

    auto copy() const -> SurfaceConfig {
        return { .spec = spec.copy(),
                 .source = source ? Some(ButtonInteractionSource(*source)) : None<ButtonInteractionSource>(),
                 .indication = indication,
                 .enabled = enabled,
                 .right_to_left = right_to_left,
                 .fill_bounds = fill_bounds,
                 .interactive = interactive,
                 .elevation_override = elevation_override };
    }
};

auto rounded_shapes(const ButtonShapes &shapes) -> bool {
    return shapes.normal.kind == ShapeKind::RoundedRectangle && shapes.pressed.kind == ShapeKind::RoundedRectangle &&
           (!shapes.hovered || shapes.hovered->kind == ShapeKind::RoundedRectangle) &&
           (!shapes.focused || shapes.focused->kind == ShapeKind::RoundedRectangle);
}

} // namespace

auto ButtonSurfaceSpec::copy() const -> ButtonSurfaceSpec {
    return { .style = style,
             .shapes = shapes,
             .motion = motion,
             .animate_configuration = animate_configuration,
             .resting_z_index = resting_z_index,
             .width_reveal = width_reveal,
             .content_frame = content_frame,
             .selection_label = selection_label ? Some(ButtonSelectionLabel(*selection_label))
                                                : None<ButtonSelectionLabel>() };
}

auto state_layer_color(Color background, Color content, float amount) -> Color {
    const auto tint = opacity(content, amount);
    const auto keep = 1 - tint.a;
    return { tint.r + background.r * keep, tint.g + background.g * keep, tint.b + background.b * keep, tint.a + background.a * keep };
}

struct ButtonSurfaceState {
    static constexpr bool auto_invalidate = false;

    SurfaceConfig config;
    UiSession *session {};
    UiId target;
    Weak<ButtonSurfaceState> receiver;
    Binding input, observed;
    Option<MotionRegistration> motion;
    Rect container;
    Vec<ButtonInteraction> native, active;
    Vec<Ripple> ripples;
    Tween lift, layer, colors;
    Option<Kind> last;
    Option<Scalar> applied_z_index;
    SpringTransition press_shape, hover_shape, focus_shape, focus_ring, shape_change, selection_progress { 1 };
    SpringTransition selection_alpha { 1 };
    Option<UiId> selection_label_node;
    Scalar selection_position { 1 }, selection_label_opacity { 1 };
    CornerRadii previous_radii;
    Color previous_fill, previous_border;
    Serial time {};

    auto now() const -> Serial { return max(time, session->document().animation_sample_time().unwrap_or(time)); }
    auto running(Serial now) const -> bool {
        const auto &shapes = config.spec.shapes;
        if (lift.running(now) || layer.running(now) || press_shape.running(now) ||
            (shapes.hovered && hover_shape.running(now)) || (shapes.focused && focus_shape.running(now)) ||
            focus_ring.running(now) || shape_change.running(now) || selection_progress.running(now) ||
            selection_alpha.running(now) || colors.running(now))
            return true;
        for (auto &ripple : ripples)
            if (ripple.moving(now))
                return true;
        return false;
    }
    void wake();
    auto attach(BehaviorContext &context, Weak<ButtonSurfaceState> weak) -> ComposeResult<EffectLease>;
    void repaint() { (void)session->document().invalidate_paint(target); }
    auto present_selection() -> Result<empty, UiError> {
        const auto &label = config.spec.selection_label;
        if (!label && !selection_label_node)
            return Ok(empty {});

        auto &document = session->document();
        Option<UiId> node;
        Scalar alpha = 1;
        if (label) {
            const auto id = rstd_try(label->node.id(), Err(UiError::InvalidId));
            node = Some(UiId(id));
            const auto position = max(Scalar(0), selection_progress.sample(time).value);
            if (position != selection_position) {
                rstd_try(document.invalidate_layout(target));
                selection_position = position;
            }
            alpha = position == 0 ? 0 : shape_progress(selection_alpha, time);
        }

        PresentationBatch batch;
        if (selection_label_node && selection_label_node != node && document.valid(*selection_label_node))
            batch.opacity(*selection_label_node, 1);
        if (node && (node != selection_label_node || alpha != selection_label_opacity))
            batch.opacity(*node, alpha);
        if (!batch.writes().is_empty())
            rstd_try(document.set_presentation(batch));
        selection_label_node = node;
        selection_label_opacity = alpha;
        return Ok(empty {});
    }
    auto retarget(bool snap = false, bool changed_elevation_override = false) -> Result<empty, UiError> {
        time = now();
        const auto before = last;
        last = active.is_empty() ? None<Kind>() : Some(Kind(active[active.len() - usize(1)].kind));
        const auto &spec = config.spec;
        const auto &e = spec.style.elevation;
        const auto kind = last.unwrap_or(Kind::Cancel);
        const auto elevation = !config.enabled             ? e.disabled
                               : config.elevation_override ? *config.elevation_override
                               : kind == Kind::Press       ? e.pressed
                               : kind == Kind::HoverEnter  ? e.hovered
                               : kind == Kind::Focus       ? e.focused
                                                           : e.normal;
        const auto incoming = last || config.elevation_override;
        const auto duration = snap || !config.enabled                        ? 0
                              : incoming || before == Some(Kind::HoverEnter) ? 120 * ms
                              : before || changed_elevation_override         ? 150 * ms
                                                                             : 0;
        lift.set(elevation, time, duration, incoming ? Interpolation::Incoming : Interpolation::Outgoing);

        bool pressed {}, hovered {}, focused {}, found_layer {};
        Scalar alpha {}, interaction_z_index {};
        for (auto i = active.len(); i > usize(); --i) {
            const auto type = active[i - usize(1)].kind;
            pressed |= type == Kind::Press;
            hovered |= type == Kind::HoverEnter;
            focused |= type == Kind::Focus;
            if (spec.resting_z_index && (type == Kind::Press || type == Kind::Focus))
                interaction_z_index += 1;
            if (!found_layer && type == Kind::HoverEnter && config.indication.hover) {
                alpha = HoverOpacity;
                found_layer = true;
            }
            if (!found_layer && type == Kind::Focus && config.indication.focus == ButtonFocusIndication::StateLayer) {
                alpha = FocusOpacity;
                found_layer = true;
            }
        }
        if (spec.resting_z_index) {
            const auto z_index = *spec.resting_z_index + (config.enabled ? interaction_z_index : 0);
            const auto next = Some(Scalar(z_index));
            if (applied_z_index != next && session->document().set_z_index(target, z_index).is_ok())
                applied_z_index = next;
        }
        layer.set(config.enabled ? alpha : 0, time, snap ? 0 : (alpha == FocusOpacity ? 45 : 15) * ms);
        const auto &shapes = spec.shapes;
        const bool snap_shape = snap || !rounded_shapes(shapes);
        const bool changes_on_press = shapes.normal != shapes.pressed ||
                                      (shapes.hovered && *shapes.hovered != shapes.pressed) ||
                                      (shapes.focused && *shapes.focused != shapes.pressed);
        retarget_shape(press_shape, config.enabled && pressed ? 1 : 0, time, spec.motion.default_effects, snap_shape || !changes_on_press);
        if (shapes.hovered)
            retarget_shape(hover_shape, config.enabled && config.indication.hover && hovered ? 1 : 0, time, spec.motion.default_effects, snap_shape || shapes.normal == *shapes.hovered);
        else
            hover_shape.snap(0, time);
        if (shapes.focused)
            retarget_shape(focus_shape, config.enabled && focused ? 1 : 0, time, spec.motion.fast_spatial, snap_shape || (shapes.normal == *shapes.focused && !shapes.hovered));
        else
            focus_shape.snap(0, time);
        auto show_ring = config.enabled && config.indication.focus == ButtonFocusIndication::InsetRing;
        retarget_shape(focus_ring, show_ring && focused ? 1 : 0, time, focused ? spec.motion.fast_spatial : spec.motion.fast_effects, snap || !show_ring);
        const auto selected = spec.content_frame ? spec.content_frame->selected : None<bool>();
        const auto selection_motion =
            spec.content_frame ? spec.content_frame->selection_motion : None<ButtonSelectionMotion>();
        const Scalar selection_target = !selected || *selected ? 1 : 0;
        const auto snap_selection = snap || !spec.animate_configuration || !selected;
        retarget_shape(selection_progress, selection_target, time, selection_motion ? selection_motion->spatial : spec.motion.default_spatial, snap_selection);
        if (selection_motion)
            retarget_shape(selection_alpha, selection_target, time, selection_motion->effects, snap_selection);
        else
            selection_alpha.snap(selection_target, time);
        rstd_try(present_selection());
        wake();
        return Ok(empty {});
    }
    void receive(const ButtonInteraction &event) {
        if (!config.enabled)
            return;
        time = now();
        if (!track(active, event))
            return;
        if (beginning(event.kind) == Kind::Press) {
            for (auto &ripple : ripples)
                if (ripple.source == event.source && !ripple.ended)
                    ripple.ended = Some(Serial(time));
            if (event.kind == Kind::Press && config.indication.press)
                ripples.push({ event.source, event.source == target ? event.position : None<Point>(), time, {} });
        }
        if (retarget().is_ok())
            repaint();
    }
    void relay(UiDocument &document, const ButtonInteraction &event) {
        if (!config.enabled)
            return;
        if (!track(native, event))
            return;
        if (config.source)
            (void)config.source->emit(document, event);
        else
            receive(event);
    }
    void unlink() {
        observed.disconnect();
        if (config.source) {
            auto &document = session->document();
            for (auto i = native.len(); i > usize(); --i) {
                const auto &entry = native[i - usize(1)];
                (void)config.source->emit(document, { entry.source, ending(entry.kind), {} });
            }
        }
        native.clear();
        active.clear();
        ripples.clear();
    }
    auto link() -> ComposeResult<empty> {
        if (config.source) {
            observed = rstd_try(
                config.source->subscribe(session->document(),
                                         [receiver = receiver](UiDocument &document, const ButtonInteraction &event) {
                                             auto self = receiver.upgrade();
                                             if (self && &document == &self->get()->session->document())
                                                 self->get()->receive(event);
                                         }),
                Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        }
        return Ok(empty {});
    }
    auto update(const SurfaceConfig &options, BehaviorContext &context) -> ComposeResult<empty> {
        if (!session) {
            config = options.copy();
            return Ok(empty {});
        }
        const auto changed = bool(config.source) != bool(options.source) ||
                             (config.source && options.source && !config.source->same_instance(*options.source));
        const auto enabling = !config.enabled && options.enabled;
        const auto disabling = config.enabled && !options.enabled;
        const auto changed_elevation_override = config.elevation_override != options.elevation_override;
        const auto &current_spec = config.spec;
        const auto &next_spec = options.spec;
        if (!changed && !enabling && !disabling && !changed_elevation_override && current_spec == next_spec &&
            config.indication == options.indication && config.right_to_left == options.right_to_left &&
            config.fill_bounds == options.fill_bounds && config.interactive == options.interactive)
            return Ok(empty {});
        time = now();
        const auto &before = current_spec.style;
        const auto &after = next_spec.style;
        auto frame_geometry = [](Option<ButtonContentFrame> frame) {
            if (frame) {
                frame->selected = None();
                frame->selection_motion = None();
            }
            return frame;
        };
        const bool layout_changed =
            before.minimum_width != after.minimum_width ||
            before.minimum_interactive_size != after.minimum_interactive_size ||
            before.container_height != after.container_height || before.content_padding != after.content_padding ||
            config.fill_bounds != options.fill_bounds || current_spec.width_reveal != next_spec.width_reveal ||
            frame_geometry(current_spec.content_frame) != frame_geometry(next_spec.content_frame) ||
            current_spec.selection_label != next_spec.selection_label;
        const bool animate = next_spec.animate_configuration && config.enabled && options.enabled;
        if (current_spec.shapes != next_spec.shapes || config.right_to_left != options.right_to_left) {
            const auto current = outline();
            const bool interpolate =
                animate && current.kind == ShapeKind::RoundedRectangle && rounded_shapes(next_spec.shapes);
            previous_radii = current.radii;
            shape_change.snap(interpolate ? 0 : 1, time);
            if (interpolate)
                shape_change.retarget(1, time, next_spec.motion.fast_spatial);
        }
        if (before.container != after.container || before.outline != after.outline || enabling || disabling) {
            previous_fill = fill_color();
            previous_border = border_color();
            colors.set(0, time, 0);
            colors.set(1, time, animate ? 120 * ms : 0, Interpolation::Incoming);
        }
        if (changed || disabling)
            unlink();
        config = options.copy();
        if ((changed || enabling) && config.enabled && config.interactive)
            rstd_try(link());
        if (!config.indication.press)
            ripples.clear();
        rstd_try(retarget(disabling || enabling || changed, changed_elevation_override),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
        if (layout_changed)
            context.invalidate_layout();
        context.invalidate_draw();
        return Ok(empty {});
    }
    auto sample_frame(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto was_running = running(time);
        time = max(time, context.now_ns());
        if (!was_running)
            return Ok(MotionStatus::Idle);
        ripples.retain([&](const Ripple &ripple) {
            return !ripple.faded(time);
        });
        rstd_try(present_selection(), Err(MotionError::Unavailable));
        repaint();
        if (!running(time))
            return Ok(MotionStatus::Idle);
        if (time <= ~Serial {} - frame_interval)
            context.request_tick(time + frame_interval).unwrap();
        return Ok(MotionStatus::Running);
    }
    auto measure(ModifierMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto &spec = config.spec;
        const auto &style = spec.style;
        const auto &padding = style.content_padding;
        const auto horizontal = padding.left + padding.right;
        const auto vertical = padding.top + padding.bottom;
        auto inset = [](Option<Scalar> limit, Scalar amount) -> Option<Scalar> {
            return limit ? Some(max(Scalar {}, *limit - amount)) : None();
        };
        const auto content = rstd_try(context.measure_content({
            inset(constraints.max_width, horizontal),
            inset(constraints.max_height, vertical),
        }));
        auto width = max(max(style.minimum_width, style.minimum_interactive_size), content.width + horizontal);
        if (spec.width_reveal)
            width *= spec.width_reveal->fraction;
        width = max(constraints.min_width, width);
        const auto height = max(max(style.container_height, style.minimum_interactive_size),
                                max(constraints.min_height, content.height + vertical));
        return Ok(Size { min(width, constraints.max_width.unwrap_or(width)),
                         min(height, constraints.max_height.unwrap_or(height)) });
    }
    auto arrange(ModifierArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto &spec = config.spec;
        const auto &style = spec.style;
        const auto &padding = style.content_padding;
        const auto desired = context.desired_content();
        const auto horizontal = padding.left + padding.right;
        const auto vertical = padding.top + padding.bottom;
        auto visible = [target = style.minimum_interactive_size](Scalar allocated, Scalar natural) {
            return allocated > target ? allocated : min(allocated, natural);
        };
        const auto width = config.fill_bounds || spec.width_reveal
                               ? size.width
                               : visible(size.width, max(style.minimum_width, desired.width + horizontal));
        const auto height = config.fill_bounds
                                ? size.height
                                : visible(size.height, max(style.container_height, desired.height + vertical));
        auto content_extent = [](Scalar extent, Scalar inset, Scalar measured) {
            // Subtracting padding from an exact fit can round below the measured extent.
            return extent == measured + inset ? measured : max(Scalar {}, extent - inset);
        };
        const Rect body { (size.width - width) / 2, (size.height - height) / 2, width, height };
        container = body;
        if (spec.width_reveal) {
            const auto full_width = max(style.minimum_width, desired.width + horizontal);
            const auto spare = width - full_width;
            const auto alignment = spec.width_reveal->alignment;
            const auto x = alignment == Alignment::End ? spare : alignment == Alignment::Center ? spare / 2
                                                                                                : 0;
            const Rect slot { body.x + x + padding.left, body.y + min(padding.top, height), full_width - horizontal, content_extent(height, vertical, desired.height) };
            return context.place_content({ slot, { slot.width, slot.height }, {} });
        }
        const Rect slot { body.x + min(padding.left, width), body.y + min(padding.top, height), content_extent(width, horizontal, desired.width), content_extent(height, vertical, desired.height) };
        Transform placement;
        if (spec.content_frame) {
            const auto &frame = *spec.content_frame;
            const auto block_height = min(desired.height, slot.height);
            const auto frame_width = min(frame.width ? *frame.width : desired.width, slot.width);
            const auto block_offset =
                frame.vertical_content_alignment == Alignment::Start ? 0 : (slot.height - block_height) / 2;
            container = { slot.x + (slot.width - frame_width) / 2, slot.y + block_offset, frame_width, min(frame.height ? *frame.height : block_height, block_height) };
            if (spec.selection_label) {
                const auto selected_top = max(Scalar(0), block_offset - spec.selection_label->top_adjustment);
                const auto centered_top = (slot.height - container.height) / 2;
                const auto top = mix_value(centered_top, selected_top, selection_position);
                placement.ty = top - block_offset;
                container.y += placement.ty;
            }
        }
        return context.place_content({ slot, { slot.width, slot.height }, placement });
    }
    auto target_outline() const -> Shape {
        const auto &shapes = config.spec.shapes;
        const auto normal = shapes.normal.resolve(container, config.right_to_left);
        if (!rounded_shapes(shapes)) {
            if (press_shape.target() > 0)
                return shapes.pressed.resolve(container, config.right_to_left);
            if (shapes.focused && focus_shape.target() > 0)
                return shapes.focused->resolve(container, config.right_to_left);
            if (shapes.hovered && hover_shape.target() > 0)
                return shapes.hovered->resolve(container, config.right_to_left);
            return normal;
        }
        auto radii = normal.radii;
        if (const auto hover = shapes.hovered ? shape_progress(hover_shape, time) : 0; hover > 0)
            radii = mix_radii(radii, shapes.hovered->resolve(container, config.right_to_left).radii, hover);
        if (const auto focus = shapes.focused ? shape_progress(focus_shape, time) : 0; focus > 0)
            radii = mix_radii(radii, shapes.focused->resolve(container, config.right_to_left).radii, focus);
        if (const auto press = shape_progress(press_shape, time); press > 0)
            radii = mix_radii(radii, shapes.pressed.resolve(container, config.right_to_left).radii, press);
        return Shape::rounded_rect(container, radii);
    }
    auto outline() const -> Shape {
        auto target = target_outline();
        if (shape_change.running(time))
            return Shape::rounded_rect(container,
                                       mix_radii(previous_radii, target.radii, shape_progress(shape_change, time)));
        return target;
    }
    auto fill_color() const -> Color {
        const auto &style = config.spec.style;
        if (!config.enabled)
            return style.disabled_container;
        return colors.running(time) ? mix_color(previous_fill, style.container, colors.value(time)) : style.container;
    }
    auto border_color() const -> Color {
        const auto &style = config.spec.style;
        if (!config.enabled)
            return style.disabled_outline ? *style.disabled_outline : opacity(style.outline, .10f);
        return colors.running(time) ? mix_color(previous_border, style.outline, colors.value(time)) : style.outline;
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &canvas = context.paint().canvas();
        const auto &spec = config.spec;
        const auto &style = spec.style;
        const auto silhouette = outline();
        const auto elevation = lift.value(time);
        if (elevation > 0)
            canvas.shadow(silhouette,
                          { .color = style.shadow_color, .offset = { 0, elevation }, .sigma = .75 * elevation });
        const auto selection = spec.selection_label ? selection_position : shape_progress(selection_progress, time);
        const auto alpha = spec.content_frame && spec.content_frame->selection_motion
                               ? shape_progress(selection_alpha, time)
                               : selection;
        const auto fill = opacity(fill_color(), float(alpha));
        const auto state_opacity = config.enabled ? float(layer.value(time)) : 0.f;
        if (selection == 1) {
            const auto background = state_layer_color(fill, style.content, state_opacity);
            if (background.a > 0)
                canvas.fill(silhouette, background);
        } else {
            auto bounds = container;
            bounds.width *= selection;
            bounds.x += (container.width - bounds.width) / 2;
            if (bounds.width > 0 && fill.a > 0)
                canvas.fill(spec.shapes.normal.resolve(bounds, config.right_to_left), fill);
            if (state_opacity > 0)
                canvas.fill(silhouette, opacity(style.content, state_opacity));
        }
        if (spec.content_frame)
            rstd_try(context.draw_content());
        canvas.save();
        canvas.clip(silhouette);
        auto painted = spec.content_frame ? Result<empty, UiError>(Ok(empty {})) : context.draw_content();
        if (config.enabled) {
            if (auto weight = shape_progress(focus_ring, time); weight > 0) {
                if (style.focus_inner)
                    canvas.border(silhouette.inset(weight), 3 * weight, *style.focus_inner);
                canvas.border(silhouette, 2 * weight, style.focus);
            }
            for (const auto &ripple : ripples)
                ripple.draw(canvas, container, style.content, time);
        }
        canvas.restore();
        rstd_try(rstd::move(painted));
        const auto border = border_color();
        if (border.a > 0)
            canvas.border(silhouette, style.outline_width, border);
        return Ok(empty {});
    }
};

} // namespace vui::material3

namespace rstd {
using vui::material3::ButtonSurfaceState;

template <>
struct Impl<vui::LayoutModifier, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto measure(vui::ModifierMeasureContext &context, vui::LayoutConstraints constraints)
        -> Result<vui::Size, vui::UiError> {
        return self().measure(context, constraints);
    }
    auto arrange(vui::ModifierArrangeContext &context, vui::Size size) -> Result<empty, vui::UiError> {
        return self().arrange(context, size);
    }
};
template <>
struct Impl<vui::DrawModifier, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <>
struct Impl<vui::MotionDriver, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample_frame(context);
    }
};
} // namespace rstd

namespace vui::material3 {
void ButtonSurfaceState::wake() {
    if (!running(time))
        return;
    if (motion && motion->binding.alive()) {
        (void)session->motion().request(motion->id);
    } else {
        auto registered = session->motion().bind(receiver);
        if (registered.is_ok())
            motion = Some(registered.unwrap());
    }
}

auto ButtonSurfaceState::attach(BehaviorContext &context, Weak<ButtonSurfaceState> weak) -> ComposeResult<EffectLease> {
    session = &context.session();
    target = context.target();
    receiver = weak;
    rstd_try(retarget(true), Err(ComposeError(ComposeStage::Effect, Some(_e))));
    repaint();
    if (config.interactive) {
        input =
            rstd_try(Button::on_interaction(context.document(), context.target(), [weak](UiDocument &document, const ButtonInteraction &event) {
                         if (auto self = weak.upgrade())
                             self->get()->relay(document, event);
                     }),
                     Err(ComposeError(ComposeStage::Effect, _e.ui)));
        if (config.enabled) {
            rstd_try(link(), [this](ComposeError error) {
                input.disconnect();
                return Err(rstd::move(error));
            });
        }
    }
    return Ok(EffectLease([weak] {
        if (auto self = weak.upgrade()) {
            auto &state = *self->get();
            state.input.disconnect();
            state.unlink();
            state.motion = None();
        }
    }));
}

namespace {
template <bool Interactive>
struct ButtonSurface {
    using Node = ButtonSurfaceState;
    SurfaceConfig config;

    auto create() const -> ComposeResult<Node> {
        auto mounted = config.copy();
        mounted.interactive = Interactive;
        return Ok(Node { .config = rstd::move(mounted) });
    }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        return state.update(config, context);
    }
};
} // namespace

auto ButtonInteractionSource::emit(UiDocument &document, const ButtonInteraction &interaction) const
    -> Result<empty, SignalError> {
    auto events = events_;
    return events.get()->emit(document, interaction);
}

namespace {
template <class Click>
auto make_button_surface(Element content, Click clicked, ButtonSurfaceSpec spec, const ButtonSurfaceOptions &options,
                         source_location source, Alignment content_alignment, bool activation_enabled) -> Element {
    auto interactions = options.interaction_source ? Some(ButtonInteractionSource(*options.interaction_source))
                                                   : None<ButtonInteractionSource>();
    const auto vertical = spec.content_frame ? spec.content_frame->vertical_content_alignment : Alignment::Center;
    auto aligned = compose::Stack { rstd::move(content) }
                       .layout(LayoutStyle { .horizontal = content_alignment, .vertical = vertical })
                       .hit_self(false);
    return pressable(rstd::move(aligned), rstd::move(clicked), { .focus_on_press = false, .activation_enabled = activation_enabled }, source)
        .style(NodeStyleBuilder {}.enabled(options.enabled).build())
        .behavior(ButtonSurface<true> { { .spec = rstd::move(spec),
                                          .source = rstd::move(interactions),
                                          .indication = options.indication,
                                          .enabled = options.enabled,
                                          .right_to_left = options.right_to_left } });
}
}

auto button_surface(Element content, ClickAction clicked, ButtonSurfaceSpec spec, const ButtonSurfaceOptions &options,
                    source_location source, Alignment content_alignment, bool activation_enabled) -> Element {
    return make_button_surface(rstd::move(content), rstd::move(clicked), rstd::move(spec), options, source, content_alignment, activation_enabled);
}

auto button_surface(Element content, ClickResultAction clicked, ButtonSurfaceSpec spec, const ButtonSurfaceOptions &options,
                    source_location source, Alignment content_alignment, bool activation_enabled) -> Element {
    return make_button_surface(rstd::move(content), rstd::move(clicked), rstd::move(spec), options, source, content_alignment, activation_enabled);
}

auto button_surface(Element content, ClickAction clicked, ButtonStyle style, ButtonShapes shapes, MotionScheme motion,
                    const ButtonSurfaceOptions &options, source_location source, bool animate_configuration,
                    Option<Scalar> resting_z_index, Option<ButtonWidthReveal> width_reveal, Alignment content_alignment,
                    Option<ButtonContentFrame> content_frame, Option<ButtonSelectionLabel> selection_label) -> Element {
    return button_surface(rstd::move(content), rstd::move(clicked), { .style = style, .shapes = shapes, .motion = motion, .animate_configuration = animate_configuration, .resting_z_index = resting_z_index, .width_reveal = width_reveal, .content_frame = content_frame, .selection_label = rstd::move(selection_label) }, options, source, content_alignment);
}

auto container_surface(Element content, Option<ClickAction> clicked, ButtonStyle style, ShapeSpec shape,
                       MotionScheme motion, const ButtonSurfaceOptions &options, Option<Scalar> elevation_override,
                       source_location source, bool focus_on_press) -> Element {
    const auto interactive = clicked.is_some();
    auto interactions = interactive && options.interaction_source
                            ? Some(ButtonInteractionSource(*options.interaction_source))
                            : None<ButtonInteractionSource>();
    auto aligned = compose::Stack { { rstd::move(content) }, source }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build());
    auto node = interactive
                    ? pressable(rstd::move(aligned), clicked.unwrap(), { .focus_on_press = focus_on_press }, source)
                    : compose::Stack { { rstd::move(aligned) }, source };
    auto styled = rstd::move(node).style(NodeStyleBuilder {}
                                             .horizontal(Alignment::Stretch)
                                             .vertical(Alignment::Stretch)
                                             .enabled(options.enabled)
                                             .build());
    SurfaceConfig config { .spec = { .style = style, .shapes = { shape, shape }, .motion = motion },
                           .source = rstd::move(interactions),
                           .indication = options.indication,
                           .enabled = options.enabled,
                           .right_to_left = options.right_to_left,
                           .fill_bounds = true,
                           .interactive = interactive,
                           .elevation_override = elevation_override };
    // Switching interaction modes retires the old input subscriptions.
    if (interactive)
        return rstd::move(styled).behavior(ButtonSurface<true> { rstd::move(config) });
    return rstd::move(styled).behavior(ButtonSurface<false> { rstd::move(config) });
}
} // namespace vui::material3
