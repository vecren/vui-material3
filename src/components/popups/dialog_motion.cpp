module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.dialog_motion;
import :styles.motion;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::rc::Weak;
using rstd::cmp::min;

namespace vui::material3 {
struct DialogReveal {
    State<bool> retained;
    NodeRef pane;
    Color scrim;
    bool open, scale_panel;
    UiId root, visual;
    MotionId motion;
    PresentationLease presentation;
    Option<Size> size;
    bool target {}, running {};
    Serial since {};
    MotionTransitionSample from { .opacity = 0, .scale = .8 };

    auto attach(BehaviorContext &context, Weak<DialogReveal> receiver) -> ComposeResult<EffectLease>;

    auto value(Serial now) const -> MotionTransitionSample {
        if (!running)
            return from;
        const auto duration = MotionTransitionSpec {}.duration(target);
        const auto elapsed = min(now - since, duration);
        const auto easing = target ? MotionEasing::EmphasizedDecelerate : MotionEasing::EmphasizedAccelerate;
        const auto progress = motion_easing(easing, Scalar(elapsed) / Scalar(duration));
        const auto opacity = target ? 1 : 0;
        return { .opacity = from.opacity + (opacity - from.opacity) * progress,
                 .scale = target ? from.scale + (1 - from.scale) * progress : from.scale };
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        if (size) {
            if (target != open) {
                from = value(now);
                target = open;
                since = now;
                running = true;
            }
            const auto sampled = value(now);
            const auto scale = scale_panel ? sampled.scale : Scalar(1);
            const auto alpha = float(sampled.opacity);
            PresentationBatch appearance;
            appearance.opacity(visual, sampled.opacity);
            appearance.transform(visual, { scale, 0, 0, scale, size->width * (1 - scale) / 2, size->height * (1 - scale) / 2 });
            appearance.background(root, scrim.modulate({ alpha, alpha, alpha, alpha }));
            rstd_try(context.write(presentation, appearance));
            if (running && now - since < MotionTransitionSpec {}.duration(target)) {
                constexpr Serial interval = 8'333'333;
                rstd_try(context.request_tick(now + min(interval, ~Serial {} - now)));
                return Ok(MotionStatus::Running);
            }
            from = sampled;
            running = false;
        }
        if (!open)
            rstd_try(retained.set(false), Err(MotionError::Unavailable));
        return Ok(MotionStatus::Idle);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::DialogReveal> : ImplBase<vui::material3::DialogReveal> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
auto DialogReveal::attach(BehaviorContext &context, Weak<DialogReveal> receiver) -> ComposeResult<EffectLease> {
    auto &document = context.document();
    auto &runtime = context.session().motion();
    root = context.target();
    visual = rstd_try(pane.id());
    const PropertyKey properties[] { { root, PresentationProperty::Background },
                                     { visual, PresentationProperty::Opacity },
                                     { visual, PresentationProperty::Transform } };
    presentation =
        rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    auto driver = rstd_try(runtime.bind(receiver.clone()), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    motion = driver.id;
    auto geometry = rstd_try(document.on_geometry_changed(visual, visual, [receiver = rstd::move(receiver), &runtime](const Option<RelativeGeometry> &value) {
        if (auto live = receiver.upgrade()) {
            auto &state = *live->get();
            const auto size = value && value->visible && value->bounds.width > 0 && value->bounds.height > 0
                                  ? Some(Size { value->bounds.width, value->bounds.height })
                                  : None<Size>();
            if (size != state.size) {
                state.size = size;
                (void)runtime.request(state.motion);
            }
        }
    }),
                             Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([binding = rstd::move(driver.binding), geometry = rstd::move(geometry)]() mutable {
        geometry.disconnect();
        binding.disconnect();
    }));
}

namespace {
struct AnimateDialog {
    using Node = DialogReveal;
    State<bool> retained;
    NodeRef pane;
    Color scrim;
    bool open, scale_panel;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { .retained = retained, .pane = pane, .scrim = scrim, .open = open, .scale_panel = scale_panel });
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.open == open && state.scrim == scrim && state.scale_panel == scale_panel)
            return Ok(empty {});
        state.open = open;
        state.scrim = scrim;
        state.scale_panel = scale_panel;
        if (state.motion.value)
            rstd_try(context.session().motion().request(state.motion), Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty {});
    }
};
}

auto remember_dialog_presentation(bool open) -> Option<DialogPresentation> {
    const auto retained = compose::state(open);
    const auto shown = retained.get();
    if (!open && !shown)
        return None();
    if (open && !shown)
        compose::on_commit([retained](CommittedContext &) {
            return retained.set(true);
        });
    // The panel reference expires when the retained exit finishes.
    return Some(DialogPresentation { retained, compose::node(), open });
}

auto animate_dialog(DialogPresentation presentation, bool scale_panel, Element panel, Vec<Element> overlays,
                    Action<ComposeResult<empty>(PopupCloseReason)> dismiss, compose::PopupOptions options,
                    source_location source) -> Element {
    const auto open = presentation.open;
    if (!open) {
        panel = with_semantics(rstd::move(panel), { .exclude_subtree = true });
        overlays.clear();
    }
    const auto scrim = options.backdrop;
    options.backdrop = { 0, 0, 0, 0 };
    return popup_with_overlays(rstd::move(panel), rstd::move(overlays), [open, dismiss](PopupCloseReason reason) -> ComposeResult<empty> {
               return open ? dismiss(reason) : ComposeResult<empty>(Ok(empty {}));
           },
                               rstd::move(options),
                               source)
        .behavior(AnimateDialog { presentation.retained, rstd::move(presentation.visual), scrim, open, scale_panel });
}
}
