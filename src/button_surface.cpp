module;
#include <rstd/macro.hpp>

module vui.material3;
import :button_surface;
import :button;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
using tokens::MotionTokens::EasingLegacyCubicBezier;
using tokens::StateLayerTokens::FocusOpacity;
using tokens::StateLayerTokens::HoverOpacity;
using tokens::StateLayerTokens::PressedOpacity;
namespace {
constexpr Serial ms = 1'000'000;
constexpr Serial ripple_grow = 225 * ms;
constexpr Serial ripple_fade = 150 * ms;
constexpr Serial frame_interval = 16'666'667;

auto fraction(Serial now, Serial since, Serial duration) -> Scalar {
    return now <= since ? 0 : min(Scalar(1), Scalar(now - since) / Scalar(duration));
}

auto mix_value(Scalar from, Scalar to, Scalar fraction) -> Scalar {
    return from + (to - from) * fraction;
}

constexpr CubicBezier outgoing_elevation_easing{.4, 0, .6, 1};

auto opacity(Color color, float amount) -> Color {
    return color.modulate({amount, amount, amount, amount});
}

enum class Interpolation { Linear, Incoming, Outgoing };
struct Tween {
    Scalar from{}, target{};
    Serial since{}, duration{};
    Interpolation interpolation{};

    auto running(Serial now) const -> bool {
        return duration && (now <= since || now - since < duration);
    }
    auto value(Serial now) const -> Scalar {
        if (!running(now)) return target;
        auto progress = fraction(now, since, duration);
        if (interpolation != Interpolation::Linear)
            progress = (interpolation == Interpolation::Incoming ? EasingLegacyCubicBezier : outgoing_elevation_easing)
                .sample(progress);
        return mix_value(from, target, progress);
    }
    void set(Scalar value, Serial now, Serial time, Interpolation curve = Interpolation::Linear) {
        if (target == value && time) return;
        auto current = this->value(now);
        *this = {current, value, now, current == value ? 0 : time, curve};
    }
};

struct SpringTransition {
    Spring spring;
    Serial since{};

    auto sample(Serial time) const -> ScalarMotion {
        if (time <= since) return spring.initial;
        if (spring.settled(spring.initial)) return {spring.target};
        auto value = spring.sample(time - since);
        return spring.settled(value) ? ScalarMotion{spring.target} : value;
    }
    auto running(Serial time) const -> bool { return !spring.settled(sample(time)); }
    auto value(Serial time) const -> Scalar { return min(Scalar(1), max(Scalar(0), sample(time).value)); }

    void set(Scalar target, Serial time, SpringSpec spec, bool snap) {
        auto next = spec.make({}, target);
        if (spring.target == target && !snap && spring.stiffness == next.stiffness &&
            spring.damping == next.damping) return;
        next.initial = snap ? ScalarMotion{target} : sample(time);
        spring = next;
        since = time;
    }
};

using Kind = ButtonInteractionKind;

auto beginning(Kind kind) -> Kind {
    using enum Kind;
    switch (kind) {
    case Release:
    case Cancel: return Press;
    case HoverExit: return HoverEnter;
    case Unfocus: return Focus;
    default: return kind;
    }
}

auto ending(Kind kind) -> Kind {
    if (kind == Kind::Press) return Kind::Cancel;
    return kind == Kind::HoverEnter ? Kind::HoverExit : Kind::Unfocus;
}

auto track(Vec<ButtonInteraction> &active, const ButtonInteraction &event) -> bool {
    auto start = beginning(event.kind);
    auto previous = active.len();
    active.retain([&](const ButtonInteraction &item) { return item.source != event.source || item.kind != start; });
    if (start != event.kind) return previous != active.len();
    active.push(ButtonInteraction(event));
    return true;
}

struct Ripple {
    UiId source;
    Option<Point> origin;
    Serial since;
    Option<Serial> ended;

    auto exit_progress(Serial now) const -> Scalar {
        if (!ended || now < *ended || now <= since || now - since <= ripple_grow) return 0;
        const auto elapsed = min(now - *ended, now - since - ripple_grow);
        return min(Scalar(1), Scalar(elapsed) / Scalar(ripple_fade));
    }
    auto faded(Serial now) const -> bool {
        return exit_progress(now) == 1;
    }
    auto moving(Serial now) const -> bool {
        return fraction(now, since, ripple_grow) < 1 || (ended && !faded(now));
    }
    void draw(Canvas &canvas, Rect box, Color color, Serial time) const {
        const auto grow = fraction(time, since, ripple_grow);
        const auto alpha = ended
            ? 1 - exit_progress(time)
            : fraction(time, since, 75 * ms);
        if (alpha <= 0) return;
        const Point center{box.x + box.width / 2, box.y + box.height / 2};
        const auto p = origin ? *origin : center;
        const Point at{mix_value(p.x, center.x, grow), mix_value(p.y, center.y, grow)};
        const auto radius = mix_value(.3 * max(box.width, box.height),
            __builtin_hypot(box.width, box.height) / 2 + 10, EasingLegacyCubicBezier.sample(grow));
        canvas.fill(Shape::circle(at, radius), opacity(color, float(PressedOpacity * alpha)));
    }
};

struct SurfaceOptions {
    ButtonStyle style;
    ButtonShapes shapes;
    MotionScheme motion;
    Option<ButtonInteractionSource> source;
    ButtonIndication indication;
    bool enabled, right_to_left;

    auto copy() const -> SurfaceOptions {
        return {style, shapes, motion, source ? Some(ButtonInteractionSource(*source)) : None<ButtonInteractionSource>(),
                indication, enabled, right_to_left};
    }
};

} // namespace

struct ButtonSurfaceState {
    SurfaceOptions config;
    UiSession *session{};
    UiId target;
    Weak<ButtonSurfaceState> receiver;
    Binding input, observed;
    Option<MotionRegistration> motion;
    Rect container;
    Vec<ButtonInteraction> native, active;
    Vec<Ripple> ripples;
    Tween lift, layer;
    Option<Kind> last;
    SpringTransition shape, focus_ring;
    Serial time{};

    auto now() const -> Serial {
        return max(time, session->document().animation_sample_time().unwrap_or(time));
    }
    auto rounded() const -> bool {
        return config.shapes.normal.kind == ShapeKind::RoundedRectangle &&
            config.shapes.pressed.kind == ShapeKind::RoundedRectangle;
    }
    auto running(Serial now) const -> bool {
        if (lift.running(now) || layer.running(now) || shape.running(now) || focus_ring.running(now)) return true;
        for (auto &ripple : ripples) if (ripple.moving(now)) return true;
        return false;
    }
    void wake();
    void repaint() {
        (void)session->document().invalidate_paint(target);
    }
    void retarget(bool snap = false) {
        time = now();
        const auto before = last;
        last = active.is_empty() ? None<Kind>() : Some(Kind(active[active.len() - usize(1)].kind));
        const auto &e = config.style.elevation;
        const auto kind = last.unwrap_or(Kind::Cancel);
        const auto elevation = !config.enabled ? e.disabled
            : kind == Kind::Press ? e.pressed : kind == Kind::HoverEnter ? e.hovered
            : kind == Kind::Focus ? e.focused : e.normal;
        const auto duration = snap || !config.enabled ? 0
            : last || before == Some(Kind::HoverEnter) ? 120 * ms : before ? 150 * ms : 0;
        lift.set(elevation, time, duration, last ? Interpolation::Incoming : Interpolation::Outgoing);

        bool pressed{}, focused{}, found_layer{};
        Scalar alpha{};
        for (auto i = active.len(); i > usize(); --i) {
            const auto type = active[i - usize(1)].kind;
            pressed |= type == Kind::Press;
            focused |= type == Kind::Focus;
            if (!found_layer && type == Kind::HoverEnter && config.indication.hover) {
                alpha = HoverOpacity;
                found_layer = true;
            }
            if (!found_layer && type == Kind::Focus && config.indication.focus == ButtonFocusIndication::StateLayer) {
                alpha = FocusOpacity;
                found_layer = true;
            }
        }
        layer.set(config.enabled ? alpha : 0, time, snap ? 0 : (alpha == FocusOpacity ? 45 : 15) * ms);
        shape.set(config.enabled && pressed ? 1 : 0, time, config.motion.default_effects,
            snap || !rounded() || config.shapes.normal == config.shapes.pressed);
        auto show_ring = config.enabled && config.indication.focus == ButtonFocusIndication::InsetRing;
        focus_ring.set(show_ring && focused ? 1 : 0, time,
            focused ? config.motion.fast_spatial : config.motion.fast_effects,
            snap || !show_ring);
        repaint();
        wake();
    }
    void receive(const ButtonInteraction &event) {
        if (!config.enabled) return;
        time = now();
        if (!track(active, event)) return;
        if (beginning(event.kind) == Kind::Press) {
            for (auto &ripple : ripples)
                if (ripple.source == event.source && !ripple.ended) ripple.ended = Some(Serial(time));
            if (event.kind == Kind::Press && config.indication.press)
                ripples.push({event.source, event.source == target ? event.position : None<Point>(), time, {}});
        }
        retarget();
    }
    void relay(UiDocument &document, const ButtonInteraction &event) {
        if (!config.enabled) return;
        if (!track(native, event)) return;
        if (config.source) (void)config.source->emit(document, event);
        else receive(event);
    }
    void unlink() {
        observed.disconnect();
        if (config.source) {
            auto &document = session->document();
            for (auto i = native.len(); i > usize(); --i) {
                const auto &entry = native[i - usize(1)];
                (void)config.source->emit(document, {entry.source, ending(entry.kind), {}});
            }
        }
        native.clear();
        active.clear();
        ripples.clear();
    }
    auto link() -> ComposeResult<empty> {
        if (config.source) {
            observed = rstd_try(config.source->subscribe(session->document(),
                [receiver = receiver](UiDocument &document, const ButtonInteraction &event) {
                    auto self = receiver.upgrade();
                    if (self && &document == &self->get()->session->document()) self->get()->receive(event);
                }), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        }
        return Ok(empty{});
    }
    auto update(const SurfaceOptions &options) -> ComposeResult<empty> {
        if (!session) {
            config = options.copy();
            return Ok(empty{});
        }
        const auto changed = bool(config.source) != bool(options.source) ||
            (config.source && options.source && !config.source->same_instance(*options.source));
        const auto enabling = !config.enabled && options.enabled;
        const auto disabling = config.enabled && !options.enabled;
        if (!changed && !enabling && !disabling && config.style == options.style && config.shapes == options.shapes &&
            config.motion == options.motion && config.indication == options.indication &&
            config.right_to_left == options.right_to_left) return Ok(empty{});
        if (changed || disabling) unlink();
        config = options.copy();
        if ((changed || enabling) && config.enabled) rstd_try(link());
        if (!config.indication.press) ripples.clear();
        retarget(disabling || enabling || changed);
        return Ok(empty{});
    }
    auto sample_frame(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto was_running = running(time);
        time = max(time, context.now_ns());
        if (!was_running) return Ok(MotionStatus::Idle);
        ripples.retain([&](const Ripple &ripple) { return !ripple.faded(time); });
        repaint();
        if (!running(time)) return Ok(MotionStatus::Idle);
        if (time <= ~Serial{} - frame_interval) context.request_tick(time + frame_interval).unwrap();
        return Ok(MotionStatus::Running);
    }
    auto measure(ModifierMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto &style = config.style;
        const auto &padding = style.content_padding;
        const auto horizontal = padding.left + padding.right;
        const auto vertical = padding.top + padding.bottom;
        auto inset = [](Option<Scalar> limit, Scalar amount) -> Option<Scalar> {
            return limit ? Some(max(Scalar{}, *limit - amount)) : None();
        };
        const auto content = rstd_try(context.measure_content({
            inset(constraints.max_width, horizontal), inset(constraints.max_height, vertical),
        }));
        const auto width = max(max(style.minimum_width, style.minimum_interactive_size),
            max(constraints.min_width, content.width + horizontal));
        const auto height = max(max(style.container_height, style.minimum_interactive_size),
            max(constraints.min_height, content.height + vertical));
        return Ok(Size{min(width, constraints.max_width.unwrap_or(width)),
            min(height, constraints.max_height.unwrap_or(height))});
    }
    auto arrange(ModifierArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto &style = config.style;
        const auto &padding = style.content_padding;
        const auto desired = context.desired_content();
        const auto horizontal = padding.left + padding.right;
        const auto vertical = padding.top + padding.bottom;
        auto visible = [target = style.minimum_interactive_size](Scalar allocated, Scalar natural) {
            return allocated > target ? allocated : min(allocated, natural);
        };
        const auto width = visible(size.width, max(style.minimum_width, desired.width + horizontal));
        const auto height = visible(size.height, max(style.container_height, desired.height + vertical));
        auto content_extent = [](Scalar extent, Scalar inset, Scalar measured) {
            // Subtracting padding from an exact fit can round below the measured extent.
            return extent == measured + inset ? measured : max(Scalar{}, extent - inset);
        };
        container = {(size.width - width) / 2, (size.height - height) / 2, width, height};
        const Rect slot{container.x + min(padding.left, width), container.y + min(padding.top, height),
            content_extent(width, horizontal, desired.width), content_extent(height, vertical, desired.height)};
        return context.place_content({slot, {slot.width, slot.height}, {}});
    }
    auto outline() const -> Shape {
        const auto &shapes = config.shapes;
        if (shapes.normal == shapes.pressed) return shapes.normal.resolve(container, config.right_to_left);
        if (!rounded()) return (shape.spring.target > 0 ? shapes.pressed : shapes.normal)
            .resolve(container, config.right_to_left);
        const auto from = shapes.normal.resolve(container, config.right_to_left).radii;
        const auto to = shapes.pressed.resolve(container, config.right_to_left).radii;
        const auto t = shape.value(time);
        return Shape::rounded_rect(container, {
            mix_value(from.top_left, to.top_left, t), mix_value(from.top_right, to.top_right, t),
            mix_value(from.bottom_right, to.bottom_right, t), mix_value(from.bottom_left, to.bottom_left, t),
        });
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &canvas = context.paint().canvas();
        const auto &style = config.style;
        const auto silhouette = outline();
        const auto elevation = lift.value(time);
        if (elevation > 0)
            canvas.shadow(silhouette, {.color = style.shadow_color, .offset = {0, elevation}, .sigma = .75 * elevation});
        const auto background = config.enabled ? style.container : style.disabled_container;
        if (background.a > 0) canvas.fill(silhouette, background);
        canvas.save();
        canvas.clip(silhouette);
        auto painted = context.draw_content();
        if (config.enabled) {
            if (auto alpha = layer.value(time); alpha > 0)
                canvas.fill(silhouette, opacity(style.content, float(alpha)));
            if (auto weight = focus_ring.value(time); weight > 0) {
                if (style.focus_inner) canvas.border(silhouette.inset(weight), 3 * weight, *style.focus_inner);
                canvas.border(silhouette, 2 * weight, style.focus);
            }
            for (const auto &ripple : ripples) ripple.draw(canvas, container, style.content, time);
        }
        canvas.restore();
        rstd_try(rstd::move(painted));
        auto border = style.outline;
        if (!config.enabled)
            border = style.disabled_outline ? *style.disabled_outline : opacity(border, .10f);
        if (border.a > 0) canvas.border(silhouette, style.outline_width, border);
        return Ok(empty{});
    }
};

} // namespace vui::material3

namespace rstd {
using vui::material3::ButtonSurfaceState;

template <> struct Impl<vui::LayoutModifier, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto measure(vui::ModifierMeasureContext &context, vui::LayoutConstraints constraints)
        -> Result<vui::Size, vui::UiError> { return self().measure(context, constraints); }
    auto arrange(vui::ModifierArrangeContext &context, vui::Size size) -> Result<empty, vui::UiError> {
        return self().arrange(context, size);
    }
};
template <> struct Impl<vui::DrawModifier, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <> struct Impl<vui::MotionDriver, ButtonSurfaceState> : ImplBase<ButtonSurfaceState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample_frame(context);
    }
};
} // namespace rstd

namespace vui::material3 {
void ButtonSurfaceState::wake() {
    if (!running(time)) return;
    if (motion && motion->binding.alive()) {
        (void)session->motion().request(motion->id);
    } else {
        auto registered = session->motion().bind(receiver);
        if (registered.is_ok()) motion = Some(registered.unwrap());
    }
}

namespace {
struct ButtonSurface {
    using State = ButtonSurfaceState;
    SurfaceOptions options;

    auto create() const -> State { return {options.copy()}; }
    auto update(State &state, BehaviorContext &) const -> ComposeResult<empty> {
        return state.update(options);
    }
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        state.session = &context.session();
        state.target = context.target();
        state.receiver = receiver;
        state.input = rstd_try(Button::on_interaction(context.document(), context.target(),
            [receiver](UiDocument &document, const ButtonInteraction &event) {
                if (auto self = receiver.upgrade()) self->get()->relay(document, event);
            }), Err(ComposeError(ComposeStage::Effect, _e.ui)));
        if (state.config.enabled) {
            rstd_try(state.link(), [&state](ComposeError error) {
                state.input.disconnect();
                return Err(rstd::move(error));
            });
        }
        state.retarget(true);
        return Ok(EffectLease([receiver] {
            if (auto self = receiver.upgrade()) {
                auto &state = *self->get();
                state.input.disconnect();
                state.unlink();
                state.motion = None();
            }
        }));
    }
};
} // namespace

auto ButtonInteractionSource::emit(UiDocument &document, const ButtonInteraction &interaction) const
    -> Result<empty, SignalError> {
    auto events = events_;
    return events.get()->emit(document, interaction);
}

auto button_surface(Element content, ClickAction clicked, ButtonStyle style, ButtonShapes shapes, MotionScheme motion,
                    const ButtonOptions &options, source_location source) -> Element {
    auto interactions = options.interaction_source ? Some(ButtonInteractionSource(*options.interaction_source))
                                                    : None<ButtonInteractionSource>();
    auto centered = stack({rstd::move(content)})
        .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
    return pressable(rstd::move(centered), rstd::move(clicked), {}, source)
        .style(NodeStyleBuilder{}.enabled(options.enabled).build())
        .behavior(compose::Key{"material3-button-surface"_str},
            ButtonSurface{{style, shapes, motion, rstd::move(interactions), options.indication,
                           options.enabled, options.right_to_left}});
}
} // namespace vui::material3
