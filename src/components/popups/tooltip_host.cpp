module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.tooltip_host;
import :components.popups.tooltip_long_press;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::make_rc;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Serial long_press_min_visible_ns = 1'500'000'000;
constexpr Serial frame_interval = 8'333'333;
constexpr Scalar hidden_scale = .8;

auto after(Serial now, Serial delay) -> Serial { return now + min(delay, ~Serial {} - now); }
auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }
auto effect_error(InputError error) -> ComposeError {
    auto failure = ComposeError(ComposeStage::Effect);
    failure.input = Some(error);
    return failure;
}

struct TooltipEntry {
    Serial owner, activation;
    NodeRef anchor;
    NodeStateKey anchor_modifier;
    TooltipContent content;
    TooltipOptions options;
    bool closing {};
};

struct TooltipOverlay {
    compose::State<Serial> revision;
    Serial changed {};
    Option<TooltipEntry> entry;

    void invalidate() { (void)revision.set(++changed); }

    void show(Serial owner, const NodeRef &anchor, NodeStateKey modifier, const TooltipContent &content, TooltipOptions options) {
        if (entry && entry->owner == owner && !entry->closing)
            return;
        entry = Some(TooltipEntry { owner, changed + 1, anchor, modifier, content, options });
        invalidate();
    }

    void update(Serial owner, const TooltipContent &content, TooltipOptions options) {
        if (!entry || entry->owner != owner || entry->closing ||
            (entry->options == options && entry->content.same_instance(content)))
            return;
        entry->content = content;
        entry->options = options;
        invalidate();
    }

    void hide(Serial owner, bool immediately = false) {
        if (!entry || entry->owner != owner)
            return;
        if (immediately || !entry->options.animate)
            entry = None();
        else if (entry->closing)
            return;
        else
            entry->closing = true;
        invalidate();
    }

    void close_activation(Serial activation, bool immediately = false) {
        if (entry && entry->activation == activation)
            hide(entry->owner, immediately);
    }
};

struct TooltipEnvironment {
    Rc<TooltipOverlay> overlay;
    auto operator==(const TooltipEnvironment &other) const -> bool { return overlay.get() == other.overlay.get(); }
};

const CompositionLocal<StableValue<TooltipEnvironment>> local_tooltip_host { StableValue { TooltipEnvironment {} } };
enum class TooltipTrigger { Hover,
                            Keyboard,
                            LongPress };
} // namespace

struct TooltipAnchor {
    enum class Timer { Hover,
                       Release };

    auto attach(BehaviorContext &context, Weak<TooltipAnchor> weak) -> ComposeResult<EffectLease>;
    auto bind_hover(Weak<TooltipAnchor> weak, bool passive) -> ComposeResult<empty>;
    Rc<TooltipOverlay> overlay;
    Option<NodeRef> anchor;
    TooltipContent content;
    TooltipOptions options;
    Serial owner { new_session() };
    UiSession *session {};
    UiId target;
    NodeStateKey role;
    MotionRegistration driver;
    Binding availability, geometry, hover_binding;
    bool placed {};
    Option<TooltipTrigger> trigger;
    Option<Timer> timer;
    Serial deadline {};

    auto showing() const -> bool {
        return overlay->entry && overlay->entry->owner == owner && !overlay->entry->closing;
    }

    auto now() const -> Serial { return session->document().animation_sample_time().unwrap_or(Serial(0)); }

    void schedule(Timer next) {
        timer = Some(next);
        (void)session->motion().request(driver.id);
    }

    void hide(bool immediately = false) {
        timer = None();
        trigger = None();
        overlay.get()->hide(owner, immediately);
    }

    void show(TooltipTrigger next) {
        timer = None();
        if (!options.enabled || !placed || !anchor)
            return;
        trigger = Some(next);
        overlay.get()->show(owner, *anchor, role, content, options);
    }

    void hover(bool inside) {
        if (!options.enabled || !placed)
            return;
        if (inside) {
            if (timer == Some(Timer::Hover) || showing())
                return;
            if (options.hover_delay_ns == 0) {
                show(TooltipTrigger::Hover);
                return;
            }
            deadline = after(now(), options.hover_delay_ns);
            schedule(Timer::Hover);
        } else if (timer == Some(Timer::Hover) || (trigger == Some(TooltipTrigger::Hover) && !options.interactive)) {
            hide();
        }
    }

    void focus_changed(FocusState state) {
        if (!state.has_focus) {
            if (trigger == Some(TooltipTrigger::Keyboard) && (!options.interactive || !showing()))
                hide();
            return;
        }
        // Closing an overlay may restore focus to the same trigger.
        if (state.origin != FocusOrigin::Restored && trigger != Some(TooltipTrigger::Keyboard) &&
            session->input().input_mode() == InputMode::Keyboard &&
            session->input().contacts().is_empty())
            show(TooltipTrigger::Keyboard);
    }

    void long_press(TooltipHold event) {
        if (event == TooltipHold::Started) {
            show(TooltipTrigger::LongPress);
            deadline = after(now(), long_press_min_visible_ns);
        } else if (trigger == Some(TooltipTrigger::LongPress)) {
            if (event == TooltipHold::Cancelled)
                hide();
            else if (!options.interactive) {
                if (now() >= deadline)
                    hide();
                else
                    schedule(Timer::Release);
            }
        }
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!timer)
            return Ok(MotionStatus::Idle);
        if (context.now_ns() < deadline) {
            rstd_try(context.request_tick(deadline));
            return Ok(MotionStatus::Running);
        }
        const auto due = timer.take().unwrap();
        if (due == Timer::Hover && session->input().passively_hovered(target, role))
            show(TooltipTrigger::Hover);
        else if (due == Timer::Release && trigger == Some(TooltipTrigger::LongPress))
            hide();
        return Ok(MotionStatus::Idle);
    }

    void detach() {
        hover_binding.disconnect();
        geometry.disconnect();
        availability.disconnect();
        driver.binding.disconnect();
        hide(true);
        anchor = None();
        session = nullptr;
    }
};

struct TooltipAnimation {
    static constexpr bool observes_layout = true;
    auto attach(BehaviorContext &context, Weak<TooltipAnimation> weak) -> ComposeResult<EffectLease>;
    Rc<TooltipOverlay> overlay;
    Serial activation;
    MotionScheme scheme;
    UiSession *session {};
    UiId target;
    Size size;
    MotionRegistration driver;
    Binding geometry;
    PresentationLease presentation;
    SpringTransition opacity { 0 }, scale { hidden_scale };

    void wake() { (void)session->motion().request(driver.id); }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto &entry = overlay->entry;
        if (!entry || entry->activation != activation)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        opacity.retarget(entry->closing ? 0 : 1, now, scheme.fast_effects);
        scale.retarget(entry->closing ? hidden_scale : 1, now, scheme.fast_spatial);
        const auto alpha = max(Scalar(0), min(Scalar(1), opacity.sample(now).value));
        const auto factor = scale.sample(now).value;
        PresentationBatch frame;
        frame.opacity(target, alpha);
        frame.transform(target, { factor, 0, 0, factor, (1 - factor) * size.width / 2, (1 - factor) * size.height / 2 });
        rstd_try(context.write(presentation, frame));
        if (opacity.running(now) || scale.running(now)) {
            rstd_try(context.request_tick(after(now, frame_interval)));
            return Ok(MotionStatus::Running);
        }
        if (entry->closing)
            overlay.get()->close_activation(activation, true);
        return Ok(MotionStatus::Idle);
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::TooltipAnchor> : ImplBase<vui::material3::TooltipAnchor> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::MotionDriver, vui::material3::TooltipAnimation> : ImplBase<vui::material3::TooltipAnimation> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
auto TooltipAnchor::bind_hover(Weak<TooltipAnchor> weak, bool passive) -> ComposeResult<empty> {
    hover_binding.disconnect();
    auto changed = [weak = rstd::move(weak)](bool inside) {
        if (auto live = weak.upgrade())
            live->get()->hover(inside);
    };
    hover_binding = rstd_try(session->input().on_passive_hover_changed(target, rstd::move(changed), Some(role), !passive),
                             Err(effect_error(_e)));
    return Ok(empty {});
}

auto TooltipAnchor::attach(BehaviorContext &context, Weak<TooltipAnchor> weak) -> ComposeResult<EffectLease> {
    session = &context.session();
    anchor = Some(context.target_ref());
    target = context.target();
    role = context.role();
    auto lease = EffectLease([weak = weak.clone()] {
        if (auto live = weak.upgrade())
            live->get()->detach();
    });
    auto &input = context.session().input();
    driver = rstd_try(context.session().motion().bind(weak.clone()), Err(effect_error(UiError::Limit)));
    availability =
        rstd_try(input.on_pointer_availability_changed(target,
                                                       [weak = weak.clone()](bool available) {
                                                           if (auto live = weak.upgrade(); live && !available)
                                                               live->get()->hide(true);
                                                       }),
                 Err(effect_error(_e)));
    auto layout_changed = [weak = weak.clone()](const Option<ModifierCoordinates> &value) {
        auto live = weak.upgrade();
        if (!live)
            return;
        auto &state = *live->get();
        const bool was_placed = state.placed;
        state.placed = value && value->visible_bounds;
        if (!state.placed) {
            state.hide(true);
            return;
        }
        if (was_placed)
            return;
        auto &input = state.session->input();
        if (!state.options.passive_hover)
            state.focus_changed(input.focus_state(state.target));
        if (input.passively_hovered(state.target, state.role))
            state.hover(true);
    };
    geometry = rstd_try(context.on_layout_changed(rstd::move(layout_changed)), Err(effect_error(_e)));
    rstd_try(bind_hover(rstd::move(weak), options.passive_hover));
    return Ok(rstd::move(lease));
}

auto TooltipAnimation::attach(BehaviorContext &context, Weak<TooltipAnimation> weak) -> ComposeResult<EffectLease> {
    session = &context.session();
    target = context.target();
    auto cleanup = EffectLease([weak = weak.clone()] {
        if (auto live = weak.upgrade()) {
            auto &state = *live->get();
            state.geometry.disconnect();
            state.driver.binding.disconnect();
            state.presentation = {};
            state.session = nullptr;
        }
    });
    auto &document = context.document();
    const PropertyKey properties[] { { target, PresentationProperty::Opacity },
                                     { target, PresentationProperty::Transform } };
    presentation =
        rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                 Err(effect_error(_e)));
    driver = rstd_try(context.session().motion().bind(weak.clone()), Err(effect_error(UiError::Limit)));
    geometry = rstd_try(context.on_layout_changed([weak = weak.clone()](const Option<ModifierCoordinates> &coordinates) {
        if (auto live = weak.upgrade(); live && coordinates) {
            auto &state = *live->get();
            const auto size = coordinates->size;
            if (state.size != size) {
                state.size = size;
                state.wake();
            }
        }
    }),
                        Err(effect_error(_e)));
    return Ok(rstd::move(cleanup));
}

namespace {
struct ActiveTooltipInput {
    using Node = ActiveTooltipInput;
    Weak<TooltipAnchor> anchor;

    auto create() const -> ComposeResult<Node> { return Ok(Node { anchor.clone() }); }
    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty {}); }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        auto anchor_state = anchor.upgrade();
        if (!anchor_state)
            return Ok(EffectLease {});
        auto &session = context.session();
        auto &input = session.input();
        const auto target = context.target();
        const auto role = anchor_state->get()->role;
        auto events = context.document().bindings().make();
        const auto guard = events.guard();
        auto pressed = [weak = anchor.clone(), &input, target, role](auto &, const auto &event) {
            const auto snapshot = input.snapshot();
            if (auto live = weak.upgrade(); live && snapshot && HitTest::at_modifier(*snapshot, target, role, event.input.position))
                live->get()->hide();
        };
        rstd_try(input.on(target, EventType::PointerDown, guard, rstd::move(pressed), RoutePhase::Capture),
                 Err(effect_error(_e)));
        auto focus = rstd_try(input.on_focus_changed(target, [weak = anchor.clone()](const FocusState &state) {
            if (auto live = weak.upgrade())
                live->get()->focus_changed(state);
        }),
                              Err(effect_error(_e)));
        auto long_press = rstd_try(bind_tooltip_long_press(
            session,
            target,
            role,
            Action<void(TooltipHold)> { [weak = anchor.clone()](TooltipHold event) {
                if (auto live = weak.upgrade())
                    live->get()->long_press(event);
            } }));
        anchor_state->get()->focus_changed(input.focus_state(target));
        return Ok(EffectLease([events = rstd::move(events), focus = rstd::move(focus), long_press = rstd::move(long_press)]() mutable {
            long_press.close();
            focus.disconnect();
            events.disconnect();
        }));
    }
};

struct TooltipTriggerBinding {
    struct Node {
        static constexpr bool observes_layout = true;
        Rc<TooltipAnchor> state;

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            return state.get()->attach(context, state.downgrade());
        }
    };

    Rc<TooltipOverlay> overlay;
    TooltipContent content;
    TooltipOptions options;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { make_rc<TooltipAnchor>(TooltipAnchor { .overlay = overlay.clone(), .content = content, .options = options }) });
    }

    auto delegates(const Node &node, ModifierDelegates &children) const -> ComposeResult<empty> {
        if (options.enabled && !options.passive_hover)
            children.add(ActiveTooltipInput { node.state.downgrade() });
        return Ok(empty {});
    }

    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        auto &state = *node.state.get();
        if (state.overlay.get() != overlay.get())
            state.hide(true);
        const auto previous = state.options;
        if (state.session && previous.passive_hover != options.passive_hover)
            rstd_try(state.bind_hover(node.state.downgrade(), options.passive_hover));
        state.overlay = overlay.clone();
        state.options = options;
        state.content = content;
        const auto trigger = state.trigger;
        const auto pending_hover = state.timer == Some(TooltipAnchor::Timer::Hover);
        const auto lost_active_trigger = options.passive_hover && trigger && trigger != Some(TooltipTrigger::Hover);
        const auto left_hover_region = previous.passive_hover && !options.passive_hover && state.session &&
                                       (pending_hover || trigger == Some(TooltipTrigger::Hover)) &&
                                       !state.session->input().hovered(state.target);
        const auto lost_focus = previous.interactive && !options.interactive && trigger == Some(TooltipTrigger::Keyboard) &&
                                !state.session->input().focus_state(state.target).has_focus;
        if (!options.enabled || lost_active_trigger || left_hover_region || lost_focus) {
            state.hide(true);
            return Ok(empty {});
        }
        if (pending_hover && previous.hover_delay_ns != options.hover_delay_ns) {
            state.timer = None();
            state.hover(true);
        }
        state.overlay.get()->update(state.owner, content, options);
        if (!previous.enabled && state.session && state.session->input().passively_hovered(state.target, state.role))
            state.hover(true);
        return Ok(empty {});
    }
};

struct AnimateTooltip {
    using Node = TooltipAnimation;
    Rc<TooltipOverlay> overlay;
    Serial activation;
    MotionScheme scheme;
    bool closing;

    auto create() const -> ComposeResult<Node> { return Ok(Node { overlay.clone(), activation, scheme }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        if (state.session) {
            state.scheme = scheme;
            if (closing)
                state.wake();
        }
        return Ok(empty {});
    }
};

struct TooltipKeys {
    struct Node {
        Rc<TooltipOverlay> overlay;
        NodeRef panel;

        auto attach(BehaviorContext &context, Weak<Node> weak) -> ComposeResult<EffectLease> {
            auto &session = context.session();
            auto binding = context.document().bindings().make();
            const auto key = [weak = weak.clone(), &session](EventContext &event_context, const RoutedEvent &event) {
                auto live = weak.upgrade();
                if (!live || !live->get()->overlay->entry || live->get()->overlay->entry->closing)
                    return;
                auto &state = *live->get();
                const auto &entry = *state.overlay->entry;
                if (event.input.key == vui::Key::Escape && !event.input.repeat) {
                    state.overlay.get()->hide(entry.owner);
                } else if (entry.options.interactive && event.input.key == vui::Key::Tab && !event.input.modifiers.shift) {
                    const auto anchor = entry.anchor.id();
                    const auto panel = state.panel.id();
                    auto &input = session.input();
                    if (anchor.is_err() || panel.is_err() || !input.focus_state(*anchor).has_focus)
                        return;
                    bool focused {};
                    for (auto candidate : input.focus_candidates()) {
                        auto within = session.document().is_descendant(*panel, candidate);
                        if (within.is_ok() && *within) {
                            focused = input.request_focus(Some(UiId(candidate)), FocusDirection::Next).is_ok();
                            break;
                        }
                    }
                    if (!focused)
                        return;
                } else
                    return;
                event_context.prevent_default();
                event_context.stop_propagation();
            };
            rstd_try(session.input().on(context.target(), EventType::KeyDown, binding.guard(), key, RoutePhase::Capture),
                     Err(effect_error(_e)));
            return Ok(EffectLease([binding = rstd::move(binding)]() mutable {
                binding.disconnect();
            }));
        }
    };
    Rc<TooltipOverlay> overlay;
    NodeRef panel;

    auto create() const -> ComposeResult<Node> { return Ok(Node { overlay.clone(), panel }); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node.panel = panel;
        return Ok(empty {});
    }
};

auto tooltip_popup(const Rc<TooltipOverlay> &overlay, const TooltipEntry &entry, Element content, const NodeRef &panel,
                   const MotionScheme &motion, source_location source) -> Element {
    const auto receives_input = entry.options.interactive && !entry.closing;
    auto bubble = compose::Stack { { rstd::move(content) }, source }
                      .style(NodeStyleBuilder {}
                                 .hit_test_visible(receives_input)
                                 .enabled(receives_input)
                                 .hit_self(receives_input)
                                 .opacity(entry.options.animate ? 0 : 1)
                                 .build())
                      .reference(panel);
    if (entry.options.animate)
        bubble = rstd::move(bubble).behavior(
            AnimateTooltip { overlay.clone(), entry.activation, motion, entry.closing });
    if (entry.closing)
        bubble = with_semantics(rstd::move(bubble), { .exclude_subtree = true });
    compose::PopupOptions options;
    options.modal = false;
    options.restore_focus = entry.options.interactive ? RestoreFocus::Previous : RestoreFocus::None;
    options.escape = EscapePolicy::Ignore;
    options.backdrop = { 0, 0, 0, 0 };
    options.content_insets = { 4, 4, 4, 4 };
    options.placement = Some(PopupPlacement {
        .anchor = entry.anchor,
        .position = Action<Point(Rect, Rect, Size)> { [placement = entry.options](Rect anchor, Rect area, Size extent) {
            return tooltip_position(anchor, area, extent, placement);
        } },
        .anchor_modifier = Some(NodeStateKey(entry.anchor_modifier)) });
    return popup(
               rstd::move(bubble),
               [weak = overlay.downgrade(), activation = entry.activation](PopupCloseReason) {
                   if (auto live = weak.upgrade())
                       live->get()->close_activation(activation);
               },
               rstd::move(options),
               source)
        .key(compose::Key { entry.activation });
}
} // namespace

auto tooltip_host(TooltipHostArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto revision = compose::state<Serial>(0);
    (void)revision.get();
    auto overlay =
        remember([revision] {
            return rstd::rc::make_rc<TooltipOverlay>(revision);
        });
    NodeRef panel;
    Vec<Element> layers;
    if (overlay->entry) {
        const auto &entry = *overlay->entry;
        const auto scope = TooltipScope { Action<void()> { [weak = overlay.downgrade(), activation = entry.activation] {
            if (auto live = weak.upgrade())
                live->get()->close_activation(activation);
        } } };
        auto bubble = entry.content.compose(compose::Key { entry.activation }, scope, source);
        layers.push(tooltip_popup(overlay, entry, rstd::move(bubble), panel, current_theme().motion, source));
    }
    return window_popup_host(provide({ local_tooltip_host.provides(StableValue { TooltipEnvironment { overlay.clone() } }) },
                                     rstd::move(args.content),
                                     source),
                             rstd::move(layers),
                             source)
        .behavior(TooltipKeys { overlay, panel });
}

auto tooltip_trigger(TooltipContent content, TooltipOptions options) -> Modifier {
    const auto source = compose::compiler::context()->source();
    if (!finite(options.gap) || options.gap < 0 || unsigned(options.placement) > unsigned(TooltipPlacement::End))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    auto overlay = compose::read(local_tooltip_host).value.overlay.clone();
    if (!overlay)
        return {};
    return Modifier {}.then(TooltipTriggerBinding { rstd::move(overlay), rstd::move(content), options });
}

auto tooltip_box(TooltipBoxArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto trigger = tooltip_trigger(rstd::move(args.content), args.options);
    return compose::stack({ .modifier = args.modifier.then(trigger), .hit_self = false },
                          { rstd::move(args.anchor) }, source);
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::tooltip_box>;
