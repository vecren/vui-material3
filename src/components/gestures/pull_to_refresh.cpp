module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.gestures.pull_to_refresh;
import :components.gestures.presentation;
import vui.controls;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using detail::GestureOffset;

constexpr Scalar indicator_size = 40;
constexpr Scalar pull_factor = .5;

struct PullRefreshState {
    GestureOffset pose;
    State<ProgressValue> progress;
    ClickAction refresh;
    Scalar threshold;
    bool enabled, refreshing;
    NodeRef indicator;
    Scalar distance {};
    Option<UiId> source;

    auto offset() const -> Scalar {
        const auto adjusted = distance * pull_factor;
        if (adjusted <= threshold)
            return adjusted;
        const auto tension = min(Scalar(2), adjusted / threshold - 1);
        return threshold * (1 + tension - tension * tension / 4);
    }

    auto publish(Scalar position) -> Result<empty, UiError> {
        const auto fraction = min(Scalar(1), max(Scalar(0), position / threshold));
        rstd_try(pose.publish(position - indicator_size, fraction));
        rstd_try(progress.set({ fraction }), Err(UiError::InvalidValue));
        return Ok(empty {});
    }

    auto offer(ScrollNestedPhase phase, const ScrollNestedOffer &offer) -> Point {
        if (!enabled || refreshing || (source && *source != offer.source))
            return {};
        const auto delta = offer.available.y;
        if (phase == ScrollNestedPhase::PreFling)
            return { 0, distance > 0 && delta < 0 ? delta : 0 };
        const bool stretch = phase == ScrollNestedPhase::PostScroll && delta < 0;
        const bool retract = phase == ScrollNestedPhase::PreScroll && delta > 0 && source;
        if (!stretch && !retract)
            return {};
        const auto before = distance;
        const auto next = max(Scalar(0), distance - delta);
        if (!finite(next))
            return {};
        distance = next;
        const auto position = offset();
        if (publish(position).is_err()) {
            distance = before;
            return {};
        }
        if (!source)
            source = Some(UiId(offer.source));
        pose.curve.snap(position, pose.now());
        return { 0, before - distance };
    }

    void finish(const ScrollNestedDragFinish &event) {
        if (!source || *source != event.source)
            return;
        const bool trigger =
            enabled && !refreshing && distance * pull_factor >= threshold && event.end == ScrollNestedDragEnd::Released;
        source = None();
        distance = 0;
        pose.settle(refreshing ? threshold : 0, pose.now());
        if (trigger)
            refresh();
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        rstd_try(publish(pose.curve.sample(now).value), Err(MotionError::Unavailable));
        if (!pose.curve.running(now))
            return Ok(MotionStatus::Idle);
        rstd_try(context.request_frame());
        return Ok(MotionStatus::Running);
    }

    auto attach(BehaviorContext &context, Weak<PullRefreshState> receiver) -> ComposeResult<EffectLease>;
};
}
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::PullRefreshState> : ImplBase<vui::material3::PullRefreshState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
auto PullRefreshState::attach(BehaviorContext &context, Weak<PullRefreshState> receiver) -> ComposeResult<EffectLease> {
    const auto visual = rstd_try(indicator.id());
    auto motion = rstd_try(context.session().motion().bind(receiver.clone()),
                           Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    rstd_try(pose.attach(context.session(), visual, rstd::move(motion)),
             Err(ComposeError(ComposeStage::Effect, Some(_e))));
    auto lease = EffectLease([receiver = receiver.clone()] {
        if (auto live = receiver.upgrade())
            live->get()->pose.detach();
    });
    const auto initial = refreshing ? threshold : 0;
    pose.curve.snap(initial, pose.now());
    rstd_try(publish(initial), Err(ComposeError(ComposeStage::Effect, Some(_e))));
    auto scroll_binding =
        rstd_try(ScrollView::on_nested_scroll(
                     context.document(),
                     context.target(),
                     [receiver = receiver.clone()](ScrollNestedPhase phase, const ScrollNestedOffer &offer) {
                         auto live = receiver.upgrade();
                         return live ? live->get()->offer(phase, offer) : Point {};
                     },
                     [receiver = receiver.clone()](const ScrollNestedDragFinish &event) {
                         if (auto live = receiver.upgrade())
                             live->get()->finish(event);
                     }),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([binding = rstd::move(scroll_binding), lease = rstd::move(lease)]() mutable {
        binding.disconnect();
        lease.close();
    }));
}

struct PullRefresh {
    using Node = PullRefreshState;
    NodeRef indicator;
    compose::State<ProgressValue> progress;
    ClickAction refresh;
    SpringSpec spring;
    Scalar threshold;
    bool enabled, refreshing;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { detail::GestureOffset { .spring = spring, .indicator = true },
                         progress,
                         refresh,
                         threshold,
                         enabled,
                         refreshing,
                         indicator });
    }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        const bool reset = state.threshold != threshold || state.refreshing != refreshing || !enabled;
        state.threshold = threshold;
        state.enabled = enabled;
        state.refreshing = refreshing;
        state.refresh = refresh;
        state.pose.spring = spring;
        state.indicator = indicator;
        if (reset && state.pose.session) {
            state.source = None();
            state.distance = 0;
            state.pose.settle(refreshing ? threshold : 0, state.pose.now());
        }
        return Ok(empty {});
    }
};
}

auto pull_to_refresh(PullToRefreshArgs args) -> Element {
    auto [refreshing, on_refresh, enabled, threshold, indicator_slot, content_slot] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    auto content = content_slot();
    require(finite(threshold) && threshold > 0, "invalid refresh threshold"_str, source);
    const auto theme = current_theme();
    auto progress = compose::state(ProgressValue {});
    auto indicator = compose::node();
    auto glyph = indicator_slot
                     ? indicator_slot->compose(compose::Key { "refresh-indicator-content"_str },
                                               PullToRefreshIndicatorScope { progress.value(), refreshing },
                                               source)
                     : circular_progress_indicator(
                           { .extent = Some(Scalar(20)),
                             .thickness = Some(Scalar(2)),
                             .live_value = refreshing ? state::Value<ProgressValue>() : progress.value() });
    auto center = compose::Stack { { rstd::move(glyph) }, source }.style(
        NodeStyleBuilder {}.vertical(Alignment::Center).horizontal(Alignment::Center).build());
    auto mark = compose::Stack { { rstd::move(center) }, source }
                    .style(NodeStyleBuilder {}
                               .width(indicator_size)
                               .height(indicator_size)
                               .radius(indicator_size / 2)
                               .background(theme.colors.surface_container_high)
                               .opacity(0)
                               .hit_test_visible(false)
                               .build())
                    .reference(indicator);
    return element(detail::GestureLayout { true }, elements({ rstd::move(content), rstd::move(mark) }), source)
        .style(NodeStyleBuilder {}.hit_self(false).build())
        .behavior(PullRefresh { indicator,
                                progress,
                                rstd::move(on_refresh),
                                theme.motion.fast_effects,
                                threshold,
                                enabled,
                                refreshing });
}
}
