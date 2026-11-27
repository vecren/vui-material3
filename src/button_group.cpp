module;
#include <rstd/macro.hpp>

module vui.material3;
import :button_group;
import :button_surface;
import :icon_button;
import :toggle_button;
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
    String label;
    ButtonSlots slots;

    auto read() const -> ButtonSlots {
        auto copy = [](const Option<ButtonSlot> &slot) -> Option<ButtonSlot> {
            return slot ? Some(ButtonSlot(*slot)) : None<ButtonSlot>();
        };
        return {label.as_str(), copy(slots.leading), copy(slots.trailing), copy(slots.content)};
    }
};

struct OverflowMenuSurface {
    using State = OverflowMenuSurface;
    ShapeSpec shape;
    Color color;

    auto create() const -> State { return *this; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (shape != state.shape || color != state.color)
            rstd_try(context.document().invalidate_paint(context.target()),
                Err(ComposeError(ComposeStage::Effect, Some(_e))));
        state = *this;
        return Ok(empty{});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        constexpr auto elevation = MenuTokens::ContainerElevation;
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({0, 0, size.width, size.height});
        paint.canvas().shadow(outline, {.color = {0, 0, 0, .24f}, .offset = {0, elevation}, .sigma = .75 * elevation});
        paint.canvas().fill(outline, color);
        return context.draw_content();
    }
};

constexpr auto overflow_icon = [](const ButtonContentScope &scope) -> Element {
    const auto diameter = scope.icon_size / 6;
    const auto dot = native(LayoutKind::Leaf).style(NodeStyleBuilder{}.width(diameter).height(diameter)
        .radius(diameter / 2).background(scope.color).hit_test_visible(false).build());
    return column({dot, dot, dot}).style(NodeStyleBuilder{}.gap(scope.icon_size / 8)
        .horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build());
};

auto overflow_item(ButtonSlots slots, ClickAction clicked, bool enabled, Option<bool> checked = {})
    -> ComposeResult<Element> {
    const auto theme = rstd_try(current_theme());
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = theme.colors.on_surface;
    style.disabled_content = style.content;
    style.disabled_content.a *= .38f;
    style.content_padding = {12, 0, 12, 0};
    style.container_height = 48;
    style.minimum_width = menu_min_width;
    const auto shape = ButtonShape::rounded(0);
    const ButtonContentScope scope{enabled ? style.content : style.disabled_content,
        theme.typography.get(TypographyRole::BodyLarge).format(), 24, 8};
    auto semantics = Button::default_semantics();
    semantics.label = String::make(slots.label);
    if (checked) {
        semantics.role = SemanticsRole::Checkbox;
        semantics.checked = checked;
    }
    auto item = button_surface(button_content(rstd::move(slots), scope, false), rstd::move(clicked),
        style, {shape, shape}, theme.motion, {.enabled = enabled}, source_location::current(),
        false, {}, {}, Alignment::Start)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).enabled(enabled).build());
    return Ok(with_semantics(rstd::move(item), rstd::move(semantics)));
}

auto item_label_format(const Theme &theme) -> TextFormat {
    auto format = button_metrics(theme, ButtonSize::Small).typography.format();
    format.max_lines = 1;
    format.wrap = TextWrap::None;
    format.overflow = TextOverflow::Clip;
    return format;
}

struct GroupLabelLayout {
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto child = rstd_try(context.measure_child(usize(), {None(), limits.max_height}));
        return Ok(Size{limits.max_width ? min(child.width, *limits.max_width) : child.width, child.height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto child = rstd_try(context.desired_child(usize()));
        const auto x = right_to_left ? size.width - child.width : 0;
        return context.arrange_child(usize(), {x, 0, child.width, child.height});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node = previous ? context.edit().existing(*previous)
                                   : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto group_item_slots(const Rc<ItemContent> &item, bool right_to_left) -> ButtonSlots {
    if (item->slots.content)
        return item->read();
    // The label and icons can extend into the trailing padding. The button still clips to its shape.
    return {item->label.as_str(), {}, {}, Some(ButtonSlot{[item, right_to_left](const ButtonContentScope &scope) {
        auto content = button_content(item->read(), scope, right_to_left);
        return element(GroupLabelLayout{right_to_left}, elements({rstd::move(content)}));
    }})};
}

void group_item_padding(ButtonStyle &style, const ItemContent &item) {
    style.content_padding.left = item.slots.leading ? MeasurementTokens::Space200 : BaselineButtonTokens::LeadingSpace;
    style.content_padding.right = BaselineButtonTokens::TrailingSpace;
}

struct ItemGeometry {
    Scalar width{}, compression{}, preferred_width{};
    Option<ButtonInteractionSource> source;
    bool visible{};
};

struct GroupGeometry {
    Vec<ItemGeometry> items;
    Scalar gap{}, expanded_ratio{};
    SpringSpec motion;
    bool right_to_left{};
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
    UiDocument *document{};
    UiId node;
    Weak<GroupMotion> receiver;
    MotionRegistration registration;
    Vec<Binding> interactions;
    Vec<Scalar> from, to;
    Option<usize> pressed;
    Spring progress;
    Serial started{}, time{};

    explicit GroupMotion(Rc<GroupGeometry> config) : geometry(rstd::move(config)) { reset(); }

    void reset() {
        interactions.clear();
        from.clear();
        to.clear();
        for (usize i; i < geometry->items.len(); ++i) {
            from.push(0);
            to.push(0);
        }
        pressed = None();
        progress = geometry->motion.make({1}, 1);
    }

    auto position() const -> Scalar {
        const auto current = time > started ? progress.sample(time - started) : progress.initial;
        return progress.settled(current) ? 1 : min(Scalar(1), max(Scalar(0), current.value));
    }

    auto width(usize index) const -> Scalar {
        const auto offset = from[index] + (to[index] - from[index]) * position();
        return geometry->items[index].width + offset;
    }

    void retarget(Option<usize> target, UiSession &session) {
        time = max(time, document->animation_sample_time().unwrap_or(time));
        for (usize i; i < from.len(); ++i) {
            from[i] = width(i) - geometry->items[i].width;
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
            if (previous) to[i - usize(1)] = -left_loss;
            if (next) to[next_index] = -right_loss;
            to[i] = left_loss + right_loss;
        }
        pressed = target;
        started = time;
        progress = geometry->motion.make({0}, 1);
        (void)document->invalidate_layout(node);
        (void)session.motion().request(registration.id);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        if (position() == 1 && progress.settled(progress.sample(time - started)))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(min(time, ~Serial{} - interval) + interval));
        return Ok(MotionStatus::Running);
    }

    auto connect(UiSession &session) -> ComposeResult<empty> {
        Vec<Binding> next;
        for (usize i; i < geometry->items.len(); ++i) {
            const auto &item = geometry->items[i];
            if (!item.source || !item.visible) continue;
            auto binding = rstd_try(item.source->subscribe(*document,
                [receiver = receiver, i, session = &session](UiDocument &owner, const ButtonInteraction &event) {
                    auto live = receiver.upgrade();
                    if (!live || &owner != live->get()->document) return;
                    auto &state = *live->get();
                    if (event.kind == ButtonInteractionKind::Press)
                        state.retarget(Some(usize(i)), *session);
                    else if ((event.kind == ButtonInteractionKind::Release || event.kind == ButtonInteractionKind::Cancel) &&
                             state.pressed == Some(usize(i)))
                        state.retarget(None(), *session);
                }), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            next.push(rstd::move(binding));
        }
        interactions = rstd::move(next);
        return Ok(empty{});
    }
};

struct GroupLayout final : LayoutStrategy {
    Weak<GroupMotion> state;
    explicit GroupLayout(Weak<GroupMotion> value) : state(rstd::move(value)) {}

    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> override {
        auto live = state.upgrade();
        if (!live) return Err(UiError::InvalidId);
        const auto &motion = **live;
        Scalar width{}, height{};
        auto count = context.child_count();
        if (count != motion.geometry->items.len()) return Err(UiError::InvalidValue);
        if (context.measuring_intrinsics()) {
            for (usize i{}; i + usize(1) < count; ++i) {
                const auto preferred = motion.geometry->items[i].preferred_width;
                auto limit = preferred > 0 ? Some(Scalar(preferred)) : None<Scalar>();
                const auto child = rstd_try(context.measure_child(i, {limit, constraints.max_height, preferred}));
                if (i > usize()) width += motion.geometry->gap;
                width += child.width;
                height = max(height, child.height);
            }
            // The trigger remains a measured child, but only participates when there is overflow.
            if (count > usize()) rstd_try(context.measure_child(count - usize(1), {None(), constraints.max_height}));
            return Ok(Size{width, height});
        }
        Vec<Size> measurements;
        measurements.reserve(count);
        for (usize i; i < count; ++i) {
            auto size = context.measure_intrinsic_child(i, {None(), constraints.max_height});
            const auto preferred = motion.geometry->items[i].preferred_width;
            if (size.is_err() && preferred > 0)
                measurements.push({preferred, 0});
            else
                measurements.push(rstd_try(rstd::move(size)));
        }
        rstd_try(context.subcompose_measurements({constraints, rstd::move(measurements)}));
        bool gap{};
        for (usize i; i < count; ++i) {
            auto extent = motion.width(i);
            auto child = rstd_try(context.measure_child(i, {Some(extent), constraints.max_height, extent}));
            if (!motion.geometry->items[i].visible)
                continue;
            if (gap) width += motion.geometry->gap;
            width += extent;
            height = max(height, child.height);
            gap = true;
        }
        return Ok(Size{width, height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> override {
        auto live = state.upgrade();
        if (!live) return Err(UiError::InvalidId);
        const auto &motion = **live;
        const auto rtl = motion.geometry->right_to_left;
        Scalar x = rtl ? size.width : 0;
        for (usize i; i < context.child_count(); ++i) {
            const auto width = motion.width(i);
            const auto desired = rstd_try(context.desired_child(i));
            if (!motion.geometry->items[i].visible) {
                rstd_try(context.arrange_child(i, {0, 0, desired.width, desired.height}));
                continue;
            }
            const auto height = min(size.height, desired.height);
            if (rtl) x -= width;
            rstd_try(context.arrange_child(i, {x, (size.height - height) / 2, width, height}));
            x += rtl ? -motion.geometry->gap : width + motion.geometry->gap;
        }
        return Ok(empty{});
    }
};

struct GroupItemLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        return context.measure_child(usize(), constraints);
    }
    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        return context.arrange_child(usize(), {0, 0, size.width, size.height});
    }
};

struct GroupItemElement {
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, GroupItemLayout{});
        return Ok(node);
    }
};

auto item_node(Element content, const compose::Key &key, bool visible) -> Element {
    return element(GroupItemElement{}, elements({rstd::move(content)}))
        .style(NodeStyleBuilder{}.visible(visible).hit_self(false).build()).key(key);
}

struct GroupRow {
    using State = GroupMotion;
    Rc<GroupGeometry> geometry;

    auto create() const -> State { return State(geometry); }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty>;
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease>;
};
} // namespace
} // namespace vui::material3

namespace rstd {
template <> struct Impl<vui::MotionDriver, vui::material3::GroupMotion> : ImplBase<vui::material3::GroupMotion> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
namespace {
auto GroupRow::attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
    state.document = &context.document();
    state.node = context.target();
    state.receiver = receiver;
    state.registration = rstd_try(context.session().motion().bind(receiver),
        Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    rstd_try(state.connect(context.session()));
    auto layout = Box<LayoutStrategy>::from_raw(Box<GroupLayout>::make(receiver).into_raw().template cast<LayoutStrategy>());
    rstd_try(state.document->set_layout_strategy(state.node, rstd::move(layout)),
        Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([receiver] {
        if (auto live = receiver.upgrade()) {
            live->get()->interactions.clear();
            live->get()->registration.binding.disconnect();
        }
    }));
}

auto GroupRow::update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
    if (same_geometry(*state.geometry, *geometry)) return Ok(empty{});
    state.geometry = geometry;
    state.reset();
    if (!state.document) return Ok(empty{});
    // The layout and motion binding retain the mounted behavior, while sources can change after a resize.
    rstd_try(state.connect(context.session()));
    return context.document().invalidate_layout(context.target())
        .map_err([](UiError error) { return ComposeError(ComposeStage::Effect, Some(error)); });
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
    return {ButtonShape::rounded({start, end, end, start}, true),
            ButtonShape::rounded({pressed_start, pressed_end, pressed_end, pressed_start}, true)};
}

struct GroupContent {
    Vec<ButtonGroupItem> items;
    ButtonGroupOptions options;
};

auto group_content(const GroupContent &group, CompositionContext &context) -> ComposeResult<Element> {
    const auto theme = rstd_try(current_theme());
    const auto feedback = rstd_try(layout_measurements(context, compose::Key{"button-group-measurements"_str}));
    auto geometry = rstd::rc::make_rc<GroupGeometry>();
    auto &dimensions = *geometry.get();
    const auto &options = group.options;
    dimensions.gap = options.gap ? *options.gap
        : options.connected ? ConnectedButtonGroupSmallTokens::BetweenSpace : StandardButtonGroupSmallTokens::BetweenSpace;
    dimensions.expanded_ratio = options.expanded_ratio;
    dimensions.motion = theme.motion.fast_spatial;
    dimensions.right_to_left = options.right_to_left;
    const auto &items = group.items;
    const auto &measurement = feedback.measured();
    const auto measured = measurement && measurement->children().len() == items.len() + usize(1);
    const auto constraints = measured ? measurement->constraints() : LayoutConstraints{};
    auto natural_width = [&](usize i) {
        if (measured)
            return measurement->children()[i].width;
        return i < items.len() ? items[i].options.preferred_width : overflow_width;
    };
    auto base_width = [&](usize i) {
        const auto preferred = items[i].options.preferred_width;
        return preferred > 0 ? preferred : natural_width(i);
    };
    Scalar total{};
    for (usize i; i < items.len(); ++i)
        total += base_width(i) + (i > usize() ? dimensions.gap : 0);
    const auto available = constraints.max_width ? *constraints.max_width : max(total, constraints.min_width);
    const auto indicator_width = min(available, natural_width(items.len()));
    const auto hidden = total > available;
    usize shown;
    Scalar occupied = hidden ? indicator_width : 0, weight{};
    while (shown < items.len()) {
        const auto next = occupied + base_width(shown) + (shown > usize() || hidden ? dimensions.gap : 0);
        if (hidden && next > available) break;
        occupied = next;
        weight += items[shown].options.weight;
        ++shown;
    }
    const auto spare = max(Scalar(0), available - occupied);

    auto menu_state = rstd_try(context.state<bool>(compose::Key{"menu"_str}, false));
    const auto open = rstd_try(context.read(menu_state.value())).value();
    if (open && !hidden)
        context.on_commit([menu_state](CommittedContext &) { return menu_state.set(false); });
    Vec<Element> children;
    for (usize i; i < items.len(); ++i) {
        const auto &item = items[i];
        const auto visible = i < shown;
        auto identity = item.key.encoded();
        auto stored = rstd_try(context.remember<ButtonInteractionSource>(compose::Key{identity.as_str()}, []() -> ComposeResult<ButtonInteractionSource> {
            return Ok(ButtonInteractionSource{});
        }));
        auto source = *rstd_try(stored.get());
        const auto shape_count = visible ? shown : items.len();
        auto child = rstd_try(item.content({source,
            options.connected ? Some(group_shapes(i, shape_count)) : None<ButtonShapes>(), options.right_to_left}));
        children.push(item_node(rstd::move(child), item.key, visible));
        const auto extra = visible && weight > 0 ? spare * (item.options.weight / weight) : 0;
        const auto width = base_width(i) + extra;
        const auto content_floor = max(Scalar(0), natural_width(i) - item.options.compression_limit);
        const auto compression = min(max(Scalar(0), width - content_floor), item.options.compression_limit);
        dimensions.items.push({width, visible ? compression : 0,
                               item.options.preferred_width, Some(rstd::move(source)), visible});
    }
    auto dismiss = ClickAction{[menu_state] { (void)menu_state.set(false); }};
    auto reveal = ClickAction{[menu_state] { (void)menu_state.set(true); }};
    auto trigger = options.overflow_indicator ? (*options.overflow_indicator)(rstd::move(reveal))
        : icon_button("More actions"_str, ButtonSlot{overflow_icon}, rstd::move(reveal),
            {.variant = IconButtonVariant::Filled});
    children.push(item_node(rstd_try(rstd::move(trigger)), compose::Key{"button-group-overflow"_str}, hidden));
    dimensions.items.push({hidden ? indicator_width : natural_width(items.len()), 0, 0, {}, hidden});
    auto strip = native(LayoutKind::Stack, rstd::move(children))
        .style(NodeStyleBuilder{}.hit_self(false).build())
        .behavior(compose::Key{"button-group-layout"_str}, GroupRow{rstd::move(geometry)});
    strip = feedback.bind(rstd::move(strip));
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection{Some(Index(1)), Some(Index(shown.to_primitive() + hidden)), true});
    auto body = with_semantics(rstd::move(strip), rstd::move(semantics)).key(compose::Key{"items"_str});
    if (!hidden || !open) return Ok(popup_host(rstd::move(body)));

    Vec<Element> entries;
    for (usize i = shown; i < items.len(); ++i)
        entries.push(rstd_try(items[i].overflow(dismiss)).key(items[i].key));
    const auto row_width = weight > 0 ? available : occupied;
    const auto edge = min(available, max(menu_min_width, row_width));
    const auto extent = min(edge, menu_max_width);
    const auto menu_edge = options.right_to_left ? Alignment::Start : Alignment::End;
    auto menu = column(rstd::move(entries)).style(NodeStyleBuilder{}.padding(4).horizontal(menu_edge).build())
        .behavior(compose::Key{"overflow-menu-surface"_str},
            OverflowMenuSurface{theme.shapes.get(MenuTokens::ContainerShape),
                theme.colors.get(MenuTokens::ContainerColor)});
    auto anchored = stack({rstd::move(menu)}).style(NodeStyleBuilder{}.width(extent).hit_self(false).build());
    compose::PopupOptions popup_options;
    popup_options.backdrop = {0, 0, 0, 0};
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
    return Ok(popup_host(rstd::move(body), {popup(rstd::move(anchored), [dismiss](PopupCloseReason) { dismiss(); },
                                                 rstd::move(popup_options))}));
}
} // namespace

auto button_group_item(compose::Key key, ButtonSlots slots, ClickAction clicked, ButtonGroupItemOptions options)
    -> ButtonGroupItem {
    auto content = rstd::rc::make_rc<ItemContent>(ItemContent{String::make(slots.label), rstd::move(slots)});
    if (options.compression_limit > BaselineButtonTokens::TrailingSpace)
        options.compression_limit = BaselineButtonTokens::TrailingSpace;
    return {rstd::move(key),
        ButtonGroupItemSlot{[content, clicked, enabled = options.enabled](const ButtonGroupItemScope &scope)
                                -> ComposeResult<Element> {
            const auto theme = rstd_try(current_theme());
            auto style = button_style(theme);
            group_item_padding(style, *content);
            return button(group_item_slots(content, scope.right_to_left), clicked,
                {.enabled = enabled, .style = Some(style), .shapes = scope.shapes,
                .label_format = Some(item_label_format(theme)),
                .interaction_source = Some(ButtonInteractionSource(scope.interactions)), .right_to_left = scope.right_to_left});
        }},
        ButtonGroupMenuSlot{[content, clicked, enabled = options.enabled](ClickAction dismiss) {
            return overflow_item(content->read(), ClickAction{[clicked, dismiss] { clicked(); dismiss(); }}, enabled);
        }},
        options};
}

auto button_group_item(compose::Key key, ButtonSlots slots, bool checked, Action<void(bool)> changed,
                       ButtonGroupItemOptions options) -> ButtonGroupItem {
    auto content = rstd::rc::make_rc<ItemContent>(ItemContent{String::make(slots.label), rstd::move(slots)});
    if (options.compression_limit > BaselineButtonTokens::TrailingSpace)
        options.compression_limit = BaselineButtonTokens::TrailingSpace;
    return {rstd::move(key),
        ButtonGroupItemSlot{[content, checked, changed, enabled = options.enabled](const ButtonGroupItemScope &scope)
                                -> ComposeResult<Element> {
            const auto theme = rstd_try(current_theme());
            auto style = toggle_button_style(theme, ButtonVariant::Filled, checked);
            group_item_padding(style, *content);
            Option<ToggleButtonShapes> shapes;
            if (scope.shapes) shapes = Some(ToggleButtonShapes{scope.shapes->normal, scope.shapes->pressed, ButtonShape{}});
            return toggle_button(group_item_slots(content, scope.right_to_left), checked, changed,
                {.enabled = enabled, .style = Some(style),
                .shapes = rstd::move(shapes), .label_format = Some(item_label_format(theme)),
                .interaction_source = Some(ButtonInteractionSource(scope.interactions)), .right_to_left = scope.right_to_left});
        }},
        ButtonGroupMenuSlot{[content, checked, changed, enabled = options.enabled](ClickAction dismiss) {
            return overflow_item(content->read(), ClickAction{[checked, changed, dismiss] {
                changed(!checked);
                dismiss();
            }}, enabled, Some(bool(checked)));
        }},
        options};
}

auto button_group(compose::Key key, Vec<ButtonGroupItem> items, ButtonGroupOptions options, source_location source)
    -> ComposeResult<Element> {
    if (!finite(options.expanded_ratio) || options.expanded_ratio < 0 ||
        (options.gap && (!finite(*options.gap) || *options.gap < 0)))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    for (usize i; i < items.len(); ++i) {
        const auto &item = items[i].options;
        if (!finite(item.preferred_width) || item.preferred_width < 0 ||
            !finite(item.compression_limit) || item.compression_limit < 0 ||
            !finite(item.weight) || item.weight < 0)
            return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
        if (items[i].key == compose::Key{"button-group-overflow"_str})
            return Err(ComposeError(ComposeStage::Key));
        for (usize j; j < i; ++j)
            if (items[i].key == items[j].key)
                return Err(ComposeError(ComposeStage::Key));
    }
    auto group = rstd::rc::make_rc<GroupContent>(GroupContent{rstd::move(items), rstd::move(options)});
    return Ok(component<GroupContent>(rstd::move(key), [group](CompositionContext &scope) {
        return group_content(*group, scope);
    }, source));
}
}
