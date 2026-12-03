module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.icon_motion;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

export namespace showcase {
struct IconModes {
    bool favorite{}, alternate{};
    friend auto operator==(const IconModes &, const IconModes &) -> bool = default;
};

constexpr Scalar animated_icon_size = 24;
}

namespace showcase {
namespace {
struct IconPose {
    VectorIcon first;
    Option<VectorIcon> second;
    Color color;
    SpringSpec spec;
    bool selected;
};

struct IconMotionState {
    IconPose pose;
    UiDocument *document{};
    UiId id;
    MotionRegistration motion;
    Spring spring;
    Serial sampled{}, started{};
    bool running{};

    auto value(Serial time) const -> ScalarMotion {
        if (!running)
            return {spring.target};
        return time > started ? spring.sample(time - started) : spring.initial;
    }

    auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
        if (!running)
            return Ok(MotionStatus::Idle);
        const auto previous = value(sampled).value;
        sampled = max(sampled, context.now_ns());
        running = !spring.settled(value(sampled));
        if (value(sampled).value != previous && document->invalidate_paint(id).is_err())
            return Err(MotionError::Unavailable);
        if (!running)
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(sampled <= ~Serial{} - interval ? sampled + interval : ~Serial{}));
        return Ok(MotionStatus::Running);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        const auto size = paint.size();
        if (size.width <= 0 || size.height <= 0)
            return Ok(empty{});
        const Scalar extent = min(animated_icon_size, min(size.width, size.height));
        const Point origin{(size.width - extent) / 2, (size.height - extent) / 2};
        auto &canvas = paint.canvas();
        const auto amount = min(Scalar(1), max(Scalar(0), value(sampled).value));
        if (!pose.second) {
            rstd_try(draw_symbol(canvas, pose.first, origin, extent, pose.color, amount));
        } else {
            const auto incoming = float(amount);
            const auto outgoing = 1 - incoming;
            if (outgoing > 0)
                rstd_try(draw_symbol(canvas, pose.first, origin, extent,
                                     pose.color.modulate({outgoing, outgoing, outgoing, outgoing})));
            if (incoming > 0)
                rstd_try(draw_symbol(canvas, *pose.second, origin, extent,
                                     pose.color.modulate({incoming, incoming, incoming, incoming})));
        }
        return Ok(empty{});
    }
};

struct IconMotion {
    using State = IconMotionState;
    IconPose pose;

    auto create() const -> State {
        const Scalar initial = pose.selected ? 1 : 0;
        return {.pose = pose, .spring = pose.spec.make({initial}, initial)};
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        state.document = &context.document();
        state.id = context.target();
        state.motion = rstd_try(context.session().motion().bind(receiver),
                                Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        return Ok(EffectLease([receiver] {
            if (auto state = receiver.upgrade())
                state->get()->motion.binding.disconnect();
        }));
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const bool changed = state.pose.selected != pose.selected;
        const bool recolored = state.pose.color != pose.color;
        state.pose = pose;
        if (changed) {
            const auto time = max(state.sampled, context.document().animation_sample_time().unwrap_or(state.sampled));
            state.spring = pose.spec.make(state.value(time), pose.selected ? 1 : 0);
            state.sampled = state.started = time;
            state.running = true;
            if (state.motion.binding.alive())
                rstd_try(context.session().motion().request(state.motion.id),
                         Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        }
        if (changed || recolored)
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty{});
    }
};

auto animated_icon(VectorIcon first, Option<VectorIcon> second, Color color, SpringSpec spec, bool selected)
    -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}
                   .width(animated_icon_size)
                   .height(animated_icon_size)
                   .horizontal(Alignment::Center)
                   .vertical(Alignment::Center)
                   .hit_test_visible(false)
                   .build())
        .behavior(compose::Key{"symbol-motion"_str}, IconMotion{{first, second, color, spec, selected}});
}
} // namespace
} // namespace showcase

export namespace showcase {
auto icons_panel(const Theme &theme, Scalar width, Scalar padding, IconModes mode, ClickAction toggle_favorite,
                 ClickAction switch_icon) -> Element {
    const auto spring = theme.motion.default_effects;
    auto favorite = vui::material3::button(
        ButtonSlots{
            .label = "Favorite"_Str,
            .leading = Some(ButtonSlot{[spring, filled = mode.favorite](const ButtonContentScope &scope) {
                return animated_icon(symbols::favorite(), None(), scope.color, spring, filled);
            }}),
        },
        rstd::move(toggle_favorite), {.size = Some(ButtonSize::Medium)});
    auto swap = vui::material3::button(
        ButtonSlots{
            .label = "Switch icon"_Str,
            .leading = Some(ButtonSlot{[spring, alternate = mode.alternate](const ButtonContentScope &scope) {
                return animated_icon(symbols::home(), Some(symbols::settings()), scope.color, spring, alternate);
            }}),
        },
        rstd::move(switch_icon), {.variant = ButtonVariant::FilledTonal, .size = Some(ButtonSize::Medium)});
    auto content = width - padding * 2 >= 350 ? compose::Row{rstd::move(favorite), rstd::move(swap)}.gap(12)
                                              : compose::Column{rstd::move(favorite), rstd::move(swap)}.gap(8);
    return panel(rstd::move(content), theme, width, padding);
}
} // namespace showcase
