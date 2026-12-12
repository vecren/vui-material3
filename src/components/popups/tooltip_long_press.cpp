module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.tooltip_long_press;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Scalar long_press_slop = 8;

struct TooltipHoldBinding {
    BindingGuard guard;
};

auto target_has_nearer_hold(UiDocument &document, const InputSnapshot &snapshot, UiId target, UiId anchor) -> bool {
    const auto role = NodeStateKey::of<TooltipHoldBinding>();
    for (auto node = snapshot.get(target); node && node->id != anchor;) {
        if (auto binding = document.state<TooltipHoldBinding>(node->id, role); binding && binding->guard.alive())
            return true;
        node = node->parent ? snapshot.get(*node->parent) : nullptr;
    }
    return false;
}

auto moved(Point start, Point position) -> bool {
    const auto x = position.x - start.x;
    const auto y = position.y - start.y;
    return x * x + y * y > long_press_slop * long_press_slop;
}

auto effect_error(InputError error) -> ComposeError {
    ComposeError result(ComposeStage::Effect);
    result.input = Some(InputError(error));
    return result;
}

auto motion_error(MotionError error) -> ComposeError {
    const auto cause = error == MotionError::Limit         ? UiError::Limit
                       : error == MotionError::Reentrant   ? UiError::Routing
                       : error == MotionError::Unavailable ? UiError::Cancelled
                                                           : UiError::InvalidValue;
    return ComposeError(ComposeStage::Effect, Some(UiError(cause)));
}
} // namespace

struct TooltipLongPress {
    enum class Phase { Pending,
                       ClaimQueued,
                       Held };
    struct Press {
        PointerKey pointer;
        SequenceId sequence;
        Point origin;
        Serial deadline;
        Phase phase { Phase::Pending };
    };

    UiSession &session;
    UiId anchor;
    NodeStateKey position;
    Action<void(TooltipHold)> changed;
    Weak<TooltipLongPress> receiver;
    MotionRegistration timer;
    ParticipantRegistration participant;
    Binding release;
    Option<Press> press;

    TooltipLongPress(UiSession &session, UiId anchor, NodeStateKey position, Action<void(TooltipHold)> changed)
        : session(session), anchor(anchor), position(position), changed(rstd::move(changed)) {}

    auto matches(PointerKey key, SequenceId sequence) const -> bool {
        return press && press->pointer == key && press->sequence == sequence;
    }

    void reset(TooltipHold reason = TooltipHold::Cancelled) {
        const auto held = press && press->phase == Phase::Held;
        press = None();
        if (held)
            changed(reason);
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        const auto key = context.pointer();
        const auto touch = input.pointer_kind == PointerKind::Touch;
        const auto primary_pen = input.pointer_kind == PointerKind::Pen && input.button == PointerButton::Primary;
        if (input.type == EventType::PointerDown) {
            if (matches(key, input.sequence))
                return {};
            if ((!touch && !primary_pen) || press)
                return InputDecision::reject();
            if (!HitTest::at_modifier(context.snapshot(), anchor, position, input.position))
                return InputDecision::reject();
            auto &document = session.document();
            if (target_has_nearer_hold(document, context.snapshot(), packet.target, anchor))
                return InputDecision::reject();
            const auto now = document.animation_sample_time().unwrap_or(Serial(0));
            const auto delay = session.input().long_press_timeout_ns();
            press = Some(Press { key, input.sequence, input.position, now + rstd::cmp::min(delay, ~Serial {} - now) });
            if (session.motion().request(timer.id).is_err()) {
                reset();
                return InputDecision::reject();
            }
            return {};
        }

        if (!matches(key, input.sequence))
            return InputDecision::reject();
        if (press->phase == Phase::Held)
            return {};
        if (input.type == EventType::PointerMove) {
            bool exceeded = moved(press->origin, input.position);
            for (const auto &sample : input.history)
                exceeded |= moved(press->origin, sample.position);
            if (!exceeded)
                return {};
        } else if (input.type != EventType::PointerUp || (!touch && !primary_pen)) {
            return {};
        }

        reset();
        return InputDecision::reject();
    }

    void cancel(InputContext &context, CancelReason) {
        if (press && press->pointer == context.pointer())
            reset();
    }

    void pointer_up(EventContext &context, const RoutedEvent &event) {
        const auto &input = event.input;
        if (matches({ input.device, input.pointer }, input.sequence) && press->phase == Phase::Held &&
            (input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary)) {
            context.prevent_default();
            context.stop_propagation();
            reset(TooltipHold::Released);
        }
    }

    auto claim(PointerKey key, SequenceId sequence) -> bool {
        if (!matches(key, sequence) || press->phase != Phase::ClaimQueued || !participant.binding.alive())
            return false;

        auto &input = session.input();
        const auto snapshot = input.snapshot();
        bool active {};
        for (const auto &contact : input.contacts())
            if (contact.key == key && contact.sequence == sequence && contact.active) {
                active = !moved(press->origin, contact.position) && snapshot &&
                         HitTest::at_modifier(*snapshot, anchor, position, contact.position);
                break;
            }
        if (!active || !input.pointer_available(anchor) || !input.arena().can_capture(key)) {
            reset();
            return false;
        }

        // A routed capture from the anchor's button leaves its pending arena candidates intact.
        auto acquired = input.transfer_input(participant.id, slice<PointerKey>::from_raw_parts(&key, usize(1)));
        if (!matches(key, sequence))
            return false;
        if (acquired.is_err() || input.captured(key.pointer, key.device) != Some(UiId(anchor))) {
            reset();
            return false;
        }
        press->phase = Phase::Held;
        changed(TooltipHold::Started);
        return true;
    }

    auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
        if (!press || press->phase != Phase::Pending)
            return Ok(MotionStatus::Idle);
        if (context.now_ns() < press->deadline) {
            rstd_try(context.request_tick(press->deadline));
            return Ok(MotionStatus::Running);
        }

        // The router must transfer outside the document's route scope held during sampling.
        const auto pending = *press;
        auto queued = session.defer_idle([weak = receiver.clone(), pending] {
            auto live = weak.upgrade();
            return live && live->get()->claim(pending.pointer, pending.sequence);
        });
        if (queued.is_err())
            reset();
        else
            press->phase = Phase::ClaimQueued;
        return Ok(MotionStatus::Idle);
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::InputParticipant, vui::material3::TooltipLongPress> : ImplBase<vui::material3::TooltipLongPress> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};

template <>
struct Impl<vui::MotionDriver, vui::material3::TooltipLongPress> : ImplBase<vui::material3::TooltipLongPress> {
    auto sample(vui::MotionContext &context, vui::FrameTiming timing) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context, timing);
    }
};
} // namespace rstd

namespace vui::material3 {
auto bind_tooltip_long_press(UiSession &session, UiId anchor, NodeStateKey position, Action<void(TooltipHold)> changed)
    -> ComposeResult<EffectLease> {
    auto state = rstd::rc::make_rc<TooltipLongPress>(session, anchor, position, rstd::move(changed));
    state.get()->receiver = state.downgrade();
    state.get()->timer = rstd_try(session.motion().bind(state.downgrade()), Err(motion_error(_e)));
    auto &input = session.input();
    state.get()->participant = rstd_try(input.arena().bind(anchor, state.downgrade()), Err(effect_error(_e)));
    state.get()->release = rstd_try(input.bind_on(anchor, EventType::PointerUp, state.downgrade(), [](TooltipLongPress &state, EventContext &context, const RoutedEvent &event) {
        state.pointer_up(context, event);
    }),
                                    Err(effect_error(_e)));
    auto &document = session.document();
    const auto role = NodeStateKey::of<TooltipHoldBinding>();
    auto binding = TooltipHoldBinding { state->participant.binding.guard() };
    if (auto previous = document.state<TooltipHoldBinding>(anchor, role))
        *previous = rstd::move(binding);
    else
        rstd_try(document.attach_state(anchor, rstd::move(binding), role),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([state = rstd::move(state)]() mutable {
        state.get()->reset();
    }));
}
} // namespace vui::material3
