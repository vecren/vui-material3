module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.button_group;
import :components.buttons.button_surface;
import :components.popups.dropdown_menu;
import :components.buttons.icon_button;
import :components.buttons.toggle_button;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using namespace tokens;
constexpr Scalar overflow_width = 48;
constexpr Scalar menu_min_width = 112;
constexpr Scalar menu_max_width = 280;

struct ItemContent {
    ButtonSlots slots;

    auto read() const -> ButtonSlots { return rstd::as<rstd::clone::Clone>(slots).clone(); }
};

constexpr auto overflow_icon = [](const ButtonContentScope &scope) -> Element {
    const auto diameter = scope.icon_size / 6;
    const auto dot = native(LayoutKind::Leaf)
                         .style(NodeStyleBuilder {}
                                    .width(diameter)
                                    .height(diameter)
                                    .radius(diameter / 2)
                                    .background(scope.color)
                                    .hit_test_visible(false)
                                    .build());
    return compose::Column { dot, dot, dot }.style(NodeStyleBuilder {}
                                                       .gap(scope.icon_size / 8)
                                                       .horizontal(Alignment::Center)
                                                       .vertical(Alignment::Center)
                                                       .hit_test_visible(false)
                                                       .build());
};

auto item_label_format(const Theme &theme) -> TextFormatValue {
    auto format = button_metrics(theme, ButtonSize::Small).typography.format();
    format.max_lines = 1;
    format.wrap = TextWrap::None;
    format.overflow = TextOverflow::Clip;
    return format;
}

struct GroupLabelLayout {
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto child = rstd_try(context.measure_child(usize(), { None(), limits.max_height }));
        return Ok(Size { limits.max_width ? min(child.width, *limits.max_width) : child.width, child.height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto child = rstd_try(context.desired_child(usize()));
        const auto x = right_to_left ? size.width - child.width : 0;
        return context.arrange_child(usize(), { x, 0, child.width, child.height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto group_item_slots(const Rc<ItemContent> &item, bool right_to_left) -> ButtonSlots {
    if (item->slots.content)
        return item->read();
    // The label and icons can extend into the trailing padding. The button still clips to its shape.
    return { .label = item->slots.label.clone(),
             .content = [item, right_to_left](const ButtonContentScope &scope) {
                 auto content = button_content(item->read(), scope, right_to_left);
                 return element(GroupLabelLayout { right_to_left }, elements({ rstd::move(content) }));
             } };
}

void group_item_padding(ButtonStyle &style, const ItemContent &item) {
    style.content_padding.left = item.slots.leading ? MeasurementTokens::Space200 : BaselineButtonTokens::LeadingSpace;
    style.content_padding.right = BaselineButtonTokens::TrailingSpace;
}

struct ItemGeometry {
    Scalar width {}, compression {}, preferred_width {};
    Option<ButtonInteractionSource> source;
    bool visible {};
};

struct GroupGeometry {
    Vec<ItemGeometry> items;
    Scalar gap {}, expanded_ratio {};
    SpringSpec motion;
    bool right_to_left {};
};

auto same_geometry(const GroupGeometry &a, const GroupGeometry &b) -> bool {
    if (a.gap != b.gap || a.expanded_ratio != b.expanded_ratio || a.motion != b.motion ||
        a.right_to_left != b.right_to_left || a.items.len() != b.items.len())
        return false;
    for (usize i; i < a.items.len(); ++i) {
        const auto &x = a.items[i];
        const auto &y = b.items[i];
        if (x.width != y.width || x.compression != y.compression || x.preferred_width != y.preferred_width ||
            x.visible != y.visible || bool(x.source) != bool(y.source) ||
            (x.source && !x.source->same_instance(*y.source)))
            return false;
    }
    return true;
}

struct GroupMotion {
    Rc<GroupGeometry> geometry;
    UiDocument *document {};
    UiId node;
    Weak<GroupMotion> receiver;
    MotionRegistration registration;
    Vec<Binding> interactions;
    Vec<Scalar> from, to;
    Option<usize> pressed;
    SpringTransition progress;
    Serial time {};
    Scalar position { 1 };

    explicit GroupMotion(Rc<GroupGeometry> config) : geometry(rstd::move(config)) { reset(); }

    auto attach(BehaviorContext &context, Weak<GroupMotion> weak) -> ComposeResult<EffectLease>;

    void reset() {
        interactions.clear();
        from.clear();
        to.clear();
        for (usize i; i < geometry->items.len(); ++i) {
            from.push(0);
            to.push(0);
        }
        pressed = None();
        position = 1;
        progress.snap(position, time);
    }

    auto sample_position() const -> Scalar { return min(Scalar(1), max(Scalar(0), progress.sample(time).value)); }

    auto width(usize index, Scalar fraction) const -> Scalar {
        const auto offset = from[index] + (to[index] - from[index]) * fraction;
        return geometry->items[index].width + offset;
    }

    auto width(usize index) const -> Scalar { return width(index, position); }

    auto widths_changed(Scalar before, Scalar after) const -> bool {
        if (before != after)
            for (usize i; i < from.len(); ++i)
                if (width(i, before) != width(i, after))
                    return true;
        return false;
    }

    void retarget(Option<usize> target, UiSession &session) {
        time = max(time, document->animation_sample_time().unwrap_or(time));
        const auto current = sample_position();
        const bool changed = widths_changed(position, current);
        for (usize i; i < from.len(); ++i) {
            from[i] = width(i, current) - geometry->items[i].width;
            to[i] = 0;
        }
        if (target) {
            const auto i = *target;
            const bool previous = i > usize();
            const auto next_index = i + usize(1);
            const bool next = next_index < to.len() && geometry->items[next_index].visible &&
                              geometry->items[next_index].source.is_some();
            const auto left = previous ? geometry->items[i - usize(1)].compression : 0;
            const auto right = next ? geometry->items[next_index].compression : 0;
            const auto desired = geometry->items[i].width * geometry->expanded_ratio;
            const auto shared = previous && next ? min(desired / 2, min(left, right)) : 0;
            const auto left_loss = next ? shared : min(desired, left);
            const auto right_loss = previous ? shared : min(desired, right);
            if (previous)
                to[i - usize(1)] = -left_loss;
            if (next)
                to[next_index] = -right_loss;
            to[i] = left_loss + right_loss;
        }
        pressed = target;
        const bool animated = widths_changed(0, 1);
        position = animated ? 0 : 1;
        progress.snap(position, time);
        if (changed)
            (void)document->invalidate_layout(node);
        if (animated && progress.retarget(1, time, geometry->motion))
            (void)session.motion().request(registration.id);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        const auto previous = position;
        position = sample_position();
        if (widths_changed(previous, position))
            rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        if (!progress.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(min(time, ~Serial {} - interval) + interval));
        return Ok(MotionStatus::Running);
    }

    auto connect(UiSession &session) -> ComposeResult<empty> {
        Vec<Binding> next;
        for (usize i; i < geometry->items.len(); ++i) {
            const auto &item = geometry->items[i];
            if (!item.source || !item.visible)
                continue;
            auto binding = rstd_try(item.source->subscribe(*document,
                                                           [receiver = receiver, i, session = &session](
                                                               UiDocument &owner,
                                                               const ButtonInteraction &event) {
                                                               auto live = receiver.upgrade();
                                                               if (!live || &owner != live->get()->document)
                                                                   return;
                                                               auto &state = *live->get();
                                                               if (event.kind == ButtonInteractionKind::Press)
                                                                   state.retarget(Some(usize(i)), *session);
                                                               else if ((event.kind == ButtonInteractionKind::Release ||
                                                                         event.kind == ButtonInteractionKind::Cancel) &&
                                                                        state.pressed == Some(usize(i)))
                                                                   state.retarget(None(), *session);
                                                           }),
                                    Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            next.push(rstd::move(binding));
        }
        interactions = rstd::move(next);
        return Ok(empty {});
    }
};

struct GroupLayout final : LayoutStrategy {
    Weak<GroupMotion> state;
    explicit GroupLayout(Weak<GroupMotion> value) : state(rstd::move(value)) {}

    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> override {
        auto live = state.upgrade();
        if (!live)
            return Err(UiError::InvalidId);
        const auto &motion = **live;
        Scalar width {}, height {};
        auto count = context.child_count();
        if (count != motion.geometry->items.len())
            return Err(UiError::InvalidValue);
        if (context.measuring_intrinsics()) {
            for (usize i {}; i + usize(1) < count; ++i) {
                const auto preferred = motion.geometry->items[i].preferred_width;
                auto limit = preferred > 0 ? Some(Scalar(preferred)) : None<Scalar>();
                const auto child = rstd_try(context.measure_child(i, { limit, constraints.max_height, preferred }));
                if (i > usize())
                    width += motion.geometry->gap;
                width += child.width;
                height = max(height, child.height);
            }
            // The trigger remains a measured child, but only participates when there is overflow.
            if (count > usize())
                rstd_try(context.measure_child(count - usize(1), { None(), constraints.max_height }));
            return Ok(Size { width, height });
        }
        Vec<Size> measurements;
        measurements.reserve(count);
        for (usize i; i < count; ++i) {
            auto size = context.measure_intrinsic_child(i, { None(), constraints.max_height });
            const auto preferred = motion.geometry->items[i].preferred_width;
            if (size.is_err() && preferred > 0)
                measurements.push({ preferred, 0 });
            else
                measurements.push(rstd_try(rstd::move(size)));
        }
        rstd_try(context.subcompose_measurements({ constraints, rstd::move(measurements) }));
        bool gap {};
        for (usize i; i < count; ++i) {
            auto extent = motion.width(i);
            auto child = rstd_try(context.measure_child(i, { Some(extent), constraints.max_height, extent }));
            if (!motion.geometry->items[i].visible)
                continue;
            if (gap)
                width += motion.geometry->gap;
            width += extent;
            height = max(height, child.height);
            gap = true;
        }
        return Ok(Size { width, height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> override {
        auto live = state.upgrade();
        if (!live)
            return Err(UiError::InvalidId);
        const auto &motion = **live;
        const auto rtl = motion.geometry->right_to_left;
        Scalar x = rtl ? size.width : 0;
        for (usize i; i < context.child_count(); ++i) {
            const auto width = motion.width(i);
            const auto desired = rstd_try(context.desired_child(i));
            if (!motion.geometry->items[i].visible) {
                rstd_try(context.arrange_child(i, { 0, 0, desired.width, desired.height }));
                continue;
            }
            const auto height = min(size.height, desired.height);
            if (rtl)
                x -= width;
            rstd_try(context.arrange_child(i, { x, (size.height - height) / 2, width, height }));
            x += rtl ? -motion.geometry->gap : width + motion.geometry->gap;
        }
        return Ok(empty {});
    }
};

struct GroupItemLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        return context.measure_child(usize(), constraints);
    }
    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        return context.arrange_child(usize(), { 0, 0, size.width, size.height });
    }
};

struct GroupItemElement {
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, GroupItemLayout {});
        return Ok(node);
    }
};

auto item_node(Element content, const compose::Key &key, bool visible) -> Element {
    return element(GroupItemElement {}, elements({ rstd::move(content) }))
        .style(NodeStyleBuilder {}.visible(visible).hit_self(false).build())
        .key(key);
}

struct GroupRow {
    using Node = GroupMotion;
    Rc<GroupGeometry> geometry;

    auto create() const -> ComposeResult<Node> { return Ok(Node(geometry)); }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty>;
};
} // namespace
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::GroupMotion> : ImplBase<vui::material3::GroupMotion> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
namespace {
auto GroupMotion::attach(BehaviorContext &context, Weak<GroupMotion> weak) -> ComposeResult<EffectLease> {
    document = &context.document();
    node = context.target();
    receiver = weak;
    registration = rstd_try(context.session().motion().bind(weak),
                            Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    rstd_try(connect(context.session()));
    auto layout =
        Box<LayoutStrategy>::from_raw(Box<GroupLayout>::make(weak).into_raw().template cast<LayoutStrategy>());
    rstd_try(document->set_layout_strategy(node, rstd::move(layout)),
             Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([weak] {
        if (auto live = weak.upgrade()) {
            live->get()->interactions.clear();
            live->get()->registration.binding.disconnect();
        }
    }));
}

auto GroupRow::update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
    if (same_geometry(*state.geometry, *geometry))
        return Ok(empty {});
    state.geometry = geometry;
    state.reset();
    if (!state.document)
        return Ok(empty {});
    // The layout and motion binding retain the mounted behavior, while sources can change after a resize.
    rstd_try(state.connect(context.session()));
    context.invalidate_layout();
    return Ok(empty {});
}

auto group_shapes(usize i, usize count) -> ButtonShapes {
    using namespace ConnectedButtonGroupSmallTokens;
    const auto outside = ContainerHeight / 2;
    const auto left = i == usize();
    const auto right = i + usize(1) == count;
    const auto start = left ? outside : InnerCornerCornerSize;
    const auto end = right ? outside : InnerCornerCornerSize;
    const auto pressed_start = left ? outside : PressedInnerCornerCornerSize;
    const auto pressed_end = right ? outside : PressedInnerCornerCornerSize;
    return { ButtonShape::rounded({ start, end, end, start }, true),
             ButtonShape::rounded({ pressed_start, pressed_end, pressed_end, pressed_start }, true) };
}

struct GroupMenuEntry {
    compose::Key key;
    ButtonGroupMenuSlot slot;
};

[[vui::compose]]
auto overflow_entries(const Vec<GroupMenuEntry> &entries, ClickAction dismiss) -> Element {
    Vec<Element> children;
    for (const auto &entry : entries) {
        auto group = compose::group(entry.key);
        children.push(entry.slot.compose(entry.key, dismiss).key(entry.key));
    }
    return fragment(rstd::move(children));
}

auto group_content(CompositionContext &context, const ButtonGroupArgs &options, const Theme &theme) -> Element {
    const auto feedback =
        vui::compose::require(layout_measurements(context, compose::Key { "button-group-measurements"_str }));
    auto geometry = rstd::rc::make_rc<GroupGeometry>();
    auto &dimensions = *geometry.get();
    dimensions.gap = options.gap         ? *options.gap
                     : options.connected ? ConnectedButtonGroupSmallTokens::BetweenSpace
                                         : StandardButtonGroupSmallTokens::BetweenSpace;
    dimensions.expanded_ratio = options.expanded_ratio;
    dimensions.motion = theme.motion.fast_spatial;
    dimensions.right_to_left = options.right_to_left;
    const auto &items = options.items;
    const auto &measurement = feedback.measured();
    const auto measured = measurement && measurement->children().len() == items.len() + usize(1);
    const auto constraints = measured ? measurement->constraints() : LayoutConstraints {};
    auto natural_width = [&](usize i) {
        if (measured)
            return measurement->children()[i].width;
        return i < items.len() ? items[i].options.preferred_width : overflow_width;
    };
    auto base_width = [&](usize i) {
        const auto preferred = items[i].options.preferred_width;
        return preferred > 0 ? preferred : natural_width(i);
    };
    Scalar total {};
    for (usize i; i < items.len(); ++i)
        total += base_width(i) + (i > usize() ? dimensions.gap : 0);
    const auto available = constraints.max_width ? *constraints.max_width : max(total, constraints.min_width);
    const auto indicator_width = min(available, natural_width(items.len()));
    const auto hidden = total > available;
    usize shown;
    Scalar occupied = hidden ? indicator_width : 0, weight {};
    while (shown < items.len()) {
        const auto next = occupied + base_width(shown) + (shown > usize() || hidden ? dimensions.gap : 0);
        if (hidden && next > available)
            break;
        occupied = next;
        weight += items[shown].options.weight;
        ++shown;
    }
    const auto spare = max(Scalar(0), available - occupied);

    auto menu_state = vui::compose::require(context.state<bool>(compose::Key { "menu"_str }, false));
    const auto open = vui::compose::require(context.read(menu_state.value())).value();
    if (open && !hidden)
        context.on_commit([menu_state](CommittedContext &) {
            return menu_state.set(false);
        });
    Vec<Element> children;
    for (usize i; i < items.len(); ++i) {
        const auto &item = items[i];
        const auto visible = i < shown;
        auto identity = item.key.encoded();
        auto stored = vui::compose::require(context.remember<ButtonInteractionSource>(
            compose::Key { identity.as_str() },
            []() -> ComposeResult<ButtonInteractionSource> {
                return Ok(ButtonInteractionSource {});
            }));
        auto source = *vui::compose::require(stored.get());
        const auto shape_count = visible ? shown : items.len();
        auto child =
            item.content.compose(compose::Key { "content"_str },
                                 { source, options.connected ? Some(group_shapes(i, shape_count)) : None<ButtonShapes>(), options.right_to_left });
        children.push(item_node(rstd::move(child), item.key, visible));
        const auto extra = visible && weight > 0 ? spare * (item.options.weight / weight) : 0;
        const auto width = base_width(i) + extra;
        const auto content_floor = max(Scalar(0), natural_width(i) - item.options.compression_limit);
        const auto compression = min(max(Scalar(0), width - content_floor), item.options.compression_limit);
        dimensions.items.push(
            { width, visible ? compression : 0, item.options.preferred_width, Some(rstd::move(source)), visible });
    }
    auto dismiss = ClickAction { [menu_state] {
        (void)menu_state.set(false);
    } };
    auto reveal = ClickAction { [menu_state] {
        (void)menu_state.set(true);
    } };
    auto indicator = options.overflow_indicator ? *options.overflow_indicator
                                                : detail::overflow_indicator(IconButtonVariant::Filled);
    auto trigger = indicator.compose(compose::Key { "trigger"_str }, rstd::move(reveal));
    NodeRef anchor;
    if (options.overflow_presentation) {
        anchor = vui::compose::require(context.node(compose::Key { "overflow-anchor"_str }));
        trigger = rstd::move(trigger).reference(anchor);
    }
    children.push(item_node(rstd::move(trigger), compose::Key { "button-group-overflow"_str }, hidden));
    dimensions.items.push({ hidden ? indicator_width : natural_width(items.len()), 0, 0, {}, hidden });
    auto strip = native(LayoutKind::Stack, rstd::move(children))
                     .style(NodeStyleBuilder {}.hit_self(false).build())
                     .behavior(GroupRow { rstd::move(geometry) });
    strip = feedback.bind(rstd::move(strip));
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection { Some(Index(1)), Some(Index(shown.to_primitive() + hidden)), true });
    auto body = with_semantics(rstd::move(strip), rstd::move(semantics)).key(compose::Key { "items"_str });
    if (options.overflow_presentation) {
        Vec<GroupMenuEntry> entries;
        if (hidden && open)
            for (usize i = shown; i < items.len(); ++i)
                entries.push({ compose::Key(items[i].key), items[i].overflow });
        return options.overflow_presentation->compose(
            compose::Key { "overflow-presentation"_str },
            rstd::move(body),
            anchor,
            Content { [entries = rstd::rc::make_rc<Vec<GroupMenuEntry>>(rstd::move(entries)),
                       dismiss]() -> Element {
                return overflow_entries(*entries, dismiss);
            } },
            dismiss,
            hidden && open);
    }
    if (!hidden || !open)
        return popup_host(rstd::move(body));

    Vec<Element> entries;
    for (usize i = shown; i < items.len(); ++i)
        entries.push(items[i].overflow.compose(items[i].key, dismiss));
    const auto row_width = weight > 0 ? available : occupied;
    const auto edge = min(available, max(menu_min_width, row_width));
    const auto extent = min(edge, menu_max_width);
    const auto menu_edge = options.right_to_left ? Alignment::Start : Alignment::End;
    auto menu = legacy_dropdown_menu_content(rstd::move(entries), { .right_to_left = options.right_to_left });
    auto aligned =
        compose::Stack { rstd::move(menu) }.style(NodeStyleBuilder {}.horizontal(menu_edge).hit_self(false).build());
    auto anchored = compose::Stack { rstd::move(aligned) }.style(NodeStyleBuilder {}.width(extent).hit_self(false).build());
    compose::PopupOptions popup_options;
    popup_options.backdrop = { 0, 0, 0, 0 };
    auto row_height = overflow_width;
    if (measured) {
        row_height = measurement->children()[items.len()].height;
        for (usize i; i < shown; ++i)
            row_height = max(row_height, measurement->children()[i].height);
    }
    popup_options.content_insets.top = row_height + 4;
    popup_options.content_insets.bottom = 8;
    popup_options.content_insets.left = options.right_to_left ? 0 : edge - extent;
    popup_options.content_insets.right = available - extent - popup_options.content_insets.left;
    return popup_host(
        rstd::move(body),
        { popup(rstd::move(anchored), [dismiss](PopupCloseReason) {
            dismiss();
        },
                rstd::move(popup_options)) });
}
} // namespace

auto detail::overflow_indicator(IconButtonVariant variant, Option<String> label) -> ButtonGroupOverflowSlot {
    return ButtonGroupOverflowSlot { [variant, label = rstd::move(label)](ClickAction reveal) {
        return icon_button({ .label = label ? label->clone() : "More actions"_Str,
                             .on_click = rstd::move(reveal),
                             .variant = variant,
                             .content = overflow_icon });
    } };
}

auto button_group_item(compose::Key key, ButtonSlots slots, ClickAction clicked, ButtonGroupItemOptions options)
    -> ButtonGroupItem {
    auto content = rstd::rc::make_rc<ItemContent>(ItemContent { rstd::move(slots) });
    if (options.compression_limit > BaselineButtonTokens::TrailingSpace)
        options.compression_limit = BaselineButtonTokens::TrailingSpace;
    return { rstd::move(key),
             ButtonGroupItemSlot {
                 [content, clicked, enabled = options.enabled](const ButtonGroupItemScope &scope) -> Element {
                     const auto theme = current_theme();
                     auto style = button_style(theme);
                     group_item_padding(style, *content);
                     auto slots = group_item_slots(content, scope.right_to_left);
                     return button({
                         .label = rstd::move(slots.label),
                         .on_click = clicked,
                         .enabled = enabled,
                         .style = Some(style),
                         .shapes = scope.shapes,
                         .label_format = Some(item_label_format(theme)),
                         .interaction_source = Some(ButtonInteractionSource(scope.interactions)),
                         .right_to_left = scope.right_to_left,
                         .leading = rstd::move(slots.leading),
                         .trailing = rstd::move(slots.trailing),
                         .content = rstd::move(slots.content),
                     });
                 } },
             ButtonGroupMenuSlot { [content, clicked, enabled = options.enabled](ClickAction dismiss) {
                 return legacy_dropdown_menu_item({
                     .slots = content->read(),
                     .on_click = [clicked, dismiss] {
                         clicked();
                         dismiss();
                     },
                     .options = { .enabled = enabled },
                 });
             } },
             options };
}

auto button_group_item(compose::Key key, ButtonSlots slots, bool checked, Action<void(bool)> changed,
                       ButtonGroupItemOptions options) -> ButtonGroupItem {
    auto content = rstd::rc::make_rc<ItemContent>(ItemContent { rstd::move(slots) });
    if (options.compression_limit > BaselineButtonTokens::TrailingSpace)
        options.compression_limit = BaselineButtonTokens::TrailingSpace;
    return { rstd::move(key),
             ButtonGroupItemSlot {
                 [content, checked, changed, enabled = options.enabled](const ButtonGroupItemScope &scope) -> Element {
                     const auto theme = current_theme();
                     auto style = toggle_button_style(theme, ButtonVariant::Filled, checked);
                     group_item_padding(style, *content);
                     Option<ToggleButtonShapes> shapes;
                     if (scope.shapes)
                         shapes = Some(ToggleButtonShapes { scope.shapes->normal, scope.shapes->pressed, ButtonShape {} });
                     auto slots = group_item_slots(content, scope.right_to_left);
                     return toggle_button({
                         .label = rstd::move(slots.label),
                         .checked = checked,
                         .on_change = changed,
                         .enabled = enabled,
                         .style = Some(style),
                         .shapes = rstd::move(shapes),
                         .label_format = Some(item_label_format(theme)),
                         .interaction_source = Some(ButtonInteractionSource(scope.interactions)),
                         .right_to_left = scope.right_to_left,
                         .leading = rstd::move(slots.leading),
                         .trailing = rstd::move(slots.trailing),
                         .content = rstd::move(slots.content),
                     });
                 } },
             ButtonGroupMenuSlot { [content, checked, changed, enabled = options.enabled](ClickAction dismiss) {
                 return legacy_dropdown_menu_item({
                     .slots = content->read(),
                     .on_click = [checked, changed, dismiss] {
                         changed(!checked);
                         dismiss();
                     },
                     .options = { .enabled = enabled, .checked = Some(bool(checked)) },
                 });
             } },
             options };
}

auto button_group(ButtonGroupArgs options) -> Element {
    const auto &items = options.items;
    if (!finite(options.expanded_ratio) || options.expanded_ratio < 0 ||
        (options.gap && (!finite(*options.gap) || *options.gap < 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    for (usize i; i < items.len(); ++i) {
        const auto &item = items[i].options;
        if (!finite(item.preferred_width) || item.preferred_width < 0 || !finite(item.compression_limit) ||
            item.compression_limit < 0 || !finite(item.weight) || item.weight < 0)
            vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
        if (items[i].key == compose::Key { "button-group-overflow"_str })
            vui::compose::fail(ComposeError(ComposeStage::Key));
        for (usize j; j < i; ++j)
            if (items[i].key == items[j].key)
                vui::compose::fail(ComposeError(ComposeStage::Key));
    }
    auto group = compose::group(options.key);
    return group_content(*compose::compiler::context(), options, current_theme()).key(rstd::move(options.key));
}
}
