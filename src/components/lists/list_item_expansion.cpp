module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.lists.list_item_expansion;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
struct ListExpansionMotionState {
    Rc<Scalar> progress;
    compose::State<bool> mounted;
    SpringTransition spring;
    MotionRegistration binding;
    UiDocument *document{};
    UiId node;
    Serial time{};

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        const auto amount = min(Scalar(1), max(Scalar(0), spring.sample(time).value));
        if (amount != *progress) {
            *progress.get() = amount;
            rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        }
        if (!spring.running(time)) {
            if (spring.target() == 0)
                rstd_try(mounted.set(false), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(time + min(interval, ~Serial{} - time)));
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::ListExpansionMotionState>
    : ImplBase<vui::material3::ListExpansionMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct ListExpansionMotion {
    using State = ListExpansionMotionState;
    Rc<Scalar> progress;
    compose::State<bool> mounted;
    SpringSpec motion;
    bool expanded;

    auto create() const -> State { return {progress.clone(), mounted, SpringTransition(expanded ? 1 : 0)}; }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        state.binding = rstd_try(context.session().motion().bind(receiver),
                                 Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        state.document = &context.document();
        state.node = context.target();
        return Ok(EffectLease([receiver] {
            if (auto value = receiver.upgrade())
                value->get()->binding.binding.disconnect();
        }));
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (!state.document)
            return Ok(empty{});
        const auto time = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
        if (!state.spring.retarget(expanded ? 1 : 0, time, motion))
            return Ok(empty{});
        if (expanded)
            rstd_try(mounted.set(true));
        state.time = time;
        rstd_try(context.session().motion().request(state.binding.id),
                 Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty{});
    }
};

struct ListExpansionLayout {
    Rc<Scalar> progress;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (context.child_count() == usize())
            return Ok(Size{limits.min_width, limits.min_height});
        const auto content =
            rstd_try(context.measure_child(usize(), {limits.max_width, limits.max_height, limits.min_width, 0}));
        return Ok(Size{content.width, max(limits.min_height, content.height * *progress)});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (context.child_count() == usize())
            return context.set_clip({});
        const auto content = rstd_try(context.desired_child(usize()));
        const auto y = min(Scalar(0), size.height - content.height);
        rstd_try(context.arrange_child(usize(), {0, y, size.width, content.height}));
        const bool clipped = size.height < content.height;
        return context.set_clip({clipped, Shape::rectangle({0, 0, size.width, size.height})});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};
}

auto list_item_expansion(bool expanded, Content content, source_location source) -> Element {
    const auto mounted = compose::state(expanded);
    const bool retained = compose::read(mounted.value()).value();
    const auto progress = require(remember<Rc<Scalar>>([expanded] {
                                      return rstd::rc::make_rc<Scalar>(expanded ? Scalar(1) : Scalar(0));
                                  }).get())
                              ->clone();
    const auto theme = require(current_theme());
    Vec<Element> children;
    if (expanded || retained) {
        auto body = stack({content.compose(compose::Key{"list-expansion-content"_str}, source)}, source)
                        .style(NodeStyleBuilder{}
                                   .horizontal(Alignment::Stretch)
                                   .hit_self(false)
                                   .enabled(expanded)
                                   .hit_test_visible(expanded)
                                   .build());
        children.push(expanded ? rstd::move(body) : with_semantics(rstd::move(body), {.exclude_subtree = true}));
    }
    return element(ListExpansionLayout{progress.clone()}, rstd::move(children), source)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build())
        .behavior(compose::Key{"list-expansion-motion"_str},
                  ListExpansionMotion{progress.clone(), mounted, theme.motion.fast_spatial, expanded});
}
}
