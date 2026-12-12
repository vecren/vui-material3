module;
#include <rstd/macro.hpp>

module vui.material3;
import rstd;
import :components.gestures.swipe_to_dismiss;
import :components.gestures.presentation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Scalar touch_slop = 8;

auto swipe_input_error(InputError cause) -> ComposeError {
    auto error = ComposeError(ComposeStage::Input);
    error.input = Some(cause);
    return error;
}

struct SwipeDismissState {
    struct Contact {
        PointerKey key;
        Point start;
        Scalar origin {}, width {};
        bool captured {};
    };

    detail::GestureOffset pose;
    Action<void(SwipeDismissDirection)> dismissed;
    SwipeDismissOptions options;
    NodeRef surface;
    UiId root;
    Option<Contact> contact;
    VelocityTracker velocity {};
    Option<SwipeDismissDirection> pending;

    auto direction(Scalar physical) const -> SwipeDismissDirection {
        return ((physical > 0) != options.right_to_left) ? SwipeDismissDirection::StartToEnd
                                                         : SwipeDismissDirection::EndToStart;
    }

    auto allows(Scalar physical) const -> bool {
        return direction(physical) == SwipeDismissDirection::StartToEnd ? options.start_to_end : options.end_to_start;
    }

    void clear_contact() {
        if (!contact)
            return;
        velocity.remove(contact->key);
        contact = None();
    }

    void cancel() {
        if (pose.session && (pending || (contact && contact->captured)))
            pose.settle(0, pose.now());
        pending = None();
        clear_contact();
    }

    auto reject() -> InputDecision {
        clear_contact();
        return InputDecision::reject();
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        if (!options.enabled || pending)
            return InputDecision::reject();
        const auto &input = packet.input;
        const auto transform = context.snapshot().local_to_surface(root);
        const auto inverse = transform ? transform->inverse() : None<Transform>();
        if (!inverse)
            return InputDecision::reject();
        const auto position = inverse->map(input.position);
        if (input.type == EventType::PointerDown) {
            if (contact || (!options.start_to_end && !options.end_to_start) ||
                (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary))
                return InputDecision::reject();
            contact = Some(Contact { context.pointer(), position });
            return {};
        }
        if (!contact || contact->key != context.pointer())
            return InputDecision::reject();
        if (contact->captured)
            return {};
        if (input.type == EventType::PointerMove) {
            const auto dx = position.x - contact->start.x;
            const auto dy = rstd::f64(position.y - contact->start.y).abs().to_primitive();
            const auto across = rstd::f64(dx).abs().to_primitive();
            if ((dy >= touch_slop && dy > across) || (across >= touch_slop && !allows(dx)))
                return reject();
            if (across >= touch_slop)
                return InputDecision::accept();
        }
        if (input.type == EventType::PointerUp || input.type == EventType::PointerCancel)
            return reject();
        return {};
    }

    void cancel(InputContext &context, CancelReason) {
        if (contact && contact->key == context.pointer())
            cancel();
    }

    auto track(const RoutedEvent &event, Scalar width) -> Scalar {
        auto sample = event.input;
        sample.position = event.local;
        sample.history = {};
        velocity.add(sample);
        const auto moved = event.local.x - contact->start.x + contact->origin;
        return allows(moved) ? max(-width, min(width, moved)) : Scalar(0);
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        if (event.target != root || event.current != root || !contact ||
            contact->key != PointerKey { event.input.device, event.input.pointer })
            return;
        const auto now = pose.now();
        if (event.input.type == EventType::CaptureGained) {
            const auto *visual = context.visual(root);
            if (!visual || visual->layout_bounds.width <= 0) {
                clear_contact();
                return;
            }
            contact->width = visual->layout_bounds.width;
            contact->origin = pose.curve.sample(now).value;
            const auto delta = event.local.x - contact->start.x;
            contact->start.x += delta >= 0 ? touch_slop : -touch_slop;
            contact->captured = true;
        } else if (event.input.type == EventType::PointerCancel || event.input.type == EventType::CaptureLost) {
            cancel();
            return;
        }
        if (!contact->captured ||
            (event.input.type != EventType::CaptureGained && event.input.type != EventType::PointerMove &&
             event.input.type != EventType::PointerUp))
            return;
        const auto width = contact->width;
        const auto position = track(event, width);
        pose.curve.snap(position, now);
        (void)pose.publish(position);
        context.prevent_default();
        context.stop_propagation();
        if (event.input.type != EventType::PointerUp)
            return;
        const auto speed = velocity.velocity(contact->key).unwrap_or(Point {}).x;
        const bool fling = rstd::f64(speed).abs().to_primitive() >= options.velocity_threshold;
        const bool forward = direction(speed) == direction(position);
        const bool far_enough = rstd::f64(position).abs().to_primitive() >= min(options.threshold, width);
        const bool dismiss = options.enabled && position != 0 && (fling ? forward : far_enough);
        clear_contact();
        if (dismiss)
            pending = Some(direction(position));
        pose.settle(dismiss ? (position > 0 ? width : -width) : 0, now);
        if (dismiss)
            (void)pose.session->motion().request(pose.driver.id);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        rstd_try(pose.publish(pose.curve.sample(now).value), Err(MotionError::Unavailable));
        if (!pose.curve.running(now)) {
            if (!pending)
                return Ok(MotionStatus::Idle);
            const auto completed = pending.unwrap();
            pending = None();
            pose.curve.retarget(0, now, pose.spring);
            dismissed(completed);
        }
        rstd_try(context.request_frame());
        return Ok(MotionStatus::Running);
    }

    auto attach(BehaviorContext &context, Weak<SwipeDismissState> receiver) -> ComposeResult<EffectLease>;
};
}
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::SwipeDismissState> : ImplBase<vui::material3::SwipeDismissState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::InputParticipant, vui::material3::SwipeDismissState> : ImplBase<vui::material3::SwipeDismissState> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};
}

namespace vui::material3 {
namespace {
auto SwipeDismissState::attach(BehaviorContext &context, Weak<SwipeDismissState> receiver) -> ComposeResult<EffectLease> {
    root = context.target();
    const auto visual = rstd_try(surface.id());
    auto motion = rstd_try(context.session().motion().bind(receiver.clone()),
                           Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    rstd_try(pose.attach(context.session(), visual, rstd::move(motion)),
             Err(ComposeError(ComposeStage::Effect, Some(_e))));
    auto lease = EffectLease([receiver = receiver.clone()] {
        if (auto live = receiver.upgrade()) {
            live->get()->clear_contact();
            live->get()->pose.detach();
        }
    });
    auto &input = context.session().input();
    auto participant = rstd_try(input.arena().bind(root, receiver.clone()), Err(swipe_input_error(_e)));
    Vec<Binding> bindings;
    bindings.push(rstd::move(participant.binding));
    for (auto event : { EventType::CaptureGained, EventType::CaptureLost, EventType::PointerCancel, EventType::PointerMove, EventType::PointerUp }) {
        auto binding = rstd_try(
            input.bind_on(root, event, receiver.clone(), [](SwipeDismissState &state, auto &context, const auto &event) {
                state.handle(context, event);
            }),
            Err(swipe_input_error(_e)));
        bindings.push(rstd::move(binding));
    }
    return Ok(EffectLease([bindings = rstd::move(bindings), lease = rstd::move(lease)]() mutable {
        for (auto &binding : bindings)
            binding.disconnect();
        lease.close();
    }));
}

struct SwipeDismiss {
    using Node = SwipeDismissState;
    NodeRef surface;
    Action<void(SwipeDismissDirection)> dismissed;
    SwipeDismissOptions options;
    SpringSpec spring;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { detail::GestureOffset { .spring = spring }, dismissed, options, surface });
    }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        if (!options.enabled || state.options.right_to_left != options.right_to_left ||
            state.options.start_to_end != options.start_to_end || state.options.end_to_start != options.end_to_start)
            state.cancel();
        state.options = options;
        state.dismissed = dismissed;
        state.pose.spring = spring;
        state.surface = surface;
        return Ok(empty {});
    }
};
}

auto swipe_to_dismiss(SwipeToDismissArgs args) -> Element {
    auto [on_dismiss, options, backdrop_slot, content_slot] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    auto content = content_slot();
    auto background = backdrop_slot();
    require(finite(options.threshold) && options.threshold > 0 && finite(options.velocity_threshold) &&
                options.velocity_threshold > 0,
            "invalid swipe threshold"_str,
            source);
    const auto theme = current_theme();
    auto surface = compose::node();
    auto foreground = compose::Stack { { rstd::move(content) }, source }.reference(surface);
    auto backdrop = compose::Stack { { rstd::move(background) }, source }.hit_test_visible(false);
    backdrop = with_semantics(rstd::move(backdrop), { .exclude_subtree = true });
    return element(detail::GestureLayout { false }, elements({ rstd::move(backdrop), rstd::move(foreground) }), source)
        .behavior(
            SwipeDismiss { surface, rstd::move(on_dismiss), options, theme.motion.fast_spatial });
}
}
