module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.sheet_motion;
import :components.popups.platform_back;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Serial scrim_duration = Serial(tokens::MotionTokens::DurationMedium1 * 1'000'000);
}

auto SheetMotionFrame::ScrimFade::running(Serial now) const -> bool {
    return from != target && now - min(now, since) < scrim_duration;
}

auto SheetMotionFrame::ScrimFade::sample(Serial now) const -> Scalar {
    if (!running(now))
        return target;
    const auto progress = Scalar(now - min(now, since)) / scrim_duration;
    return from + (target - from) * progress;
}

auto SheetMotionFrame::ScrimFade::retarget(Scalar opacity, Serial now) -> bool {
    if (target == opacity)
        return false;
    *this = { sample(now), opacity, now };
    return true;
}

auto SheetMotionFrame::scrim_opacity() const -> Scalar {
    return scrim_fade ? scrim_fade->sample(time) : min(Scalar(1), value);
}

auto SheetMotionFrame::publish(Scalar amount) -> Result<empty, UiError> {
    if (amount == value)
        return Ok(empty {});
    value = amount;
    if (session) {
        rstd_try(session->document().invalidate_layout(stage));
        if (!scrim_fade && scrim.valid())
            rstd_try(session->document().invalidate_paint(scrim));
    }
    return Ok(empty {});
}

auto SheetMotionFrame::drag_to(Scalar amount, Option<Scalar> scrim_target) -> Result<empty, UiError> {
    if (!session)
        return Ok(empty {});
    time = max(time, session->document().animation_sample_time().unwrap_or(time));
    dragging = true;
    spring.snap(amount, time);
    if (scrim_target && scrim_fade && scrim_fade->retarget(*scrim_target, time))
        rstd_try(session->motion().request(driver), Err(UiError::Routing));
    return publish(amount);
}

auto SheetMotionFrame::end_drag() -> Result<empty, UiError> {
    if (!session || !dragging)
        return Ok(empty {});
    dragging = false;
    rstd_try(session->motion().request(driver), Err(UiError::Routing));
    return Ok(empty {});
}

struct SheetMotionDriver {
    auto attach(BehaviorContext &context, Weak<SheetMotionDriver> receiver) -> ComposeResult<EffectLease>;
    Rc<SheetMotionFrame> frame;
    compose::State<bool> retained;
    SpringSpec spec;
    Scalar target;
    bool independent_scrim;
    Scalar published_scrim_opacity {};

    void configure_scrim() {
        auto &motion = *frame.get();
        if (independent_scrim && !motion.scrim_fade) {
            const auto opacity = motion.scrim_opacity();
            motion.scrim_fade = Some(SheetMotionFrame::ScrimFade { opacity, opacity });
        } else if (!independent_scrim) {
            motion.scrim_fade = None();
        }
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        auto &motion = *frame.get();
        motion.time = max(motion.time, context.now_ns());
        bool sheet_running = false, scrim_running = false;
        if (!motion.dragging) {
            motion.spring.retarget(target, motion.time, spec);
            const auto value = max(Scalar(0), motion.spring.sample(motion.time).value);
            rstd_try(motion.publish(value), Err(MotionError::Unavailable));
            // Overshoot past the hidden edge must not keep an invisible modal blocking input.
            if (target == 0 && value == 0)
                motion.spring.snap(0, motion.time);
            else
                sheet_running = motion.spring.running(motion.time);
            if (motion.scrim_fade)
                motion.scrim_fade->retarget(target == 0 ? 0 : 1, motion.time);
        }
        if (motion.scrim_fade) {
            scrim_running = motion.scrim_fade->running(motion.time);
            const auto opacity = motion.scrim_opacity();
            if (motion.scrim.valid() && opacity != published_scrim_opacity)
                rstd_try(context.invalidate_paint(motion.scrim));
            published_scrim_opacity = opacity;
        }
        if (!sheet_running && !scrim_running) {
            if (!motion.dragging && target == 0)
                rstd_try(retained.set(false), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(motion.time + min(interval, ~Serial {} - motion.time)));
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
auto SheetMotionDriver::attach(BehaviorContext &context, Weak<SheetMotionDriver> receiver) -> ComposeResult<EffectLease> {
    auto registered = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                               Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    frame.get()->session = &context.session();
    frame.get()->stage = context.target();
    frame.get()->driver = registered.id;
    configure_scrim();
    return Ok(EffectLease([frame = frame.clone(), binding = rstd::move(registered.binding)]() mutable {
        binding.disconnect();
        frame.get()->dragging = false;
        frame.get()->back_from = None();
        frame.get()->session = nullptr;
    }));
}

namespace {
struct AnimateSheet {
    using Node = SheetMotionDriver;
    Rc<SheetMotionFrame> frame;
    compose::State<bool> retained;
    SpringSpec spec;
    Scalar target;
    bool independent_scrim;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { frame.clone(), retained, spec, target, independent_scrim });
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        auto &motion = *state.frame.get();
        state.independent_scrim = independent_scrim;
        if (state.target == target && state.spec == spec && independent_scrim == bool(motion.scrim_fade))
            return Ok(empty {});
        state.configure_scrim();
        if (motion.scrim.valid())
            rstd_try(context.document().invalidate_paint(motion.scrim),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
        if (state.target != target) {
            motion.dragging = false;
            motion.back_from = None();
        }
        state.target = target;
        state.spec = spec;
        if (motion.session)
            rstd_try(context.session().motion().request(motion.driver),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty {});
    }
};
}

struct [[pmacro::derive("rstd::PartialEq")]] SheetScrim {
    using Node = SheetScrim;
    [[pmacro::helper("rstd::PartialEq", skip)]]
    Rc<SheetMotionFrame> frame;
    Color color;

    auto create() const -> ComposeResult<Node> { return Ok(Node { frame.clone(), color }); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state.color = color;
        return Ok(empty {});
    }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        const auto node = context.target();
        frame.get()->scrim = node;
        return Ok(EffectLease([frame = frame.clone(), node]() mutable {
            if (frame->scrim == node)
                frame.get()->scrim = {};
        }));
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto amount = float(frame->scrim_opacity());
        if (amount > 0 && color.a > 0) {
            auto &paint = context.paint();
            const auto size = paint.size();
            paint.canvas().fill(Shape::rectangle({ 0, 0, size.width, size.height }),
                                color.modulate({ amount, amount, amount, amount }));
        }
        return Ok(empty {});
    }
};

auto sheet_transition(Scalar target, bool enter_from_hidden, ContentFor<const SheetTransition &> render,
                      source_location source, MotionRole hide_motion) -> Element {
    const auto retained = compose::state(target > 0);
    const bool shown = retained.get();
    const auto initial = enter_from_hidden ? Scalar(0) : target;
    auto frame = compose::remember([initial] {
        return rstd::rc::make_rc<SheetMotionFrame>(SheetMotionFrame { initial, SpringTransition(initial) });
    });
    if (target > 0 && !shown)
        compose::on_commit([retained](CommittedContext &) {
            return retained.set(true);
        });
    const auto motion = target == 0 ? hide_motion : MotionRole::DefaultSpatial;
    const SheetTransition transition { rstd::move(frame), retained, target > 0 || shown, target, motion };
    return render.compose(compose::Key { "sheet-stage"_str }, transition, source);
}

auto with_sheet_motion(Element stage, const SheetTransition &transition, MotionScheme scheme, bool independent_scrim)
    -> Element {
    const auto spec = scheme.get(transition.motion);
    return rstd::move(stage).behavior(
        AnimateSheet { transition.frame.clone(), transition.retained, spec, transition.target, independent_scrim });
}

auto SheetTransition::stage_style(bool modal) const -> NodeStyle {
    const bool interactive = !modal || target > 0;
    return NodeStyleBuilder {}
        .horizontal(Alignment::Stretch)
        .vertical(Alignment::Stretch)
        .hit_self(false)
        .enabled(interactive)
        .hit_test_visible(interactive)
        .build();
}

auto modal_sheet_overlay(Element stage, const SheetTransition &transition, Action<void(PopupCloseReason)> dismiss,
                         const SheetModalOptions &options, source_location source, bool independent_scrim,
                         Option<Action<Scalar()>> back_target) -> Element {
    require(!options.scrim || options.scrim->valid(), "sheet scrim is invalid"_str, source);
    const auto fill =
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build();
    if (!transition.visible)
        return compose::Stack { {}, source }.style(fill);
    const auto theme = current_theme();
    const bool open = transition.target > 0;
    auto pane_focus = compose::node();
    auto pane = with_sheet_motion(rstd::move(stage), transition, theme.motion, independent_scrim).reference(pane_focus);
    if (open && options.predictive_back && options.escape != EscapePolicy::Ignore) {
        const auto target = back_target ? *back_target : Action<Scalar()> { [] {
            return Scalar(0);
        } };
        pane = with_platform_back(rstd::move(pane), PlatformBackHandler { [frame = transition.frame.clone(), target, dismiss](const PlatformBackGesture &event) mutable {
                                      auto &motion = *frame.get();
                                      if (!motion.session)
                                          return false;
                                      if (event.phase == PlatformBackPhase::Begin) {
                                          if (motion.dragging)
                                              return false;
                                          motion.back_from = Some(Scalar(motion.value));
                                          motion.back_to = min(motion.value, target());
                                          return motion.drag_to(motion.value).is_ok();
                                      }
                                      if (!motion.back_from)
                                          return false;
                                      if (event.phase == PlatformBackPhase::Progress)
                                          return motion.drag_to(*motion.back_from + (motion.back_to - *motion.back_from) * event.progress).is_ok();
                                      motion.back_from = None();
                                      (void)motion.end_drag();
                                      if (event.phase == PlatformBackPhase::Commit)
                                          dismiss(PopupCloseReason::SystemBack);
                                      return true;
                                  } });
    }
    if (!open)
        pane = with_semantics(rstd::move(pane), { .exclude_subtree = true });
    pane = focus_group(rstd::move(pane));
    compose::PopupOptions popup_options;
    popup_options.backdrop = { 0, 0, 0, 0 };
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    if (open && options.initial_focus)
        popup_options.initial_focus = Some(NodeRef(*options.initial_focus));
    else if (open && options.focus_first_item)
        popup_options.initial_focus = Some(NodeRef(pane_focus));
    Vec<Element> overlays;
    if (open && options.overlay_content)
        overlays.push(options.overlay_content->compose(compose::Key { "sheet-overlay"_str }, source));
    auto overlay = popup_with_overlays(
        rstd::move(pane),
        rstd::move(overlays),
        [open, dismiss](PopupCloseReason reason) {
            if (open)
                dismiss(reason);
        },
        rstd::move(popup_options),
        source);
    const auto opacity = tokens::ScrimTokens::ContainerOpacity;
    const auto color =
        options.scrim
            ? *options.scrim
            : theme.colors.get(tokens::ScrimTokens::ContainerColor).modulate({ opacity, opacity, opacity, opacity });
    auto scrim = native(LayoutKind::Leaf)
                     .style(NodeStyleBuilder(fill).hit_test_visible(false).build())
                     .behavior(SheetScrim { transition.frame.clone(), color });
    return compose::Stack { { rstd::move(scrim), rstd::move(overlay) }, source }.style(fill);
}
}
