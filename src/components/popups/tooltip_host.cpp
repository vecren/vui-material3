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
constexpr Serial keyboard_timeout = 1'500'000'000;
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
    TooltipContent content;
    TooltipOptions options;
    bool closing {};
};

struct TooltipOverlay {
    compose::State<Serial> revision;
    Serial changed {};
    Option<TooltipEntry> entry;

    void invalidate() { (void)revision.set(++changed); }

    void show(Serial owner, const NodeRef &anchor, const TooltipContent &content, TooltipOptions options) {
        if (entry && entry->owner == owner && !entry->closing)
            return;
        entry = Some(TooltipEntry { owner, changed + 1, anchor, content, options });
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
    auto attach(BehaviorContext &context, Weak<TooltipAnchor> weak) -> ComposeResult<EffectLease>;
    Rc<TooltipOverlay> overlay;
    NodeRef anchor;
    TooltipContent content;
    TooltipOptions options;
    Serial owner { new_session() };
    UiSession *session {};
    UiId target;
    MotionRegistration driver;
    Binding availability;
    Option<TooltipTrigger> trigger;
    Option<Serial> deadline;
    bool pending_hover {};

    void wake() {
        if (session)
            (void)session->motion().request(driver.id);
    }

    void hide(bool immediately = false) {
        pending_hover = false;
        trigger = None();
        deadline = None();
        overlay.get()->hide(owner, immediately);
    }

    void show(TooltipTrigger next) {
        if (!options.enabled)
            return;
        pending_hover = false;
        trigger = Some(next);
        deadline = None();
        overlay.get()->show(owner, anchor, content, options);
        if (next == TooltipTrigger::Keyboard && !options.interactive)
            wake();
    }

    void hover(bool inside) {
        if (!options.enabled)
            return;
        if (inside) {
            if (pending_hover || trigger == Some(TooltipTrigger::Hover))
                return;
            if (options.hover_delay_ns == 0) {
                show(TooltipTrigger::Hover);
                return;
            }
            pending_hover = true;
            deadline = None();
            wake();
        } else if ((trigger == Some(TooltipTrigger::Hover) && !options.interactive) || pending_hover) {
            hide();
        }
    }

    void focus_changed(FocusState state) {
        if (!state.has_focus) {
            const auto showing = overlay->entry && overlay->entry->owner == owner && !overlay->entry->closing;
            if (trigger == Some(TooltipTrigger::Keyboard) && (!options.interactive || !showing))
                hide();
            return;
        }
        if (session->input().input_mode() == InputMode::Keyboard && session->input().contacts().is_empty() && !trigger)
            show(TooltipTrigger::Keyboard);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto hover = pending_hover;
        if (!hover && (options.interactive || trigger != Some(TooltipTrigger::Keyboard)))
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!deadline)
            deadline = Some(after(now, hover ? options.hover_delay_ns : keyboard_timeout));
        if (now < *deadline) {
            rstd_try(context.request_tick(*deadline));
            return Ok(MotionStatus::Running);
        }
        if (hover) {
            if (session->input().pointer_available(target))
                show(TooltipTrigger::Hover);
            else
                hide(true);
        } else
            hide();
        return Ok(MotionStatus::Idle);
    }

    void detach() {
        availability.disconnect();
        driver.binding.disconnect();
        hide(true);
        session = nullptr;
    }
};

struct TooltipAnimation {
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
auto TooltipAnchor::attach(BehaviorContext &context, Weak<TooltipAnchor> weak) -> ComposeResult<EffectLease> {
    session = &context.session();
    target = context.target();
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
    geometry = rstd_try(document.on_geometry_changed(target, target, [weak = weak.clone()](const auto &relative) {
        if (auto live = weak.upgrade(); live && relative) {
            auto &state = *live->get();
            const auto size = Size { relative->bounds.width,
                                     relative->bounds.height };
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
struct PassiveTooltipInput {
    using Node = PassiveTooltipInput;
    Weak<TooltipAnchor> anchor;

    auto create() const -> ComposeResult<Node> { return Ok(Node { anchor.clone() }); }
    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty {}); }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        auto binding = rstd_try(context.session().input().on_passive_hover_changed(context.target(),
                                    [weak = anchor.clone()](bool inside) {
                                        if (auto live = weak.upgrade())
                                            live->get()->hover(inside);
                                    }),
                                Err(effect_error(_e)));
        return Ok(EffectLease([binding = rstd::move(binding)]() mutable { binding.disconnect(); }));
    }
};

struct ActiveTooltipInput {
    using Node = ActiveTooltipInput;
    Weak<TooltipAnchor> anchor;

    auto create() const -> ComposeResult<Node> { return Ok(Node { anchor.clone() }); }
    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty {}); }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        auto &session = context.session();
        auto &input = session.input();
        const auto target = context.target();
        auto events = context.document().bindings().make();
        const auto guard = events.guard();
        for (auto type : { EventType::PointerEnter, EventType::PointerLeave })
            rstd_try(input.on(target, type, guard, [weak = anchor.clone()](auto &, const auto &event) {
                if (event.input.pointer_kind == PointerKind::Mouse)
                    if (auto live = weak.upgrade())
                        live->get()->hover(event.input.type == EventType::PointerEnter);
            }),
                     Err(effect_error(_e)));
        rstd_try(input.on(target, EventType::PointerDown, guard, [weak = anchor.clone()](auto &, const auto &) {
            if (auto live = weak.upgrade())
                live->get()->hide();
        }, RoutePhase::Capture),
                 Err(effect_error(_e)));
        auto focus = rstd_try(input.on_focus_changed(target, [weak = anchor.clone()](const FocusState &state) {
            if (auto live = weak.upgrade())
                live->get()->focus_changed(state);
        }),
                              Err(effect_error(_e)));
        auto long_press = rstd_try(bind_tooltip_long_press(
            session, target, Action<void(bool)> { [weak = anchor.clone()](bool pressed) {
                if (auto live = weak.upgrade()) {
                    if (pressed)
                        live->get()->show(TooltipTrigger::LongPress);
                    else if (live->get()->trigger == Some(TooltipTrigger::LongPress))
                        live->get()->hide();
                }
            } }));
        if (auto live = anchor.upgrade()) {
            if (input.hovered(target))
                live->get()->hover(true);
            live->get()->focus_changed(input.focus_state(target));
        }
        return Ok(EffectLease([events = rstd::move(events), focus = rstd::move(focus),
                               long_press = rstd::move(long_press)]() mutable {
            long_press.close();
            focus.disconnect();
            events.disconnect();
        }));
    }
};

struct TooltipTriggerBinding {
    struct Node {
        Rc<TooltipAnchor> state;

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            return state.get()->attach(context, state.downgrade());
        }
    };

    Rc<TooltipOverlay> overlay;
    NodeRef anchor;
    TooltipContent content;
    TooltipOptions options;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { make_rc<TooltipAnchor>(TooltipAnchor { .overlay = overlay.clone(), .anchor = anchor,
                                                               .content = content, .options = options }) });
    }

    auto delegates(const Node &node, ModifierDelegates &children) const -> ComposeResult<empty> {
        if (options.enabled) {
            if (options.passive_hover)
                children.add(PassiveTooltipInput { node.state.downgrade() });
            else
                children.add(ActiveTooltipInput { node.state.downgrade() });
        }
        return Ok(empty {});
    }

    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        auto &state = *node.state.get();
        if (state.overlay.get() != overlay.get())
            state.hide(true);
        const auto previous = state.options;
        state.overlay = overlay.clone();
        state.anchor = anchor;
        state.options = options;
        state.content = content;
        const auto lost_active_trigger = options.passive_hover && state.trigger && state.trigger != Some(TooltipTrigger::Hover);
        const auto left_hover_region = previous.passive_hover && !options.passive_hover && state.session &&
                                       (state.pending_hover || state.trigger == Some(TooltipTrigger::Hover)) &&
                                       !state.session->input().hovered(state.target);
        if (!options.enabled || lost_active_trigger || left_hover_region) {
            state.hide(true);
            return Ok(empty {});
        }
        if ((state.pending_hover && previous.hover_delay_ns != options.hover_delay_ns) ||
            (state.trigger == Some(TooltipTrigger::Keyboard) && previous.interactive && !options.interactive)) {
            state.deadline = None();
            state.wake();
        }
        state.overlay.get()->update(state.owner, content, options);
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
        entry.anchor,
        Action<Point(Rect, Rect, Size)> { [placement = entry.options](Rect anchor, Rect area, Size extent) {
            return tooltip_position(anchor, area, extent, placement);
        } } });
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

auto tooltip_host(Content body, source_location source) -> Element {
    auto revision = compose::state<Serial>(0);
    (void)compose::read(revision.value());
    auto overlay =
        require(remember<Rc<TooltipOverlay>>([revision] {
                    return rstd::rc::make_rc<TooltipOverlay>(revision);
                }).get())
            ->clone();
    NodeRef panel;
    Vec<Element> layers;
    if (overlay->entry) {
        const auto &entry = *overlay->entry;
        const auto scope = TooltipScope { Action<void()> { [weak = overlay.downgrade(), activation = entry.activation] {
            if (auto live = weak.upgrade())
                live->get()->close_activation(activation);
        } } };
        auto bubble = entry.content.compose(compose::Key { entry.activation }, scope, source);
        layers.push(tooltip_popup(overlay, entry, rstd::move(bubble), panel, require(current_theme()).motion, source));
    }
    return window_popup_host(provide({ local_tooltip_host.provides(StableValue { TooltipEnvironment { overlay.clone() } }) },
                                     rstd::move(body),
                                     source),
                             rstd::move(layers),
                             source)
        .behavior(TooltipKeys { overlay, panel });
}

auto tooltip_box(Element anchor, TooltipContent content, TooltipOptions options, source_location source) -> Element {
    if (!finite(options.gap) || options.gap < 0 || unsigned(options.placement) > unsigned(TooltipPlacement::End))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    auto overlay = compose::read(local_tooltip_host).value().value.overlay.clone();
    if (!overlay)
        return anchor;
    auto reference = compose::node();
    auto style = NodeStyle { .layout = anchor.data().style.layout, .hit_self = false };
    style.layout.padding = style.layout.gap = 0;
    auto trigger = compose::Stack { { rstd::move(anchor) }, source }.style(style).reference(reference);
    return rstd::move(trigger).behavior(TooltipTriggerBinding { overlay, reference, rstd::move(content), options });
}
} // namespace vui::material3
