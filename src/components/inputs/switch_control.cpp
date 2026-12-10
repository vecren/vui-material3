module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.switch_control;
import :components.buttons.button_surface;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using namespace tokens;
using namespace SwitchTokens;

constexpr Color transparent { 0, 0, 0, 0 };
constexpr Scalar travel = TrackWidth - TrackHeight;
constexpr Scalar minimum_touch_height = 48;
constexpr Scalar fling_speed = 125;
constexpr PanOptions pan_options { .axis = PanAxis::Horizontal };

auto switch_appearance(const SwitchColors &colors, bool enabled, bool checked) -> SwitchStateColors {
    if (enabled)
        return checked ? colors.checked : colors.unchecked;
    return checked ? colors.disabled_checked : colors.disabled_unchecked;
}

auto valid(const SwitchStateColors &colors) -> bool {
    return colors.thumb.valid() && colors.track.valid() && colors.outline.valid() && colors.icon.valid();
}

auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }

struct SwitchConfig {
    SwitchStateColors colors;
    Color focus, state_layer;
    ShapeSpec track, thumb;
    MotionScheme motion;
    bool checked, enabled, rtl, has_thumb_content;

    friend auto operator==(const SwitchConfig &, const SwitchConfig &) -> bool = default;
    auto resting_size() const -> Scalar { return checked || has_thumb_content ? HandleWidth : UnselectedHandleWidth; }
};

struct SwitchContact {
    PointerKey key;
    Point origin;
    Scalar last_x {};
    bool dragging {}, moved {}, first_delta {};
};
} // namespace

struct SwitchState {
    auto attach(BehaviorContext &context, Weak<SwitchState> receiver) -> ComposeResult<EffectLease>;

    SwitchConfig config;
    Option<Action<void(bool)>> on_change;
    UiSession *session {};
    UiId node;
    MotionId motion;
    SpringTransition position, diameter, state_layer;
    Serial time {};
    PanRecognizer pan { pan_options };
    VelocityTracker velocity;
    Option<SwitchContact> contact;
    Option<bool> settling;
    bool reconcile {}, hovered {}, focused {}, key_pressed {};

    SwitchState(SwitchConfig value, Option<Action<void(bool)>> on_change)
        : config(value), on_change(rstd::move(on_change)), position(value.checked ? travel : 0, .01, .1),
          diameter(value.resting_size(), .01, .1), state_layer(0) {}

    void repaint() {
        if (session)
            (void)session->document().invalidate_paint(node);
    }

    void refresh() {
        if (!session)
            return;
        time = max(time, session->document().animation_sample_time().unwrap_or(time));
        const auto pressed = config.enabled && (contact || key_pressed);
        diameter.retarget(pressed ? PressedHandleWidth : config.resting_size(), time, config.motion.fast_spatial);
        const auto opacity = pressed                     ? StateLayerTokens::PressedOpacity
                             : config.enabled && hovered ? StateLayerTokens::HoverOpacity
                                                         : 0;
        state_layer.retarget(opacity, time, config.motion.fast_effects);
        repaint();
        (void)session->motion().request(motion);
    }

    void return_to_checked() {
        settling = None();
        reconcile = false;
        position.retarget(config.checked ? travel : 0, time, config.motion.fast_spatial);
    }

    void clear_contact() {
        if (contact)
            velocity.remove(contact->key);
        contact = None();
    }

    void configure(SwitchConfig next, Option<Action<void(bool)>> changed) {
        on_change = rstd::move(changed);
        if (config == next)
            return;
        const auto reset = config.rtl != next.rtl || !next.enabled;
        const auto checked_changed = config.checked != next.checked;
        config = next;
        if (reset) {
            clear_contact();
            if (!config.enabled)
                hovered = focused = key_pressed = false;
        }
        refresh();
        if (reset || (checked_changed && (!contact || !contact->dragging)))
            return_to_checked();
        else if (!contact || !contact->dragging) {
            const auto target = settling ? *settling : config.checked;
            position.retarget(target ? travel : 0, time, config.motion.fast_spatial);
        }
    }

    void button_interaction(ButtonInteractionKind kind) {
        using enum ButtonInteractionKind;
        switch (kind) {
        case Press:
            key_pressed = true;
            break;
        case Release:
        case Cancel:
            key_pressed = false;
            break;
        case Focus:
            focused = true;
            break;
        case Unfocus:
            focused = false;
            break;
        case HoverEnter:
            hovered = true;
            break;
        case HoverExit:
            hovered = false;
            break;
        }
        refresh();
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (!on_change || !config.enabled)
            return InputDecision::reject();
        if (input.type == EventType::PointerDown) {
            if (contact || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary))
                return InputDecision::reject();
        } else if (!contact || contact->key != context.pointer())
            return InputDecision::reject();
        return pan.observe(context, packet);
    }

    void cancel(InputContext &context, CancelReason reason) { pan.cancel(context, reason); }

    auto local_delta(Point delta) const -> Scalar {
        auto snapshot = session->input().snapshot();
        if (!snapshot)
            return delta.x;
        auto to_surface = snapshot->content_to_surface(node);
        const auto inverse = to_surface.is_ok() ? to_surface->inverse() : None<Transform>();
        return inverse ? inverse->map(delta).x - inverse->map(Point {}).x : delta.x;
    }

    void move_thumb(const InputEvent &input, Scalar x) {
        const auto delta =
            contact->first_delta ? local_delta(pan.over_slop(contact->key, input.position)) : x - contact->last_x;
        contact->first_delta = false;
        contact->last_x = x;
        const auto current = position.sample(time).value;
        position.snap(min(travel, max(Scalar(0), current + (config.rtl ? -delta : delta))), time);
        repaint();
    }

    void finish_drag(const InputEvent &input) {
        velocity.add(input);
        const auto measured = velocity.velocity(contact->key).unwrap_or(Point {});
        const auto speed = local_delta(measured) * (config.rtl ? -1 : 1);
        const auto offset = position.sample(time).value;
        // At an existing anchor the velocity cannot move beyond its end stop.
        const auto target = offset == 0                                      ? false
                            : offset == travel                               ? true
                            : f64(speed).abs().to_primitive() >= fling_speed ? speed > 0
                                                                             : offset > travel / 2;
        settling = Some(bool(target));
        position.retarget(target ? travel : 0, time, config.motion.fast_spatial);
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        const auto &input = event.input;
        if (!on_change || !config.enabled || event.current != event.target)
            return;
        const auto key = PointerKey { input.device, input.pointer };
        const bool primary = input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary;
        if (input.type == EventType::PointerDown) {
            if (!primary || contact || context.default_prevented())
                return;
            contact = Some(SwitchContact { key, input.position });
            velocity.add(input);
            refresh();
        } else {
            if (!contact || contact->key != key)
                return;
            switch (input.type) {
            case EventType::CaptureGained:
                contact->dragging = contact->first_delta = true;
                settling = None();
                reconcile = false;
                position.snap(position.sample(time).value, time);
                return;
            case EventType::PointerMove:
                velocity.add(input);
                if (!contact->dragging) {
                    const auto dx = input.position.x - contact->origin.x, dy = input.position.y - contact->origin.y;
                    contact->moved |= dx * dx + dy * dy >= pan_options.threshold * pan_options.threshold;
                    return;
                }
                if (const auto local = context.content_position())
                    move_thumb(input, local->x);
                break;
            case EventType::PointerUp: {
                if (!primary)
                    return;
                const auto tap =
                    !contact->dragging && !contact->moved && context.hit_within() && !context.default_prevented();
                if (contact->dragging) {
                    if (!contact->first_delta)
                        if (const auto local = context.content_position())
                            move_thumb(input, local->x);
                    finish_drag(input);
                }
                clear_contact();
                refresh();
                if (tap) {
                    return_to_checked();
                    (*on_change)(!config.checked);
                }
                break;
            }
            case EventType::PointerCancel:
            case EventType::CaptureLost:
                clear_contact();
                refresh();
                return_to_checked();
                return;
            default:
                return;
            }
        }
        context.prevent_default();
        context.stop_propagation();
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        if (reconcile)
            return_to_checked();
        repaint();
        if (settling && !position.running(time)) {
            const auto target = settling.take();
            if (on_change && *target != config.checked) {
                reconcile = true;
                (*on_change)(*target);
            }
        }
        if (!reconcile && !position.running(time) && !diameter.running(time) && !state_layer.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(time + min(interval, ~Serial {} - time)));
        return Ok(MotionStatus::Running);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto size = context.paint().size();
        auto &canvas = context.paint().canvas();
        const auto x = (size.width - TrackWidth) / 2, y = (size.height - TrackHeight) / 2;
        const auto track = config.track.resolve({ x, y, TrackWidth, TrackHeight });
        canvas.fill(track, config.colors.track);
        if (config.colors.outline.a > 0)
            canvas.border(track, TrackOutlineWidth, config.colors.outline);
        const auto offset = min(travel, max(Scalar(0), position.sample(time).value));
        const Point center { x + TrackHeight / 2 + (config.rtl ? travel - offset : offset), size.height / 2 };
        const auto alpha = float(min(Scalar(1), max(Scalar(0), state_layer.sample(time).value)));
        if (alpha > 0)
            canvas.fill(Shape::circle(center, StateLayerSize / 2),
                        config.state_layer.modulate({ alpha, alpha, alpha, alpha }));
        const auto width = min(TrackHeight, max(Scalar(0), diameter.sample(time).value));
        canvas.fill(config.thumb.resolve({ center.x - width / 2, center.y - width / 2, width, width }),
                    config.colors.thumb);
        if (config.enabled && focused)
            canvas.border(track, TrackOutlineWidth, config.focus);
        canvas.save();
        canvas.transform({ 1, 0, 0, 1, center.x - size.width / 2, 0 });
        auto result = context.draw_content();
        canvas.restore();
        return result;
    }
};
} // namespace vui::material3

namespace rstd {
using vui::material3::SwitchState;
template <>
struct Impl<vui::Behavior, SwitchState> : ImplBase<SwitchState> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <>
struct Impl<vui::InputParticipant, SwitchState> : ImplBase<SwitchState> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};
template <>
struct Impl<vui::DrawModifier, SwitchState> : ImplBase<SwitchState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <>
struct Impl<vui::MotionDriver, SwitchState> : ImplBase<SwitchState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {

auto SwitchState::attach(BehaviorContext &context, Weak<SwitchState> receiver) -> ComposeResult<EffectLease> {
    session = &context.session();
    node = context.target();
    auto driver = rstd_try(session->motion().bind(receiver.clone()), Err(effect_error(UiError::Limit)));
    motion = driver.id;
    Binding input, interactions;
    if (on_change) {
        auto participant = rstd_try(session->input().arena().bind(node, receiver.clone()), [&] {
            auto error = ComposeError(ComposeStage::Input);
            error.input = Some(_e);
            return Err(rstd::move(error));
        }());
        input = rstd::move(participant.binding);
        interactions = rstd_try(vui::Button::on_interaction(context.document(), node, [receiver = rstd::move(receiver)](UiDocument &, const ButtonInteraction &event) {
                                    if (auto live = receiver.upgrade())
                                        live->get()->button_interaction(event.kind);
                                }),
                                Err(effect_error(UiError::Limit)));
    }
    return Ok(EffectLease([driver = rstd::move(driver.binding), input = rstd::move(input), interactions = rstd::move(interactions)]() mutable {
        interactions.disconnect();
        input.disconnect();
        driver.disconnect();
    }));
}

namespace {
struct SwitchBehavior {
    using Node = SwitchState;
    SwitchConfig config;
    Option<Action<void(bool)>> on_change;

    auto callback() const -> Option<Action<void(bool)>> {
        return on_change ? Some(Action<void(bool)>(*on_change)) : None<Action<void(bool)>>();
    }
    auto create() const -> ComposeResult<Node> { return Ok(Node(config, callback())); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state.configure(config, callback());
        return Ok(empty {});
    }
};

auto make_switch(ref<str> label, bool checked, Option<Action<void(bool)>> on_change, SwitchOptions options,
                 source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto colors = options.colors.unwrap_or(switch_colors(theme));
    for (const auto &state : { colors.checked, colors.unchecked, colors.disabled_checked, colors.disabled_unchecked })
        if (!valid(state))
            vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto appearance = switch_appearance(colors, options.enabled, checked);
    const SwitchConfig config { appearance,
                                theme.colors.get(FocusIndicatorColor),
                                theme.colors.on_surface,
                                theme.shapes.get(TrackShape),
                                theme.shapes.get(HandleShape),
                                theme.motion,
                                checked,
                                options.enabled,
                                options.right_to_left,
                                options.thumb_content.is_some() };
    Vec<Element> children;
    if (options.thumb_content)
        children.push(options.thumb_content->compose(compose::Key { "thumb-content"_str },
                                                     { appearance.icon, SelectedIconSize, checked, options.enabled }));
    auto content = compose::Stack { rstd::move(children) }.style(NodeStyleBuilder {}
                                                                     .width(SelectedIconSize)
                                                                     .height(SelectedIconSize)
                                                                     .horizontal(Alignment::Center)
                                                                     .vertical(Alignment::Center)
                                                                     .hit_test_visible(false)
                                                                     .build());
    content = with_semantics(rstd::move(content), { .exclude_subtree = true });
    if (on_change) {
        auto element =
            pressable(
                rstd::move(content),
                [checked, changed = *on_change] {
                    changed(!checked);
                },
                { .focus_on_press = false, .pointer_enabled = false },
                source)
                .style(
                    NodeStyleBuilder {}.width(TrackWidth).height(minimum_touch_height).enabled(options.enabled).build());
        return rstd::move(element).modifier(compose::Modifier {}.then(semantics({
                                                .role = Some(SemanticsRole::Switch),
                                                .label = Some(String::make(label)),
                                                .checked = Some(bool(checked)),
                                            })))
            .behavior(SwitchBehavior { config, rstd::move(on_change) });
    }
    return compose::Stack { { rstd::move(content) }, source }
        .style(NodeStyleBuilder {}.width(TrackWidth).height(TrackHeight).hit_test_visible(false).build())
        .behavior(SwitchBehavior { config, {} });
}
} // namespace

auto switch_colors(const Theme &theme) -> SwitchColors {
    const auto &colors = theme.colors;
    auto disabled = [&](ColorRole role, float opacity) {
        return state_layer_color(colors.surface, colors.get(role), opacity);
    };
    return {
        { colors.get(SelectedHandleColor), colors.get(SelectedTrackColor), transparent, colors.get(SelectedIconColor) },
        { colors.get(UnselectedHandleColor), colors.get(UnselectedTrackColor), colors.get(UnselectedTrackOutlineColor), colors.get(UnselectedIconColor) },
        { disabled(DisabledSelectedHandleColor, DisabledSelectedHandleOpacity),
          disabled(DisabledSelectedTrackColor, DisabledTrackOpacity),
          transparent,
          disabled(DisabledSelectedIconColor, DisabledSelectedIconOpacity) },
        { disabled(DisabledUnselectedHandleColor, DisabledUnselectedHandleOpacity),
          disabled(DisabledUnselectedTrackColor, DisabledTrackOpacity),
          disabled(DisabledUnselectedTrackOutlineColor, DisabledTrackOpacity),
          disabled(DisabledUnselectedIconColor, DisabledUnselectedIconOpacity) },
    };
}

auto switch_control(String label, bool checked, Action<void(bool)> on_change, SwitchOptions options,
                    source_location source) -> Element {
    return make_switch(label, checked, Some(rstd::move(on_change)), rstd::move(options), source);
}

auto switch_control(bool checked, SwitchOptions options, source_location source) -> Element {
    return make_switch(""_str, checked, {}, rstd::move(options), source);
}
} // namespace vui::material3
