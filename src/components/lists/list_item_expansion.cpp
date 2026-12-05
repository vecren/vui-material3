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
    Option<Serial> duration_ns;
    Scalar from, target;
    Serial started {};
    MotionRegistration binding;
    UiDocument *document {};
    UiId node;
    Serial time {};

    auto amount_at(Serial now) const -> Scalar {
        if (!duration_ns)
            return min(Scalar(1), max(Scalar(0), spring.sample(now).value));
        const auto elapsed = now - started;
        if (elapsed >= *duration_ns)
            return target;
        return from + (target - from) * (Scalar(elapsed) / Scalar(*duration_ns));
    }

    auto retarget(Scalar next, Serial now, SpringSpec spec, Option<Serial> duration) -> bool {
        if (duration) {
            if (next == target && duration == duration_ns)
                return false;
            from = amount_at(now);
            started = now;
        } else {
            if (duration_ns)
                spring.snap(amount_at(now), now);
            if (!spring.retarget(next, now, spec) && !duration_ns)
                return false;
        }
        target = next;
        duration_ns = duration;
        time = now;
        return true;
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        const auto amount = amount_at(time);
        if (amount != *progress) {
            *progress.get() = amount;
            rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        }
        const auto remaining = duration_ns ? *duration_ns - min(*duration_ns, time - started) : Serial {};
        const bool running = duration_ns ? from != target && remaining != 0 : spring.running(time);
        if (!running) {
            if (target == 0)
                rstd_try(mounted.set(false), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        constexpr Serial interval = 8'333'333;
        const auto delay = duration_ns ? min(interval, remaining) : interval;
        rstd_try(context.request_tick(time + min(delay, ~Serial {} - time)));
        return Ok(MotionStatus::Running);
    }

    auto attach(BehaviorContext &context, Weak<ListExpansionMotionState> receiver) -> ComposeResult<EffectLease>;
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
auto ListExpansionMotionState::attach(BehaviorContext &context, Weak<ListExpansionMotionState> receiver)
    -> ComposeResult<EffectLease> {
    binding = rstd_try(context.session().motion().bind(receiver),
                       Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    document = &context.document();
    node = context.target();
    return Ok(EffectLease([receiver] {
        if (auto value = receiver.upgrade())
            value->get()->binding.binding.disconnect();
    }));
}

namespace {
struct ListExpansionMotion {
    using Node = ListExpansionMotionState;
    Rc<Scalar> progress;
    compose::State<bool> mounted;
    SpringSpec motion;
    Option<Serial> duration_ns;
    bool expanded;

    auto create() const -> ComposeResult<Node> {
        const Scalar initial = expanded ? 1 : 0;
        return Ok(Node { progress.clone(), mounted, SpringTransition(initial), duration_ns, initial, initial });
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        if (!state.document)
            return Ok(ModifierChange::None);
        const auto time = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
        if (!state.retarget(expanded ? 1 : 0, time, motion, duration_ns))
            return Ok(ModifierChange::None);
        if (expanded)
            rstd_try(mounted.set(true));
        rstd_try(context.session().motion().request(state.binding.id),
                 Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(ModifierChange::None);
    }
};

struct ListExpansionLayout {
    Rc<Scalar> progress;
    Alignment alignment;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (context.child_count() == usize())
            return Ok(Size { limits.min_width, limits.min_height });
        const auto content =
            rstd_try(context.measure_child(usize(), { limits.max_width, limits.max_height, limits.min_width, 0 }));
        return Ok(Size { content.width, max(limits.min_height, content.height * *progress) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (context.child_count() == usize())
            return context.set_clip({});
        const auto content = rstd_try(context.desired_child(usize()));
        const auto overflow = min(Scalar(0), size.height - content.height);
        const auto y = alignment == Alignment::Start ? 0 : alignment == Alignment::Center ? overflow / 2
                                                                                          : overflow;
        rstd_try(context.arrange_child(usize(), { 0, y, size.width, content.height }));
        const bool clipped = size.height < content.height;
        return context.set_clip({ clipped, Shape::rectangle({ 0, 0, size.width, size.height }) });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

[[vui::compose]]
auto make_list_item_expansion(bool expanded, Content content, ListItemExpansionOptions options, source_location source)
    -> Element {
    require(options.alignment == Alignment::Start || options.alignment == Alignment::Center ||
                options.alignment == Alignment::End,
            "list item expansion alignment is invalid"_str,
            source);
    const auto mounted = compose::state(expanded);
    const bool retained = compose::read(mounted.value()).value();
    const auto progress = require(remember<Rc<Scalar>>([expanded] {
                                      return rstd::rc::make_rc<Scalar>(expanded ? Scalar(1) : Scalar(0));
                                  }).get())
                              ->clone();
    const auto theme = require(current_theme());
    Vec<Element> children;
    if (expanded || retained) {
        auto body = compose::Stack { { content.compose(compose::Key { "list-expansion-content"_str }, source) }, source }.style(
            NodeStyleBuilder {}
                .horizontal(Alignment::Stretch)
                .hit_self(false)
                .enabled(expanded)
                .hit_test_visible(expanded)
                .build());
        children.push(expanded ? rstd::move(body) : with_semantics(rstd::move(body), { .exclude_subtree = true }));
    }
    return element(ListExpansionLayout { progress.clone(), options.alignment }, rstd::move(children), source)
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build())
        .behavior(compose::Key { "list-expansion-motion"_str },
                  ListExpansionMotion { progress.clone(), mounted, theme.motion.fast_spatial, options.duration_ns, expanded });
}
}

auto list_item_expansion(bool expanded, Content content, source_location source) -> Element {
    return make_list_item_expansion(expanded, rstd::move(content), {}, source);
}

auto list_item_expansion(bool expanded, Content content, ListItemExpansionOptions options, source_location source)
    -> Element {
    return make_list_item_expansion(expanded, rstd::move(content), options, source);
}
}
