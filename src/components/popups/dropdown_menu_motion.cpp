module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.dropdown_menu_motion;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace vui::material3 {
namespace {
constexpr Scalar closed_scale = .8;

auto pivot(Scalar anchor_start, Scalar anchor_end, Scalar menu_start, Scalar length) -> Scalar {
    const auto menu_end = menu_start + length;
    if (menu_start >= anchor_end)
        return 0;
    if (menu_end <= anchor_start)
        return length;
    return (max(anchor_start, menu_start) + min(anchor_end, menu_end)) / 2 - menu_start;
}

auto menu_pivot(Rect anchor, Rect area, Size size, Point placement) -> Point {
    const auto x = min(max(placement.x, area.x), area.x + area.width - size.width);
    const auto y = min(max(placement.y, area.y), area.y + area.height - size.height);
    return {pivot(anchor.x, anchor.x + anchor.width, x, size.width),
            pivot(anchor.y, anchor.y + anchor.height, y, size.height)};
}

auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }
auto motion_error(MotionError error) -> ComposeError {
    switch (error) {
    case MotionError::Limit:
        return effect_error(UiError::Limit);
    case MotionError::Unavailable:
        return effect_error(UiError::Cancelled);
    case MotionError::Reentrant:
        return effect_error(UiError::Routing);
    default:
        return effect_error(UiError::InvalidValue);
    }
}
} // namespace

struct MenuReveal {
    State<bool> retained;
    Rc<Point> pivot;
    MotionScheme scheme;
    bool expanded, visible{};
    MotionId motion;
    UiId visual;
    PresentationLease presentation;
    SpringTransition scale{closed_scale}, opacity{0};

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        if (visible) {
            scale.retarget(expanded ? 1 : closed_scale, now, scheme.fast_spatial);
            opacity.retarget(expanded ? 1 : 0, now, scheme.fast_effects);
            const auto amount = scale.sample(now).value;
            const auto point = *pivot;
            PresentationBatch appearance;
            appearance.transform(visual, {amount, 0, 0, amount, point.x * (1 - amount), point.y * (1 - amount)});
            appearance.opacity(visual, min(Scalar(1), max(Scalar(0), opacity.sample(now).value)));
            rstd_try(context.write(presentation, appearance));
            if (scale.running(now) || opacity.running(now)) {
                constexpr Serial interval = 8'333'333;
                rstd_try(context.request_tick(now + min(interval, ~Serial{} - now)));
                return Ok(MotionStatus::Running);
            }
        }
        if (!expanded && retained.set(false).is_err())
            return Err(MotionError::Unavailable);
        return Ok(MotionStatus::Idle);
    }
};
} // namespace vui::material3

namespace rstd {
template <> struct Impl<vui::MotionDriver, vui::material3::MenuReveal> : ImplBase<vui::material3::MenuReveal> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
namespace {
struct AnimateMenu {
    using State = MenuReveal;
    compose::State<bool> retained;
    Rc<Point> pivot;
    MotionScheme scheme;
    bool expanded;
    NodeRef visual;

    auto create() const -> State { return {retained, pivot.clone(), scheme, expanded}; }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.expanded == expanded && state.scheme == scheme)
            return Ok(empty{});
        state.expanded = expanded;
        state.scheme = scheme;
        if (state.motion.value)
            rstd_try(context.session().motion().request(state.motion), Err(motion_error(_e)));
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto &document = context.document();
        auto &runtime = context.session().motion();
        state.visual = rstd_try(visual.id());
        const PropertyKey properties[]{{state.visual, PresentationProperty::Opacity},
                                       {state.visual, PresentationProperty::Transform}};
        state.presentation =
            rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                     Err(effect_error(_e)));
        auto binding = rstd_try(runtime.bind(receiver.clone()), Err(motion_error(_e)));
        state.motion = binding.id;
        const auto shell = context.target();
        auto geometry = rstd_try(document.on_geometry_changed(shell, shell,
                                                              [receiver = rstd::move(receiver),
                                                               &runtime](const Option<RelativeGeometry> &value) {
                                                                  auto live = receiver.upgrade();
                                                                  if (!live)
                                                                      return;
                                                                  auto &state = *live->get();
                                                                  const auto visible = value && value->visible &&
                                                                                       value->bounds.width > 0 &&
                                                                                       value->bounds.height > 0;
                                                                  if (visible == state.visible)
                                                                      return;
                                                                  state.visible = visible;
                                                                  if (visible || !state.expanded)
                                                                      (void)runtime.request(state.motion);
                                                              }),
                                 Err(effect_error(_e)));
        return Ok(EffectLease([driver = rstd::move(binding.binding), visibility = rstd::move(geometry)]() mutable {
            visibility.disconnect();
            driver.disconnect();
        }));
    }
};

} // namespace

auto animate_dropdown_menu(bool expanded, Element menu, Vec<Element> overlays, compose::PopupOptions options,
                           Action<void(PopupCloseReason)> on_dismiss_request, source_location source) -> Element {
    auto retained = compose::state(false);
    const auto shown = compose::read(retained.value()).value();
    if (!expanded && !shown)
        return native(LayoutKind::Leaf).style(NodeStyleBuilder{}.visible(false).hit_test_visible(false).build());
    if (!expanded)
        overlays.clear();
    if (expanded && !shown)
        compose::on_commit([retained](CommittedContext &) { return retained.set(true); });

    auto theme = vui::compose::require(current_theme());
    auto visual = compose::node();
    auto placement = compose::remember<Rc<Point>>([] { return make_rc<Point>(); });
    auto pivot = vui::compose::require(placement.get())->clone();
    auto placed = options;
    placed.placement->position = Action<Point(Rect, Rect, Size)>{
        [position = options.placement->position, pivot = pivot.clone()](Rect bounds, Rect area, Size size) mutable {
            const auto result = position(bounds, area, size);
            *pivot.get() = menu_pivot(bounds, area, size, result);
            return result;
        }};
    auto content = compose::Stack{menu}
                       .style(NodeStyleBuilder{}
                                  .horizontal(placed.placement->match_width ? Alignment::Stretch : Alignment::Start)
                                  .hit_self(false)
                                  .opacity(0)
                                  .transform({closed_scale, 0, 0, closed_scale, 0, 0})
                                  .build())
                       .reference(visual);
    auto animated = compose::Stack{rstd::move(content)}
                        .style(NodeStyleBuilder{}.hit_self(false).enabled(expanded).build())
                        .behavior(compose::Key{"menu-reveal"_str},
                                  AnimateMenu{retained, rstd::move(pivot), theme.motion, expanded, rstd::move(visual)});
    return popup_with_overlays(
        rstd::move(animated), rstd::move(overlays),
        [expanded, on_dismiss_request](PopupCloseReason reason) {
            if (expanded)
                on_dismiss_request(reason);
        },
        rstd::move(placed), source);
}
} // namespace vui::material3
