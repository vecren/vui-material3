module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.navigation_drawer_swipe;

using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
auto DrawerDrag::progress() const -> Scalar {
    if (back_progress)
        return 1 - *back_progress;
    return min(Scalar(1), max(Scalar(0), (from_open ? 1 : 0) + travel / width));
}

struct DrawerSwipeContact {
    PointerKey pointer;
    Point start;
    bool captured {};
};

struct DrawerSwipeState {
    ClickAction request;
    Rc<DrawerDrag> drag;
    Scalar edge_width;
    bool opening, right_to_left, enabled;
    Option<compose::NodeRef> viewport;
    UiId target;
    UiSession *session {};
    Option<DrawerSwipeContact> contact;
    VelocityTracker velocity {};

    static constexpr Scalar threshold = 20;
    static constexpr Scalar velocity_threshold = 400;

    auto active() const -> bool { return enabled && !drag->back_progress && (opening || drag->ready); }

    auto leading(Scalar dx) const -> Scalar { return right_to_left ? -dx : dx; }

    auto at_edge(const InputSnapshot &snapshot, Point position) const -> bool {
        const auto transform = snapshot.local_to_surface(target);
        const auto inverse = transform ? transform->inverse() : None<Transform>();
        const auto *visual = snapshot.get(target);
        if (!inverse || !visual)
            return false;
        const auto local = inverse->map(position);
        const auto offset = right_to_left ? visual->layout_bounds.width - local.x : local.x;
        return offset >= 0 && offset <= edge_width;
    }

    auto reject() -> InputDecision {
        reset();
        return InputDecision::reject();
    }

    void wake() {
        if (drag->motion.value && session)
            (void)session->motion().request(drag->motion);
    }

    void reset() {
        if (!contact)
            return;
        if (contact->captured) {
            drag.get()->dragging = false;
            wake();
        }
        velocity.remove(contact->pointer);
        contact = None();
    }

    void update_progress(Point position) {
        auto &state = *drag.get();
        state.travel = leading(position.x - contact->start.x) + (opening ? -threshold : threshold);
        state.moved = true;
        wake();
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (input.type == EventType::PointerDown) {
            if (!active() || contact || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary) ||
                (opening && !at_edge(context.snapshot(), input.position)))
                return InputDecision::reject();
            contact = Some(DrawerSwipeContact { context.pointer(), input.position });
            velocity.add(input);
            return {};
        }
        if (!contact || contact->pointer != context.pointer())
            return InputDecision::reject();
        if (contact->captured)
            return {};
        if (!active())
            return reject();
        if (input.type == EventType::PointerMove) {
            velocity.add(input);
            const auto dy = input.position.y - contact->start.y;
            const auto movement = leading(input.position.x - contact->start.x);
            const auto dx = opening ? movement : -movement;
            if (dx <= -threshold || (__builtin_fabs(dy) >= threshold && __builtin_fabs(dy) > dx))
                return reject();
            if (dx > threshold)
                return InputDecision::accept();
        } else if (input.type == EventType::PointerUp || input.type == EventType::PointerCancel) {
            return reject();
        }
        return {};
    }

    void cancel(InputContext &context, CancelReason) {
        if (contact && contact->pointer == context.pointer())
            reset();
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        // A descendant losing its press to the arena sends a bubbling cancel first.
        if (event.target != target || event.current != target)
            return;
        const auto &input = event.input;
        if (!contact || contact->pointer != PointerKey { input.device, input.pointer })
            return;
        if (input.type == EventType::CaptureGained) {
            contact->captured = true;
            auto &state = *drag.get();
            state.from_open = !opening;
            state.dragging = true;
            update_progress(input.position);
            if (opening && !state.previewing) {
                state.previewing = true;
                (void)state.preview.set(true);
            }
            return;
        }
        if (input.type == EventType::PointerMove && contact->captured) {
            velocity.add(input);
            update_progress(input.position);
            context.prevent_default();
            context.stop_propagation();
        } else if (input.type == EventType::PointerUp && contact->captured &&
                   (input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary)) {
            velocity.add(input);
            update_progress(input.position);
            const auto speed = leading(velocity.velocity(contact->pointer).unwrap_or(Point {}).x);
            const auto settle_open = __builtin_fabs(speed) >= velocity_threshold ? speed > 0 : drag->progress() >= .5;
            const auto change = enabled && settle_open == opening;
            reset();
            context.prevent_default();
            context.stop_propagation();
            if (change)
                request();
        } else if (input.type == EventType::PointerCancel || input.type == EventType::CaptureLost) {
            reset();
        }
    }

    auto attach(compose::BehaviorContext &context, Weak<DrawerSwipeState> receiver) -> compose::ComposeResult<compose::EffectLease>;
};
}

namespace rstd {
template <>
struct Impl<vui::InputParticipant, vui::material3::DrawerSwipeState> : ImplBase<vui::material3::DrawerSwipeState> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};
}

namespace vui::material3 {
namespace {
auto swipe_error(InputError cause) -> compose::ComposeError {
    auto error = compose::ComposeError(compose::ComposeStage::Input);
    error.input = Some(cause);
    return error;
}
}

auto DrawerSwipeState::attach(compose::BehaviorContext &context, Weak<DrawerSwipeState> receiver)
    -> compose::ComposeResult<compose::EffectLease> {
    target = viewport ? rstd_try(viewport->id()) : context.target();
    session = &context.session();
    auto &input = context.session().input();
    auto participant = rstd_try(input.arena().bind(target, receiver.clone()), Err(swipe_error(_e)));
    Vec<Binding> bindings;
    bindings.push(rstd::move(participant.binding));
    if (viewport)
        for (auto event : { EventType::CaptureGained, EventType::CaptureLost, EventType::PointerCancel, EventType::PointerMove, EventType::PointerUp }) {
            auto binding = rstd_try(input.bind_on(target, event, receiver.clone(), [](DrawerSwipeState &state, auto &context, const auto &event) {
                state.handle(context, event);
            }),
                                    Err(swipe_error(_e)));
            bindings.push(rstd::move(binding));
        }
    return Ok(compose::EffectLease([bindings = rstd::move(bindings), receiver = rstd::move(receiver)]() mutable {
        if (auto live = receiver.upgrade())
            live->get()->reset();
        for (auto &binding : bindings)
            binding.disconnect();
    }));
}

namespace {
struct DrawerSwipe {
    using Node = DrawerSwipeState;
    Option<compose::NodeRef> viewport;
    Scalar edge_width;
    bool right_to_left, enabled;
    ClickAction request;
    Rc<DrawerDrag> drag;

    auto create() const -> compose::ComposeResult<Node> {
        auto target = viewport ? Some(compose::NodeRef(*viewport)) : None<compose::NodeRef>();
        return Ok(Node { request, drag.clone(), edge_width, bool(viewport), right_to_left, enabled, rstd::move(target) });
    }

    auto update(Node &state, compose::BehaviorContext &) const -> compose::ComposeResult<compose::ModifierChange> {
        if (!enabled || edge_width != state.edge_width || right_to_left != state.right_to_left ||
            drag.get() != state.drag.get())
            state.reset();
        state.edge_width = edge_width;
        state.right_to_left = right_to_left;
        state.enabled = enabled;
        state.drag = drag.clone();
        state.request = request;
        return Ok(compose::ModifierChange::None);
    }
};
}

auto drawer_swipe(compose::Element element, Option<compose::NodeRef> viewport, Scalar edge_width, bool right_to_left,
                  bool enabled, ClickAction request, Rc<DrawerDrag> drag) -> compose::Element {
    const auto key = viewport ? "drawer-swipe-open"_str : "drawer-swipe-close"_str;
    return rstd::move(element).behavior(compose::Key { key }, DrawerSwipe { rstd::move(viewport), edge_width, right_to_left, enabled, rstd::move(request), rstd::move(drag) });
}
}
