module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.navigation_drawer_swipe;

using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
struct DrawerSwipeContact {
    PointerKey pointer;
    Point start;
    bool captured{};
};

struct DrawerSwipeState {
    ClickAction request;
    Rc<DrawerSwipeReadiness> readiness;
    Scalar edge_width;
    bool opening, right_to_left;
    UiId target;
    Option<DrawerSwipeContact> contact;

    static constexpr Scalar threshold = 20;

    auto active() const -> bool { return opening || (readiness && readiness->ready); }

    auto distance(Point point) const -> Scalar {
        const auto dx = point.x - contact->start.x;
        return opening != right_to_left ? dx : -dx;
    }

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
        contact = None();
        return InputDecision::reject();
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (!active())
            return reject();
        if (input.type == EventType::PointerDown) {
            if (contact || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary) ||
                (opening && !at_edge(context.snapshot(), input.position)))
                return InputDecision::reject();
            contact = Some(DrawerSwipeContact{context.pointer(), input.position});
            return {};
        }
        if (!contact || contact->pointer != context.pointer())
            return InputDecision::reject();
        if (contact->captured)
            return {};
        if (input.type == EventType::PointerMove) {
            const auto dy = input.position.y - contact->start.y;
            const auto dx = distance(input.position);
            if (dy >= threshold || dy <= -threshold || dx <= -threshold)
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
            contact = None();
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        // A descendant losing its press to the arena sends a bubbling cancel first.
        if (event.target != target || event.current != target)
            return;
        const auto &input = event.input;
        if (!contact || contact->pointer != PointerKey{input.device, input.pointer})
            return;
        if (input.type == EventType::CaptureGained) {
            contact->captured = true;
            return;
        }
        if (input.type == EventType::PointerUp && contact->captured &&
            (input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary)) {
            const bool accepted = active() && distance(input.position) > threshold;
            contact = None();
            context.prevent_default();
            context.stop_propagation();
            if (accepted)
                request();
        } else if (input.type == EventType::PointerCancel || input.type == EventType::CaptureLost) {
            contact = None();
        }
    }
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

struct DrawerSwipe {
    using State = DrawerSwipeState;
    Option<compose::NodeRef> viewport;
    Scalar edge_width;
    bool right_to_left;
    ClickAction request;
    Rc<DrawerSwipeReadiness> readiness;

    auto create() const -> State { return {request, readiness.clone(), edge_width, bool(viewport), right_to_left}; }

    void update(State &state, compose::BehaviorContext &) const {
        if (edge_width != state.edge_width || right_to_left != state.right_to_left ||
            readiness.get() != state.readiness.get())
            state.contact = None();
        state.edge_width = edge_width;
        state.right_to_left = right_to_left;
        state.readiness = readiness.clone();
        state.request = request;
    }

    auto attach(State &state, compose::BehaviorContext &context, Weak<State> receiver) const
        -> compose::ComposeResult<compose::EffectLease> {
        state.target = viewport ? rstd_try(viewport->id()) : context.target();
        auto &input = context.session().input();
        auto participant = rstd_try(input.arena().bind(state.target, receiver.clone()), Err(swipe_error(_e)));
        Vec<Binding> bindings;
        bindings.push(rstd::move(participant.binding));
        if (viewport)
            for (auto event : {EventType::CaptureGained, EventType::CaptureLost, EventType::PointerCancel,
                               EventType::PointerUp}) {
                auto binding = rstd_try(input.bind_on(state.target, event, receiver.clone(),
                    [](State &state, auto &context, const auto &event) { state.handle(context, event); }),
                    Err(swipe_error(_e)));
                bindings.push(rstd::move(binding));
            }
        return Ok(compose::EffectLease([bindings = rstd::move(bindings), receiver = rstd::move(receiver)]() mutable {
            if (auto live = receiver.upgrade())
                live->get()->contact = None();
            for (auto &binding : bindings)
                binding.disconnect();
        }));
    }
};
}

auto drawer_swipe(compose::Element element, Option<compose::NodeRef> viewport, Scalar edge_width, bool right_to_left,
                  ClickAction request, Rc<DrawerSwipeReadiness> readiness) -> compose::Element {
    // The external viewport is the closed drawer's event target, not the hidden overlay slot.
    const auto key = viewport ? "drawer-swipe-open"_str : "drawer-swipe-close"_str;
    return rstd::move(element).behavior(compose::Key{key}, DrawerSwipe{rstd::move(viewport), edge_width, right_to_left,
        rstd::move(request), rstd::move(readiness)});
}
}
