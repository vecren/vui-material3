module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.sheet_motion;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
auto SheetMotionFrame::publish(Scalar amount) -> Result<empty, UiError> {
    if (amount == value)
        return Ok(empty{});
    value = amount;
    if (session) {
        rstd_try(session->document().invalidate_layout(stage));
        if (scrim.valid())
            rstd_try(session->document().invalidate_paint(scrim));
    }
    return Ok(empty{});
}

auto SheetMotionFrame::drag_to(Scalar amount) -> Result<empty, UiError> {
    if (!session)
        return Ok(empty{});
    time = max(time, session->document().animation_sample_time().unwrap_or(time));
    dragging = true;
    spring.snap(amount, time);
    return publish(amount);
}

auto SheetMotionFrame::end_drag() -> Result<empty, UiError> {
    if (!session || !dragging)
        return Ok(empty{});
    dragging = false;
    rstd_try(session->motion().request(driver), Err(UiError::Routing));
    return Ok(empty{});
}

struct SheetMotionDriver {
    Rc<SheetMotionFrame> frame;
    compose::State<bool> retained;
    MotionScheme scheme;
    Scalar target;

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        auto &motion = *frame.get();
        motion.time = max(motion.time, context.now_ns());
        if (motion.dragging)
            return Ok(MotionStatus::Idle);
        motion.spring.retarget(target, motion.time, target == 0 ? scheme.fast_effects : scheme.default_spatial);
        const auto value = max(Scalar(0), motion.spring.sample(motion.time).value);
        rstd_try(motion.publish(value), Err(MotionError::Unavailable));
        if (!motion.spring.running(motion.time)) {
            if (target == 0)
                rstd_try(retained.set(false), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(motion.time + min(interval, ~Serial{} - motion.time)));
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::SheetMotionDriver> : ImplBase<vui::material3::SheetMotionDriver> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct AnimateSheet {
    using State = SheetMotionDriver;
    Rc<SheetMotionFrame> frame;
    compose::State<bool> retained;
    MotionScheme scheme;
    Scalar target;

    auto create() const -> State { return {frame.clone(), retained, scheme, target}; }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.target == target && state.scheme == scheme)
            return Ok(empty{});
        auto &motion = *state.frame.get();
        if (state.target != target)
            motion.dragging = false;
        state.target = target;
        state.scheme = scheme;
        if (motion.session)
            rstd_try(context.session().motion().request(motion.driver),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto registered = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                                   Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        state.frame.get()->session = &context.session();
        state.frame.get()->stage = context.target();
        state.frame.get()->driver = registered.id;
        return Ok(EffectLease([frame = frame.clone(), binding = rstd::move(registered.binding)]() mutable {
            binding.disconnect();
            frame.get()->dragging = false;
            frame.get()->session = nullptr;
        }));
    }
};

struct SheetScrim {
    using State = SheetScrim;
    Rc<SheetMotionFrame> frame;
    Color color;

    auto create() const -> State { return {frame.clone(), color}; }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (color != state.color) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state.color = color;
        }
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        const auto node = context.target();
        state.frame.get()->scrim = node;
        return EffectLease([frame = frame.clone(), node]() mutable {
            if (frame->scrim == node)
                frame.get()->scrim = {};
        });
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto amount = float(min(Scalar(1), frame->value));
        if (amount > 0 && color.a > 0) {
            auto &paint = context.paint();
            const auto size = paint.size();
            paint.canvas().fill(Shape::rectangle({0, 0, size.width, size.height}),
                                color.modulate({amount, amount, amount, amount}));
        }
        return Ok(empty{});
    }
};
}

auto sheet_transition(Scalar target, bool enter_from_hidden, ContentFor<const SheetTransition &> render,
                      source_location source) -> Element {
    const auto retained = compose::state(target > 0);
    const bool shown = compose::read(retained.value()).value();
    const auto initial = enter_from_hidden ? Scalar(0) : target;
    auto remembered = compose::remember<Rc<SheetMotionFrame>>([initial] {
        return rstd::rc::make_rc<SheetMotionFrame>(SheetMotionFrame{initial, SpringTransition(initial)});
    });
    if (target > 0 && !shown)
        compose::on_commit([retained](CommittedContext &) { return retained.set(true); });
    const SheetTransition transition{require(remembered.get())->clone(), retained, target > 0 || shown, target,
                                     compose::node()};
    return render.compose(compose::Key{"sheet-stage"_str}, transition, source);
}

auto with_sheet_motion(Element stage, const SheetTransition &transition, MotionScheme scheme) -> Element {
    return rstd::move(stage).behavior(
        compose::Key{"sheet-motion"_str},
        AnimateSheet{transition.frame.clone(), transition.retained, scheme, transition.target});
}

auto modal_sheet_overlay(Element stage, const SheetTransition &transition, Action<void(PopupCloseReason)> dismiss,
                         const SheetModalOptions &options, source_location source) -> Element {
    require(!options.scrim || options.scrim->valid(), "sheet scrim is invalid"_str, source);
    const auto fill =
        NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build();
    if (!transition.visible)
        return stack({}, source).style(fill);
    const auto theme = require(current_theme());
    const bool open = transition.target > 0;
    auto pane_focus = NodeRef(transition.default_focus);
    auto pane = with_sheet_motion(rstd::move(stage), transition, theme.motion).reference(pane_focus);
    if (!open) {
        const auto disabled = NodeStyleBuilder(pane.data().style).enabled(false).hit_test_visible(false).build();
        pane = with_semantics(rstd::move(pane).style(disabled), {.exclude_subtree = true});
    }
    pane = focus_group(rstd::move(pane));
    compose::PopupOptions popup_options;
    popup_options.backdrop = {0, 0, 0, 0};
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    if (open)
        popup_options.initial_focus =
            options.initial_focus ? Some(NodeRef(*options.initial_focus)) : Some(NodeRef(pane_focus));
    auto overlay = popup(
        rstd::move(pane),
        [open, dismiss](PopupCloseReason reason) {
            if (open)
                dismiss(reason);
        },
        rstd::move(popup_options), source);
    const auto opacity = tokens::ScrimTokens::ContainerOpacity;
    const auto color =
        options.scrim
            ? *options.scrim
            : theme.colors.get(tokens::ScrimTokens::ContainerColor).modulate({opacity, opacity, opacity, opacity});
    auto scrim = native(LayoutKind::Leaf)
                     .style(NodeStyleBuilder(fill).hit_test_visible(false).build())
                     .behavior(compose::Key{"sheet-scrim"_str}, SheetScrim{transition.frame.clone(), color});
    return stack({rstd::move(scrim), rstd::move(overlay)}, source).style(fill);
}
}
