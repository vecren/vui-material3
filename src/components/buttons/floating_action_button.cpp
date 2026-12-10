module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.floating_action_button;
import :components.buttons.button_surface;
import :components.options;
import :styles.theme;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
struct FabVisibilityMotionState {
    auto attach(BehaviorContext &context, Weak<FabVisibilityMotionState> receiver) -> ComposeResult<EffectLease>;

    compose::State<bool> layout_active;
    FloatingActionButtonVisibilityOptions options;
    MotionScheme scheme;
    SpringTransition spatial, effects;
    MotionRegistration driver;
    PresentationLease presentation;
    UiId visual;
    Size size;
    Serial time {}, started {};
    Scalar from_spatial, from_effects;
    bool visible, occupies_space;

    auto amount(const SpringTransition &spring, Scalar from, Serial now) const -> Scalar {
        if (!options.duration_ns)
            return spring.sample(now).value;
        const auto duration = *options.duration_ns;
        const auto target = visible ? Scalar(1) : Scalar(0);
        const auto elapsed = now - started;
        return elapsed >= duration ? target : from + (target - from) * (Scalar(elapsed) / Scalar(duration));
    }

    void retarget(bool next, FloatingActionButtonVisibilityOptions config, MotionScheme scheme, Serial now) {
        from_spatial = amount(spatial, from_spatial, now);
        from_effects = amount(effects, from_effects, now);
        if (!config.duration_ns) {
            if (options.duration_ns) {
                spatial.snap(from_spatial, now);
                effects.snap(from_effects, now);
            }
            const Scalar target = next ? 1 : 0;
            spatial.retarget(target, now, config.scale_spring.unwrap_or(scheme.fast_spatial));
            effects.retarget(target, now, config.alpha_spring.unwrap_or(scheme.fast_effects));
        }
        visible = next;
        occupies_space |= next;
        options = config;
        this->scheme = scheme;
        time = started = now;
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        const auto spatial_amount = amount(spatial, from_spatial, time);
        const auto hidden = 1 - spatial_amount;
        const auto opacity = min(Scalar(1), max(Scalar(0), amount(effects, from_effects, time)));
        const auto scale = max(Scalar(0), options.hidden_scale + (1 - options.hidden_scale) * spatial_amount);
        const auto origin = [](Scalar size, Alignment alignment) {
            return alignment == Alignment::Center ? size / 2 : alignment == Alignment::End ? size
                                                                                           : 0;
        };
        const auto x = origin(size.width, options.horizontal_origin);
        const auto y = origin(size.height, options.vertical_origin);
        PresentationBatch frame;
        frame.transform(visual,
                        { scale, 0, 0, scale, (1 - scale) * (options.right_to_left ? size.width - x : x) + options.hidden_offset.x * hidden, (1 - scale) * y + options.hidden_offset.y * hidden });
        frame.opacity(visual, opacity);
        rstd_try(context.write(presentation, frame));

        constexpr Serial interval = 8'333'333;
        auto delay = interval;
        bool scale_running, alpha_running;
        if (options.duration_ns) {
            const auto duration = *options.duration_ns;
            const auto remaining = duration - min(duration, time - started);
            const auto target = visible ? Scalar(1) : Scalar(0);
            scale_running = remaining && from_spatial != target;
            alpha_running = remaining && from_effects != target;
            delay = min(delay, remaining);
        } else {
            scale_running = spatial.running(time);
            alpha_running = effects.running(time);
        }
        if (!visible && !alpha_running && occupies_space) {
            if (layout_active.set(false).is_err())
                return Err(MotionError::Unavailable);
            occupies_space = false;
        }
        if (scale_running || alpha_running) {
            rstd_try(context.request_tick(time + min(delay, ~Serial {} - time)));
            return Ok(MotionStatus::Running);
        }
        return Ok(MotionStatus::Idle);
    }
};

struct FabMotionState {
    auto attach(BehaviorContext &context, Weak<FabMotionState> receiver) -> ComposeResult<EffectLease>;

    compose::State<Scalar> progress;
    SpringTransition spring;
    MotionRegistration binding;
    Serial sampled {};
    Scalar published;

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        sampled = max(sampled, context.now_ns());
        const auto amount = min(Scalar(1), max(Scalar(0), spring.sample(sampled).value));
        if (amount != published) {
            if (progress.set(amount).is_err())
                return Err(MotionError::Unavailable);
            published = amount;
        }
        if (!spring.running(sampled))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(sampled <= ~Serial {} - interval ? sampled + interval : ~Serial {}));
        return Ok(MotionStatus::Running);
    }
};

struct FabRevealState {
    Scalar progress;
    Alignment origin;

    auto clips() const -> bool { return progress < 1; }

    auto aligned_start(Scalar remaining) const -> Scalar {
        if (origin == Alignment::End)
            return remaining;
        return origin == Alignment::Center ? remaining / 2 : 0;
    }

    auto measure(ModifierMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        auto size = rstd_try(context.measure_content(limits));
        size.width *= progress;
        return Ok(size);
    }

    auto arrange(ModifierArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto width = context.desired_content().width;
        return context.place_content(
            { { aligned_start(size.width - width), 0, width, size.height }, { width, size.height }, {} });
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        if (!clips())
            return context.draw_content();
        auto &paint = context.paint();
        const auto size = paint.size();
        auto &canvas = paint.canvas();
        canvas.save();
        canvas.clip(Shape::rectangle({ 0, 0, size.width, size.height }));
        auto result = context.draw_content();
        canvas.restore();
        return result;
    }
};

template <class Items>
auto menu_item_index(const Items &items, const Option<compose::Key> &key, usize index) -> Option<usize> {
    if (index < items.len() && items[index].key == key)
        return Some(usize(index));
    if (key) {
        for (usize i; i < items.len(); ++i)
            if (items[i].key == key)
                return Some(usize(i));
    }
    return None();
}

auto copy_menu_key(const Option<compose::Key> &key) -> Option<compose::Key> {
    return key ? Some(compose::Key(*key)) : None<compose::Key>();
}

struct FabMenuItemFrame {
    Option<compose::Key> key;
    Scalar width {}, alpha {};

    auto operator==(const FabMenuItemFrame &) const -> bool = default;
};

struct FabMenuItemMotion {
    Option<compose::Key> key;
    SpringTransition width, alpha;
};

struct FabMenuMotionState {
    auto attach(BehaviorContext &context, Weak<FabMenuMotionState> receiver) -> ComposeResult<EffectLease>;

    compose::State<Vec<FabMenuItemFrame>> frame;
    rstd::rc::Rc<Vec<Element>> items;
    Vec<FabMenuItemMotion> motion;
    MotionScheme scheme;
    SpringTransition count;
    MotionRegistration binding;
    Serial time {};
    bool opened {};

    void reconcile(const Vec<Element> &children, Scalar initial) {
        Vec<FabMenuItemMotion> updated;
        for (usize i; i < children.len(); ++i) {
            const auto &key = children[i].data().key;
            if (auto old = menu_item_index(motion, key, i))
                updated.push({ copy_menu_key(key), motion[*old].width, motion[*old].alpha });
            else
                updated.push({ copy_menu_key(key), SpringTransition(initial), SpringTransition(initial) });
        }
        motion = rstd::move(updated);
    }

    auto publish() -> Result<bool, MotionError> {
        if (!opened)
            return Ok(false);
        const auto current = count.sample(time);
        const auto length = motion.len().to_primitive();
        const auto visible =
            usize(static_cast<Index>(min(Scalar(1), max(Scalar(0), current.value)) * Scalar(length) + .5));
        bool running = count.running(time);
        Vec<FabMenuItemFrame> next;
        for (usize i; i < motion.len(); ++i) {
            auto &item = motion[i];
            const Scalar target = i + visible >= motion.len() ? 1 : 0;
            item.width.retarget(target, time, scheme.fast_spatial);
            item.alpha.retarget(target, time, scheme.fast_effects);
            const auto width = item.width.sample(time);
            const auto alpha = item.alpha.sample(time);
            running |= item.width.running(time) || item.alpha.running(time);
            next.push(
                { copy_menu_key(item.key), max(Scalar(0), width.value), min(Scalar(1), max(Scalar(0), alpha.value)) });
        }
        if (frame.set(rstd::move(next)).is_err())
            return Err(MotionError::Unavailable);
        return Ok(running);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        if (!rstd_try(publish()))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(min(time, ~Serial {} - interval) + interval));
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
using vui::material3::FabVisibilityMotionState;
using vui::material3::FabMotionState;
using vui::material3::FabMenuMotionState;
using vui::material3::FabRevealState;

template <>
struct Impl<vui::MotionDriver, FabVisibilityMotionState> : ImplBase<FabVisibilityMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::MotionDriver, FabMotionState> : ImplBase<FabMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::MotionDriver, FabMenuMotionState> : ImplBase<FabMenuMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::LayoutModifier, FabRevealState> : ImplBase<FabRevealState> {
    auto measure(vui::ModifierMeasureContext &context, vui::LayoutConstraints limits)
        -> Result<vui::Size, vui::UiError> {
        return self().measure(context, limits);
    }
    auto arrange(vui::ModifierArrangeContext &context, vui::Size size) -> Result<empty, vui::UiError> {
        return self().arrange(context, size);
    }
};
template <>
struct Impl<vui::DrawModifier, FabRevealState> : ImplBase<FabRevealState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
}

namespace vui::material3 {
using namespace tokens;

auto FabMenuMotionState::attach(BehaviorContext &context, Weak<FabMenuMotionState> receiver) -> ComposeResult<EffectLease> {
    binding = rstd_try(context.session().motion().bind(receiver),
                       Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    rstd_try(publish(), Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
    return Ok(EffectLease([receiver] {
        if (auto current = receiver.upgrade())
            current->get()->binding.binding.disconnect();
    }));
}

auto FabMotionState::attach(BehaviorContext &context, Weak<FabMotionState> receiver) -> ComposeResult<EffectLease> {
    binding = rstd_try(context.session().motion().bind(receiver),
                       Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    return Ok(EffectLease([receiver] {
        if (auto current = receiver.upgrade())
            current->get()->binding.binding.disconnect();
    }));
}

auto FabVisibilityMotionState::attach(BehaviorContext &context, Weak<FabVisibilityMotionState> receiver) -> ComposeResult<EffectLease> {
    auto &document = context.document();
    auto &motion = context.session().motion();
    visual = context.target();
    const PropertyKey properties[] { { visual, PresentationProperty::Transform },
                                     { visual, PresentationProperty::Opacity } };
    presentation =
        rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    if (visible) {
        PresentationBatch initial;
        initial.opacity(visual, 1);
        rstd_try(document.write_presentation(presentation, initial),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    } else {
        rstd_try(layout_active.set(false));
    }
    driver = rstd_try(motion.bind(receiver), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    auto geometry =
        rstd_try(document.on_geometry_changed(visual, visual, [receiver, &motion](const Option<RelativeGeometry> &value) {
            auto live = receiver.upgrade();
            if (!live || !value)
                return;
            auto &state = *live->get();
            const Size size { value->bounds.width, value->bounds.height };
            if (state.size != size) {
                state.size = size;
                (void)motion.request(state.driver.id);
            }
        }),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([receiver, geometry = rstd::move(geometry)]() mutable {
        geometry.disconnect();
        if (auto live = receiver.upgrade())
            live->get()->driver.binding.disconnect();
    }));
}

namespace {
struct FabVisibilityAnchor {
    bool occupies_space;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto size = rstd_try(context.measure_child(usize(), { limits.max_width, limits.max_height }));
        return Ok(occupies_space ? size : Size {});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (!occupies_space)
            size = rstd_try(context.desired_child(usize()));
        return context.arrange_child(usize(), { 0, 0, size.width, size.height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        style.hit_self = false;
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct FabVisibilityMotion {
    using Node = FabVisibilityMotionState;
    compose::State<bool> layout_active;
    FloatingActionButtonVisibilityOptions options;
    MotionScheme scheme;
    bool visible;

    auto create() const -> ComposeResult<Node> {
        const Scalar initial = visible ? 1 : 0;
        return Ok(Node { .layout_active = layout_active,
                         .options = options,
                         .scheme = scheme,
                         .spatial = SpringTransition(initial),
                         .effects = SpringTransition(initial),
                         .from_spatial = initial,
                         .from_effects = initial,
                         .visible = visible,
                         .occupies_space = visible });
    }

    auto retarget(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto now = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
        state.retarget(visible, options, scheme, now);
        rstd_try(context.session().motion().request(state.driver.id),
                 Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty {});
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (!state.driver.binding.alive())
            return Ok(empty {});
        if (visible == state.visible && options == state.options && scheme == state.scheme)
            return Ok(empty {});
        return retarget(state, context);
    }
};

struct FabMotion {
    using Node = FabMotionState;
    compose::State<Scalar> progress;
    SpringSpec spring;
    Scalar target;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { .progress = progress, .spring = SpringTransition(target), .published = target });
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto time = max(state.sampled, context.document().animation_sample_time().unwrap_or(state.sampled));
        if (!state.spring.retarget(target, time, spring) || !state.spring.running(time))
            return Ok(empty {});
        state.sampled = time;
        rstd_try(context.session().motion().request(state.binding.id),
                 Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        return Ok(empty {});
    }
};

struct FabReveal {
    using Node = FabRevealState;
    Scalar progress;
    Alignment origin;

    auto eq(const FabReveal &other) const noexcept -> bool { return progress == other.progress && origin == other.origin; }
    auto ne(const FabReveal &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node { progress, origin }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = { progress, origin };
        return Ok(empty {});
    }
};

struct FabMenuMotion {
    using Node = FabMenuMotionState;
    compose::State<Vec<FabMenuItemFrame>> frame;
    rstd::rc::Rc<Vec<Element>> items;
    MotionScheme scheme;
    bool expanded;

    auto create() const -> ComposeResult<Node> {
        const Scalar target = expanded ? 1 : 0;
        Node state { frame, items, {}, scheme, SpringTransition(target), {}, 0, expanded };
        state.reconcile(*items, target);
        return Ok(rstd::move(state));
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const Scalar target = expanded ? 1 : 0;
        const bool changed = state.items.get() != items.get();
        if (!changed && state.count.target() == target && state.scheme == scheme)
            return Ok(empty {});
        state.scheme = scheme;
        if (changed) {
            state.reconcile(*items, 0);
            state.items = items;
        }
        const bool first_open = expanded && !state.opened;
        state.opened |= expanded;
        state.time = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
        state.count.retarget(target, state.time, scheme.slow_effects);
        if (first_open)
            rstd_try(state.publish(), Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        if (state.opened)
            rstd_try(context.session().motion().request(state.binding.id),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        return Ok(empty {});
    }
};

template <class F>
auto animate_fab(bool active, SpringSpec spring, F view, source_location source) -> Element {
    const auto target = active ? Scalar(1) : Scalar(0);
    auto content = Content { [target, spring, view = rstd::move(view)](CompositionContext &context) -> Element {
        auto progress = compose::state(target);
        auto value = compose::read(progress.value());
        auto result = view(context, value.value());
        return rstd::move(result).behavior(FabMotion { progress, spring, target });
    } };
    return compose::Stack { { content.compose(compose::Key { "fab-motion"_str }, source) }, source }.style(
        NodeStyleBuilder {}.hit_self(false).build());
}

struct FabMetrics {
    Scalar size, icon, leading, trailing, spacing;
    ShapeRole shape;
    TypographyRole typography;
};

constexpr FabMetrics fab_sizes[] {
    { FabSmallTokens::ContainerHeight, FabSmallTokens::IconSize, ExtendedFabSmallTokens::LeadingSpace, ExtendedFabSmallTokens::TrailingSpace, ExtendedFabSmallTokens::IconLabelSpace, FabSmallTokens::ContainerShape, TypographyRole::TitleMedium },
    { FabBaselineTokens::ContainerHeight, FabBaselineTokens::IconSize, 16, 20, 12, FabBaselineTokens::ContainerShape, ExtendedFabSmallTokens::LabelText },
    { FabMediumTokens::ContainerHeight, FabMediumTokens::IconSize, ExtendedFabMediumTokens::LeadingSpace, ExtendedFabMediumTokens::TrailingSpace, ExtendedFabMediumTokens::IconLabelSpace, FabMediumTokens::ContainerShape, ExtendedFabMediumTokens::LabelText },
    { FabLargeTokens::ContainerHeight, FabLargeTokens::IconSize, ExtendedFabLargeTokens::LeadingSpace, ExtendedFabLargeTokens::TrailingSpace, ExtendedFabLargeTokens::IconLabelSpace, FabLargeTokens::ContainerShape, ExtendedFabLargeTokens::LabelText },
};

struct FabColorRoles {
    ColorRole container, content;
};
constexpr FabColorRoles fab_colors[] {
    { FabPrimaryContainerTokens::ContainerColor, FabPrimaryContainerTokens::IconColor },
    { FabPrimaryTokens::ContainerColor, FabPrimaryTokens::IconColor },
    { FabSecondaryContainerTokens::ContainerColor, FabSecondaryContainerTokens::IconColor },
    { FabSecondaryTokens::ContainerColor, FabSecondaryTokens::IconColor },
    { ColorRole::TertiaryContainer, ColorRole::OnTertiaryContainer },
    { FabTertiaryTokens::ContainerColor, FabTertiaryTokens::IconColor },
};

auto valid_options(const FloatingActionButtonOptions &options) -> bool {
    return unsigned(options.size) <= unsigned(FloatingActionButtonSize::Large) &&
           unsigned(options.color) <= unsigned(FloatingActionButtonColor::Tertiary);
}

auto disabled_color(Color value, float opacity) -> Color {
    return value.modulate({ opacity, opacity, opacity, opacity });
}

auto fab_style(const Theme &theme, const FloatingActionButtonOptions &options, FabMetrics metrics) -> ButtonStyle {
    const auto colors = fab_colors[unsigned(options.color)];
    auto style = button_style(theme, ButtonVariant::Filled);
    style.container = options.container_color ? *options.container_color : theme.colors.get(colors.container);
    auto default_content = options.container_color
                               ? content_color_for(theme.colors, style.container).unwrap_or(theme.colors.on_surface)
                               : theme.colors.get(colors.content);
    style.content = options.content_color ? *options.content_color : default_content;
    style.disabled_container = disabled_color(theme.colors.on_surface, .12f);
    style.disabled_content = disabled_color(theme.colors.on_surface, .38f);
    style.content_padding = {};
    style.elevation = options.elevation ? *options.elevation
                                        : ButtonElevation { FabPrimaryContainerTokens::ContainerElevation,
                                                            FabPrimaryContainerTokens::PressedContainerElevation,
                                                            FabPrimaryContainerTokens::FocusedContainerElevation,
                                                            FabPrimaryContainerTokens::HoveredContainerElevation,
                                                            0 };
    if (style.container == theme.colors.surface)
        style.container = surface_color_at_elevation(theme.colors, style.elevation.normal);
    style.minimum_width = metrics.size;
    style.container_height = metrics.size;
    return style;
}

auto scope_for(const Theme &theme, const FloatingActionButtonOptions &options, const ButtonStyle &style,
               FabMetrics metrics) -> ButtonContentScope {
    auto format = theme.typography.get(metrics.typography).format();
    if (options.right_to_left)
        format.direction = TextDirection::RightToLeft;
    return { options.enabled ? style.content : style.disabled_content, format, metrics.icon, metrics.spacing };
}

auto fab(Element content, ref<str> label, ClickAction clicked, ButtonStyle style, ShapeSpec shape, const Theme &theme,
         const FloatingActionButtonOptions &options, source_location source, Option<bool> checked = {},
         bool animate_configuration = true, Option<ButtonWidthReveal> width_reveal = {}) -> Element {
    auto interaction_source = options.interaction_source ? Some(ButtonInteractionSource(*options.interaction_source))
                                                         : None<ButtonInteractionSource>();
    ButtonOptions button { .enabled = options.enabled,
                           .interaction_source = rstd::move(interaction_source),
                           .indication = options.indication,
                           .right_to_left = options.right_to_left };
    return button_surface(rstd::move(content), rstd::move(clicked), style, { shape, shape }, theme.motion, button, source, animate_configuration, {}, width_reveal)
        .modifier(compose::Modifier {}.then(semantics({
            .label = Some(String::make(label)),
            .checked = rstd::move(checked),
        })));
}

auto icon_box(Element icon, Scalar extent) -> Element {
    return compose::Stack { rstd::move(icon) }.style(NodeStyleBuilder {}
                                                         .width(extent)
                                                         .height(extent)
                                                         .horizontal(Alignment::Center)
                                                         .vertical(Alignment::Center)
                                                         .hit_self(false)
                                                         .build());
}

auto reveal_label(Element content, Scalar amount, Alignment origin) -> Element {
    return compose::Stack { rstd::move(content) }
        .style(NodeStyleBuilder {}
                   .vertical(Alignment::Center)
                   .hit_self(false)
                   .opacity(amount)
                   .visible(amount > 0)
                   .hit_test_visible(false)
                   .build())
        .behavior(FabReveal { amount, origin });
}

struct FabMenuLayout {
    bool visible;
    static constexpr auto gap = FabMenuBaselineTokens::CloseButtonBetweenSpace;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto trigger_index = context.child_count() - usize(1);
        LayoutConstraints child { limits.max_width, limits.max_height };
        const auto trigger = rstd_try(context.measure_child(trigger_index, child));
        if (trigger_index == usize())
            return Ok(Size(trigger));
        if (child.max_height)
            child.max_height = Some(max(Scalar(0), *child.max_height - trigger.height - gap));
        const auto items = rstd_try(context.measure_child(usize(), child));
        const auto space = visible && items.height > 0 ? items.height + gap : 0;
        return Ok(Size { max(items.width, trigger.width), trigger.height + space });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto trigger_index = context.child_count() - usize(1);
        const auto trigger = rstd_try(context.desired_child(trigger_index));
        const auto trigger_height = min(size.height, trigger.height);
        const auto trigger_y = size.height - trigger_height;
        if (trigger_index != usize()) {
            const auto items = rstd_try(context.desired_child(usize()));
            const auto fits = !visible || trigger_height + (items.height + gap) <= size.height;
            const auto items_height = fits ? items.height : max(Scalar(0), trigger_y - gap);
            rstd_try(context.arrange_child(usize(), { 0, 0, size.width, items_height }));
        }
        return context.arrange_child(trigger_index, { 0, trigger_y, size.width, trigger_height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

const CompositionLocal<StableValue<Option<ButtonWidthReveal>>> fab_menu_width { StableValue { None<ButtonWidthReveal>() } };

auto menu_items(const Vec<Element> &items, const Vec<FabMenuItemFrame> &frame, bool expanded, bool visible,
                FloatingActionButtonMenuOptions options) -> Element {
    Vec<Element> children;
    for (usize index {}; index < items.len(); ++index) {
        const auto &item = items[index];
        const auto &key = item.data().key;
        const auto at = menu_item_index(frame, key, index);
        const auto alpha = at ? frame[*at].alpha : 0;
        const auto width = at ? frame[*at].width : 0;
        const bool enabled = expanded && alpha > 0 && width > 0;
        auto content =
            provide({ fab_menu_width.provides(StableValue { Some(ButtonWidthReveal { width, options.horizontal }) }) }, item);
        auto tile = compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}
                                                                     .horizontal(options.horizontal)
                                                                     .hit_self(false)
                                                                     .visible(alpha > 0)
                                                                     .opacity(alpha)
                                                                     .enabled(enabled)
                                                                     .hit_test_visible(enabled)
                                                                     .build());
        auto entry = with_semantics(rstd::move(tile), { .exclude_subtree = !enabled });
        children.push(key ? rstd::move(entry).key(*key) : rstd::move(entry));
    }
    auto content = compose::Column { rstd::move(children) }.gap(FabMenuBaselineTokens::ItemBetweenSpace);
    return scroll_view(rstd::move(content),
                       { .motion = { .enabled = true },
                         .user_scroll_enabled = expanded,
                         .viewport_layout = { .fit_width = true, .fit_height = true, .clip_when_fits = false } })
        .style(NodeStyleBuilder {}
                   .max_height(options.max_items_height)
                   .horizontal(options.horizontal)
                   .visible(visible)
                   .hit_self(false)
                   .hit_test_visible(expanded && visible)
                   .build());
}

auto mix(Scalar a, Scalar b, Scalar fraction) -> Scalar { return a + (b - a) * fraction; }
auto mix(Color a, Color b, Scalar fraction) -> Color {
    const auto amount = float(fraction);
    return { a.r + (b.r - a.r) * amount, a.g + (b.g - a.g) * amount, a.b + (b.b - a.b) * amount, a.a + (b.a - a.a) * amount };
}
auto mix(CornerRadii a, CornerRadii b, Scalar fraction) -> CornerRadii {
    return { mix(a.top_left, b.top_left, fraction), mix(a.top_right, b.top_right, fraction), mix(a.bottom_right, b.bottom_right, fraction), mix(a.bottom_left, b.bottom_left, fraction) };
}

auto inside(const InputSnapshot &snapshot, UiId target, const NodeRef &root) -> bool {
    auto expected = root.id();
    if (expected.is_err())
        return false;
    for (auto *visual = snapshot.get(target); visual;) {
        if (visual->id == *expected)
            return true;
        visual = visual->parent ? snapshot.get(*visual->parent) : nullptr;
    }
    return false;
}

auto first_focusable(const EventRouter &input, const InputSnapshot &snapshot, const NodeRef &root) -> Option<UiId> {
    const auto id = root.id();
    if (id.is_err())
        return {};
    for (const auto candidate : input.focus_candidates())
        if (input_descendant(snapshot, *id, candidate))
            return Some(UiId(candidate));
    return {};
}

struct FabMenuKeys {
    using Node = FabMenuKeys;
    ClickAction dismiss;
    NodeRef trigger, items;
    bool expanded;
    bool visible;
    EventRouter *input {};

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.input && state.expanded && !expanded) {
            const auto snapshot = state.input->snapshot();
            const auto focused = state.input->focused();
            if (snapshot && focused && inside(*snapshot, *focused, state.items)) {
                auto first = first_focusable(*state.input, *snapshot, trigger);
                if (first)
                    (void)state.input->request_focus(first);
            }
        }
        if (state.visible && !visible) {
            if (auto id = state.items.id())
                (void)ScrollView::set_offset(context.document(), *id, {});
        }
        state.dismiss = dismiss;
        state.trigger = trigger;
        state.items = items;
        state.expanded = expanded;
        state.visible = visible;
        return Ok(empty {});
    }

    void key(EventContext &event, const RoutedEvent &input_event) {
        const auto &key = input_event.input;
        if (!expanded || key.repeat)
            return;
        if (key.key == vui::Key::Escape) {
            event.prevent_default();
            event.stop_propagation();
            dismiss();
            return;
        }
        if (key.key != vui::Key::Down && (key.key != vui::Key::Tab || key.modifiers.shift))
            return;
        const auto snapshot = input->snapshot();
        if (!snapshot || !inside(*snapshot, input_event.target, trigger))
            return;
        auto first = first_focusable(*input, *snapshot, items);
        if (first && input->request_focus(first).is_ok()) {
            event.prevent_default();
            event.stop_propagation();
        }
    }

    auto attach(BehaviorContext &context, Weak<Node> self) -> ComposeResult<EffectLease> {
        input = &context.session().input();
        auto listener = context.session().input().bind_on(
            context.target(),
            EventType::KeyDown,
            self,
            [](Node &state, EventContext &event, const RoutedEvent &input) {
                state.key(event, input);
            },
            RoutePhase::Capture);
        if (listener.is_err()) {
            auto error = ComposeError(ComposeStage::Input);
            error.input = Some(listener.unwrap_err());
            return Err(rstd::move(error));
        }
        return Ok(EffectLease([binding = listener.unwrap()]() mutable {
            binding.disconnect();
        }));
    }
};
} // namespace

namespace {
struct NamedFabTag {};
struct NamedExtendedFabTag {};
struct NamedToggleFabTag {};

void apply_fab_option(const FloatingActionButtonArg &argument, FloatingActionButtonOptions &options,
                      compose::Modifier &modifier, unsigned &seen, source_location source) {
    const auto tag = argument.tag();
    detail::check_named_option(seen, unsigned(tag), "Duplicate FAB option"_str, source);
    switch (tag) {
    case FloatingActionButtonArg::Tag::Enabled:
        options.enabled = argument.as_Enabled().value;
        break;
    case FloatingActionButtonArg::Tag::Size:
        options.size = argument.as_Size().value;
        break;
    case FloatingActionButtonArg::Tag::ColorVariant:
        options.color = argument.as_ColorVariant().value;
        break;
    case FloatingActionButtonArg::Tag::ContainerColor:
        options.container_color = Some(Color(argument.as_ContainerColor().value));
        break;
    case FloatingActionButtonArg::Tag::ContentColor:
        options.content_color = Some(Color(argument.as_ContentColor().value));
        break;
    case FloatingActionButtonArg::Tag::Shape:
        options.shape = Some(ShapeSpec(argument.as_Shape().value));
        break;
    case FloatingActionButtonArg::Tag::Elevation:
        options.elevation = Some(ButtonElevation(argument.as_Elevation().value));
        break;
    case FloatingActionButtonArg::Tag::InteractionSource:
        options.interaction_source = Some(ButtonInteractionSource(argument.as_InteractionSource().value));
        break;
    case FloatingActionButtonArg::Tag::Indication:
        options.indication = argument.as_Indication().value;
        break;
    case FloatingActionButtonArg::Tag::RightToLeft:
        options.right_to_left = argument.as_RightToLeft().value;
        break;
    case FloatingActionButtonArg::Tag::Modifier:
        modifier = argument.as_Modifier().value;
        break;
    }
}
} // namespace

auto floating_action_button(FloatingActionButtonRequired required, rstd::initializer_list<FloatingActionButtonArg> arguments,
                            source_location source) -> Element {
    FloatingActionButtonOptions options;
    compose::Modifier modifier;
    unsigned seen {};
    for (const auto &argument : arguments)
        apply_fab_option(argument, options, modifier, seen, source);
    return component<NamedFabTag>(
               detail::named_call_identity(source),
               [label = rstd::move(required.label), clicked = rstd::move(required.on_click), content = rstd::move(required.content), options = rstd::move(options), source](CompositionContext &) {
                   return floating_action_button(label.clone(), content, clicked, rstd::as<rstd::clone::Clone>(options).clone(), source);
               },
               source)
        .modifier(modifier);
}

auto extended_floating_action_button(ExtendedFloatingActionButtonRequired required,
                                     rstd::initializer_list<ExtendedFloatingActionButtonArg> arguments,
                                     source_location source) -> Element {
    ButtonSlots slots { .label = rstd::move(required.label) };
    FloatingActionButtonOptions options;
    compose::Modifier modifier;
    bool expanded = true;
    unsigned seen {}, common_seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        if (tag != ExtendedFloatingActionButtonArg::Tag::Common)
            detail::check_named_option(seen, unsigned(tag), "Duplicate Extended FAB option"_str, source);
        switch (tag) {
        case ExtendedFloatingActionButtonArg::Tag::Common:
            apply_fab_option(argument.as_Common().value, options, modifier, common_seen, source);
            break;
        case ExtendedFloatingActionButtonArg::Tag::Expanded:
            expanded = argument.as_Expanded().value;
            break;
        case ExtendedFloatingActionButtonArg::Tag::Leading:
            slots.leading = Some(ButtonSlot(argument.as_Leading().value));
            break;
        case ExtendedFloatingActionButtonArg::Tag::Trailing:
            slots.trailing = Some(ButtonSlot(argument.as_Trailing().value));
            break;
        case ExtendedFloatingActionButtonArg::Tag::Content:
            slots.content = Some(ButtonSlot(argument.as_Content().value));
            break;
        }
    }
    return component<NamedExtendedFabTag>(
               detail::named_call_identity(source),
               [slots = rstd::move(slots), clicked = rstd::move(required.on_click), expanded, options = rstd::move(options), source](CompositionContext &) {
                   return extended_floating_action_button(rstd::as<rstd::clone::Clone>(slots).clone(), clicked, expanded, rstd::as<rstd::clone::Clone>(options).clone(), source);
               },
               source)
        .modifier(modifier);
}

auto toggle_floating_action_button(ToggleFloatingActionButtonRequired required,
                                   rstd::initializer_list<ToggleFloatingActionButtonArg> arguments,
                                   source_location source) -> Element {
    ToggleFloatingActionButtonOptions options;
    compose::Modifier modifier;
    unsigned seen {}, common_seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        if (tag != ToggleFloatingActionButtonArg::Tag::Common)
            detail::check_named_option(seen, unsigned(tag), "Duplicate Toggle FAB option"_str, source);
        switch (tag) {
        case ToggleFloatingActionButtonArg::Tag::Common:
            apply_fab_option(argument.as_Common().value, options.button, modifier, common_seen, source);
            break;
        case ToggleFloatingActionButtonArg::Tag::CheckedContainerColor:
            options.checked_container_color = Some(Color(argument.as_CheckedContainerColor().value));
            break;
        case ToggleFloatingActionButtonArg::Tag::CheckedContentColor:
            options.checked_content_color = Some(Color(argument.as_CheckedContentColor().value));
            break;
        case ToggleFloatingActionButtonArg::Tag::CheckedSize:
            options.checked_size = Some(Scalar(argument.as_CheckedSize().value));
            break;
        case ToggleFloatingActionButtonArg::Tag::CheckedCornerRadius:
            options.checked_corner_radius = Some(Scalar(argument.as_CheckedCornerRadius().value));
            break;
        case ToggleFloatingActionButtonArg::Tag::CheckedIconSize:
            options.checked_icon_size = Some(Scalar(argument.as_CheckedIconSize().value));
            break;
        case ToggleFloatingActionButtonArg::Tag::Horizontal:
            options.horizontal = argument.as_Horizontal().value;
            break;
        case ToggleFloatingActionButtonArg::Tag::Vertical:
            options.vertical = argument.as_Vertical().value;
            break;
        }
    }
    return component<NamedToggleFabTag>(
               detail::named_call_identity(source),
               [label = rstd::move(required.label), checked = required.checked, changed = rstd::move(required.on_change), content = rstd::move(required.content), options = rstd::move(options), source](CompositionContext &) {
                   return toggle_floating_action_button(label.clone(), checked, changed, content, rstd::as<rstd::clone::Clone>(options).clone(), source);
               },
               source)
        .modifier(modifier);
}

auto floating_action_button(String label, ButtonSlot content, ClickAction clicked, FloatingActionButtonOptions options,
                            source_location source) -> Element {
    if (!valid_options(options))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto theme = vui::compose::require(current_theme());
    const auto metrics = fab_sizes[unsigned(options.size)];
    const auto style = fab_style(theme, options, metrics);
    const auto shape = options.shape ? *options.shape : theme.shapes.get(metrics.shape);
    auto icon = content.compose(compose::Key { "icon"_str }, scope_for(theme, options, style, metrics));
    return fab(icon_box(rstd::move(icon), metrics.icon), label, rstd::move(clicked), style, shape, theme, options, source);
}

auto animate_floating_action_button(bool visible, Element button, FloatingActionButtonVisibilityOptions options,
                                    source_location source) -> Element {
    if (!finite(options.hidden_scale) || options.hidden_scale < 0 || options.hidden_scale > 1 ||
        !finite(options.hidden_offset.x) || !finite(options.hidden_offset.y) ||
        options.horizontal_origin == Alignment::Stretch || options.vertical_origin == Alignment::Stretch ||
        (options.scale_spring && !options.scale_spring->valid()) ||
        (options.alpha_spring && !options.alpha_spring->valid()))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto layout_active = compose::state(visible);
    const auto active = compose::read(layout_active.value()).value();
    if (visible && !active)
        compose::on_commit([layout_active](CommittedContext &) {
            return layout_active.set(true);
        });
    const bool occupies_space = visible || active;
    const auto scheme = options.duration_ns ? MotionScheme {} : vui::compose::require(current_theme()).motion;
    auto visual =
        compose::Stack { { rstd::move(button) }, source }
            .style(NodeStyleBuilder {}
                       .hit_self(false)
                       .visible(occupies_space)
                       .enabled(visible)
                       .hit_test_visible(visible)
                       .opacity(0)
                       .build())
            .behavior(FabVisibilityMotion { layout_active, options, scheme, visible });
    return element(FabVisibilityAnchor { occupies_space },
                   elements({ with_semantics(rstd::move(visual), { .exclude_subtree = !visible }) }),
                   source);
}

auto extended_floating_action_button(ButtonSlots slots, ClickAction clicked, bool expanded,
                                     FloatingActionButtonOptions options, source_location source) -> Element {
    if (!valid_options(options))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto theme = vui::compose::require(current_theme());
    auto metrics = fab_sizes[unsigned(options.size)];
    if (options.size == FloatingActionButtonSize::Small) {
        metrics.size = ExtendedFabSmallTokens::ContainerHeight;
        metrics.shape = ExtendedFabSmallTokens::ContainerShape;
    }
    const auto base = fab_style(theme, options, metrics);
    const auto shape = options.shape ? *options.shape : theme.shapes.get(metrics.shape);
    const bool has_icon = slots.leading.is_some() || slots.trailing.is_some();
    return animate_fab(
        expanded || !has_icon,
        theme.motion.fast_spatial,
        [name = rstd::move(slots.label), leading = rstd::move(slots.leading), trailing = rstd::move(slots.trailing), label_slot = rstd::move(slots.content), clicked, options = rstd::move(options), theme, metrics, base, shape, has_icon, source](CompositionContext &, Scalar progress) -> Element {
            auto style = base;
            const auto regular_minimum = options.size == FloatingActionButtonSize::Regular ? 80 : metrics.size;
            style.minimum_width = mix(metrics.size, regular_minimum, progress);
            auto start = has_icon ? metrics.leading : metrics.trailing;
            auto end = metrics.trailing;
            if (options.right_to_left)
                rstd::swap(start, end);
            style.content_padding = { start * progress, 0, end * progress, 0 };
            auto scope = scope_for(theme, options, style, metrics);
            const auto &left = options.right_to_left ? trailing : leading;
            const auto &right = options.right_to_left ? leading : trailing;
            Vec<Element> content;
            if (left)
                content.push(icon_box(left->compose(compose::Key { "icon"_str }, scope), scope.icon_size)
                                 .key(compose::Key { options.right_to_left ? "trailing"_str : "leading"_str }));
            if (progress > 0) {
                auto label =
                    label_slot
                        ? label_slot->compose(compose::Key { "content"_str }, scope)
                        : compose::text(name.as_str())
                              .format(scope.text_style.view())
                              .color(scope.color)
                              .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
                const auto origin = options.right_to_left ? Alignment::End : Alignment::Start;
                auto width = reveal_label(rstd::move(label), progress, origin);
                content.push(rstd::move(width).key(compose::Key { "label"_str }));
            }
            if (right)
                content.push(icon_box(right->compose(compose::Key { "icon"_str }, scope), scope.icon_size)
                                 .key(compose::Key { options.right_to_left ? "leading"_str : "trailing"_str }));
            return fab(compose::Row { rstd::move(content) }.gap(metrics.spacing * progress), name.as_str(), clicked, style, shape, theme, options, source);
        },
        source);
}

auto toggle_floating_action_button(String label, bool checked, Action<void(bool)> changed,
                                   ToggleFloatingActionButtonSlot content, ToggleFloatingActionButtonOptions options,
                                   source_location source) -> Element {
    auto valid_extent = [](Option<Scalar> extent) {
        return !extent || (finite(*extent) && *extent >= 0);
    };
    if (!valid_options(options.button) || !valid_extent(options.checked_size) ||
        !valid_extent(options.checked_corner_radius) || !valid_extent(options.checked_icon_size) ||
        !valid_alignment(options.horizontal) || !valid_alignment(options.vertical))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto metrics = fab_sizes[unsigned(options.button.size)];
    const auto base = fab_style(theme, options.button, metrics);
    const auto shape = options.button.shape ? *options.button.shape : theme.shapes.get(metrics.shape);
    const auto end_size = options.checked_size.unwrap_or(FabMenuBaselineTokens::CloseButtonContainerHeight);
    const auto end_corner = options.checked_corner_radius.unwrap_or(end_size / 2);
    const auto end_icon = options.checked_icon_size.unwrap_or(FabMenuBaselineTokens::CloseButtonIconSize);
    const auto end_container = options.checked_container_color.unwrap_or(theme.colors.primary);
    const auto end_content = options.checked_content_color.unwrap_or(theme.colors.on_primary);
    return animate_fab(
        checked,
        theme.motion.fast_spatial,
        [name = String::make(label), checked, changed, content, options = rstd::move(options), theme, metrics, base, shape, end_size, end_corner, end_icon, end_container, end_content, source](CompositionContext &, Scalar progress) -> Element {
            auto style = base;
            style.minimum_width = style.container_height = mix(metrics.size, end_size, progress);
            style.container = mix(base.container, end_container, progress);
            style.content = mix(base.content, end_content, progress);
            auto corners = shape.resolve({ 0, 0, metrics.size, metrics.size }, options.button.right_to_left).radii;
            const auto outline =
                progress == 0
                    ? shape
                    : ShapeSpec::rounded(mix(corners, { end_corner, end_corner, end_corner, end_corner }, progress));
            auto scope = scope_for(theme, options.button, style, metrics);
            scope.icon_size = mix(metrics.icon, end_icon, progress);
            auto icon = content.compose(compose::Key { "icon"_str }, { scope, progress });
            auto toggle = fab(icon_box(rstd::move(icon), scope.icon_size), name.as_str(), ClickAction { [changed, checked] {
                                  changed(!checked);
                              } },
                              style,
                              outline,
                              theme,
                              options.button,
                              source,
                              Some(bool(checked)),
                              false);
            auto horizontal = options.horizontal;
            if (options.button.right_to_left && (horizontal == Alignment::Start || horizontal == Alignment::End))
                horizontal = horizontal == Alignment::Start ? Alignment::End : Alignment::Start;
            const auto allocated = max(style.minimum_interactive_size, max(metrics.size, end_size));
            return compose::Stack {
                compose::Stack { rstd::move(toggle) }.style(
                    NodeStyleBuilder {}.horizontal(horizontal).vertical(options.vertical).hit_self(false).build())
            }
                .style(NodeStyleBuilder {}.width(allocated).height(allocated).hit_self(false).build());
        },
        source);
}

auto floating_action_button_menu_item(ButtonSlots slots, ClickAction clicked,
                                      FloatingActionButtonMenuItemOptions options, source_location source) -> Element {
    auto button = FloatingActionButtonOptions { .color = options.color,
                                                .enabled = options.enabled,
                                                .right_to_left = options.right_to_left,
                                                .container_color = options.container_color,
                                                .content_color = options.content_color,
                                                .interaction_source = rstd::move(options.interaction_source),
                                                .indication = options.indication };
    if (!valid_options(button))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    using namespace FabMenuBaselineTokens;
    const FabMetrics metrics { ItemContainerHeight, ItemIconSize, ItemLeadingSpace, ItemTrailingSpace, ItemIconLabelSpace, ItemContainerShape, ItemLabelText };
    button.elevation =
        Some(ButtonElevation { ItemContainerElevation, FabMenuPrimaryContainerTokens::ListItemPressedContainerElevation, FabMenuPrimaryContainerTokens::ListItemFocusedContainerElevation, FabMenuPrimaryContainerTokens::ListItemHoveredContainerElevation, 0 });
    auto style = fab_style(theme, button, metrics);
    style.content_padding = { metrics.leading, 0, metrics.trailing, 0 };
    if (options.right_to_left)
        rstd::swap(style.content_padding.left, style.content_padding.right);
    const auto shape = options.shape ? *options.shape : theme.shapes.get(metrics.shape);
    auto label = rstd::rc::make_rc<String>(rstd::move(slots.label));
    auto arranged = button_content(rstd::move(slots), scope_for(theme, button, style, metrics), options.right_to_left);
    auto config = rstd::rc::make_rc<FloatingActionButtonOptions>(rstd::move(button));
    auto item = Content { [label, arranged, clicked, style, shape, theme, config, source]() -> Element {
        const auto width = compose::read(fab_menu_width).value().value;
        return fab(arranged, label->as_str(), clicked, style, shape, theme, *config, source, {}, true, width);
    } };
    return compose::Stack { { item.compose(compose::Key { "fab-menu-item"_str }, source) }, source }.style(
        NodeStyleBuilder {}.hit_self(false).build());
}

auto floating_action_button_menu(Element trigger, bool expanded, ClickAction dismiss, Vec<Element> items,
                                 FloatingActionButtonMenuOptions options, source_location source) -> Element {
    if (!valid_alignment(options.horizontal) ||
        (options.max_items_height && (!finite(*options.max_items_height) || *options.max_items_height <= 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    auto menu = rstd::rc::make_rc<Vec<Element>>(rstd::move(items));
    auto content = Content { [expanded, dismiss, trigger, menu, options, scheme = theme.motion, source]() -> Element {
        auto state = compose::state(Vec<FabMenuItemFrame> {});
        const auto frame = compose::read(state.value());
        bool visible {};
        for (const auto &item : frame.value())
            visible |= item.alpha > 0;
        auto trigger_ref = compose::node();
        NodeRef items_ref;
        Vec<Element> children;
        if (!menu->is_empty() && (expanded || !frame.value().is_empty())) {
            items_ref = compose::node();
            auto rows = menu_items(*menu, frame.value(), expanded, visible, options);
            children.push(with_semantics(rstd::move(rows), { .exclude_subtree = !expanded })
                              .reference(items_ref)
                              .key(compose::Key { "items"_str }));
        }
        children.push(compose::Stack { trigger }
                          .style(NodeStyleBuilder {}.horizontal(options.horizontal).hit_self(false).build())
                          .reference(trigger_ref)
                          .key(compose::Key { "trigger"_str }));
        return element(FabMenuLayout { visible }, rstd::move(children), source)
            .style(NodeStyleBuilder {}.hit_self(false).build())
            .behavior(FabMenuMotion { state, menu, scheme, expanded })
            .behavior(
                FabMenuKeys { dismiss, trigger_ref, items_ref, expanded, visible });
    } };
    return compose::Stack { { content.compose(compose::Key { "fab-menu"_str }, source) }, source }.style(
        NodeStyleBuilder {}.hit_self(false).build());
}
} // namespace vui::material3
