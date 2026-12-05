module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.tabs;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
namespace Primary = tokens::PrimaryNavigationTabTokens;
namespace Secondary = tokens::SecondaryNavigationTabTokens;
constexpr Scalar horizontal_padding = 16;
constexpr Scalar leading_gap = 8;
constexpr Scalar icon_baseline_gap = 20;
constexpr Scalar stacked_tab_height = 72;
constexpr Scalar minimum_indicator_width = 24;
constexpr Serial scroll_duration = 250'000'000;
constexpr Serial sample_interval = 8'333'333;
constexpr Color transparent { 0, 0, 0, 0 };

struct TabContentLayout {
    bool stacked, right_to_left;
    Scalar height, indicator_height;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (context.child_count() == usize(0))
            return Ok(Size { 0, min(height, limits.max_height.unwrap_or(height)) });
        const auto first = rstd_try(context.measure_child(usize(0), { limits.max_width, limits.max_height }));
        if (context.child_count() == usize(1)) {
            const auto desired = max(height, first.height);
            return Ok(Size { first.width, min(desired, limits.max_height.unwrap_or(desired)) });
        }

        auto label_width = limits.max_width;
        if (!stacked && label_width)
            label_width = Some(max(Scalar(0), *label_width - first.width - leading_gap));
        const auto label = rstd_try(context.measure_child(usize(1), { label_width, limits.max_height }));
        const auto desired_width = stacked ? max(first.width, label.width) : first.width + leading_gap + label.width;
        const auto desired_height =
            stacked ? first.height + icon_baseline_gap + label.height : max(first.height, label.height);
        const auto actual_height = max(height, desired_height);
        return Ok(Size { min(desired_width, limits.max_width.unwrap_or(desired_width)),
                         min(actual_height, limits.max_height.unwrap_or(actual_height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (context.child_count() == usize(0))
            return Ok(empty {});
        const auto first = rstd_try(context.desired_child(usize(0)));
        const auto first_width = min(first.width, size.width);
        const auto first_height = min(first.height, size.height);
        if (context.child_count() == usize(1))
            return context.arrange_child(usize(0), { (size.width - first_width) / 2, (size.height - first_height) / 2, first_width, first_height });

        const auto label = rstd_try(context.desired_child(usize(1)));
        const auto label_height = min(label.height, size.height);
        if (stacked) {
            const auto label_width = min(label.width, size.width);
            Scalar label_y = max(Scalar(0), size.height - label_height - indicator_height - 8);
            Scalar icon_y = max(Scalar(0), label_y - first_height - 4);
            if (auto text = context.child_text(usize(1)); text.is_ok()) {
                const auto lines = text->layout.lines();
                if (!lines.is_empty()) {
                    const auto baseline_offset = indicator_height + (lines.len() == usize(1) ? 14 : 6);
                    const auto last_baseline = text->origin.y + lines[lines.len() - usize(1)].baseline;
                    const auto first_baseline = text->origin.y + lines[usize(0)].baseline;
                    label_y =
                        max(Scalar(0), min(size.height - label_height, size.height - baseline_offset - last_baseline));
                    icon_y = max(Scalar(0), label_y + first_baseline - icon_baseline_gap - first_height);
                }
            }
            rstd_try(
                context.arrange_child(usize(0), { (size.width - first_width) / 2, icon_y, first_width, first_height }));
            return context.arrange_child(usize(1),
                                         { (size.width - label_width) / 2, label_y, label_width, label_height });
        }
        const auto gap = min(leading_gap, size.width - first_width);
        const auto label_width = min(label.width, size.width - first_width - gap);
        const auto left = (size.width - first_width - gap - label_width) / 2;
        const auto icon_x = right_to_left ? left + label_width + gap : left;
        const auto label_x = right_to_left ? left : left + first_width + gap;
        rstd_try(
            context.arrange_child(usize(0), { icon_x, (size.height - first_height) / 2, first_width, first_height }));
        return context.arrange_child(usize(1), { label_x, (size.height - label_height) / 2, label_width, label_height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct TabStripState {
    Rc<compose::Key> selected;
    Index selected_index {};
    Serial time {};
    SpringTransition left { 0, .1, .1 }, right { 0, .1, .1 };
    bool visible {}, center_pending {}, right_to_left {};
    Scalar selected_center {};
    MotionRuntime *runtime {};
    MotionId motion;

    auto moving() const -> bool { return visible && (left.running(time) || right.running(time)); }

    auto position(const Rc<compose::Key> &key, Index index, Rect tab, Rect indicator, SpringSpec spring,
                  bool scrollable, bool rtl) -> Result<empty, UiError> {
        if (!key) {
            visible = center_pending = false;
            selected.reset();
            return Ok(empty {});
        }
        const bool selection_changed = !selected || *selected != *key || selected_index != index;
        const bool direction_changed = right_to_left != rtl;
        right_to_left = rtl;
        if (selection_changed) {
            selected = key;
            selected_index = index;
        }
        if (selection_changed || direction_changed)
            center_pending = scrollable;
        selected_center = tab.x + tab.width / 2;
        const auto end = indicator.x + indicator.width;
        const bool edges_changed = left.target() != indicator.x || right.target() != end;
        if (!visible) {
            visible = true;
            left.snap(indicator.x, time);
            right.snap(end, time);
        } else {
            if (left.target() != indicator.x)
                left.retarget(indicator.x, time, spring);
            if (right.target() != end)
                right.retarget(end, time, spring);
        }
        if (runtime && (selection_changed || direction_changed || edges_changed) && (moving() || center_pending))
            rstd_try(runtime->request(motion), Err(UiError::Routing));
        return Ok(empty {});
    }
};

struct TabStripLayout {
    Rc<TabStripState> motion;
    Rc<compose::Key> selected_key;
    Index selected_index;
    Scalar padding, minimum, indicator_height;
    SpringSpec spring;
    bool scrollable, right_to_left, full_width;
    Scalar measured_content_width {};

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto count = context.child_count() - usize(1);
        const auto selected = usize(selected_index);
        const auto intrinsic = context.measuring_intrinsics();
        const auto available_height = limits.max_height;
        Scalar width {}, fixed_width {};
        const auto count_scalar = Scalar(count.to_primitive());
        if (!scrollable && count != usize()) {
            if (limits.max_width) {
                fixed_width = *limits.max_width / count_scalar;
            } else {
                for (usize index {}; index < count; ++index) {
                    const auto natural = rstd_try(context.measure_intrinsic_child(index, { {}, available_height }));
                    fixed_width = max(fixed_width, natural.width);
                }
                fixed_width = max(fixed_width, limits.min_width / count_scalar);
            }
        }
        Scalar height = max(limits.min_height, Primary::ContainerHeight);
        Vec<Size> sizes;
        for (usize index {}; index < count; ++index) {
            const auto tab =
                rstd_try(context.measure_child(index, { scrollable ? None<Scalar>() : Some(Scalar(fixed_width)), available_height, scrollable ? minimum : fixed_width }));
            width += tab.width;
            height = max(height, tab.height);
            sizes.push(Size(tab));
        }
        if (available_height)
            height = min(height, *available_height);
        for (usize index {}; index < count; ++index) {
            const auto size = sizes[index];
            if (size.height != height)
                rstd_try(
                    context.measure_child(index, { Some(Scalar(size.width)), Some(Scalar(height)), size.width, height }));
        }
        width = max(limits.min_width, scrollable ? width + 2 * padding : width);
        if (!scrollable && limits.max_width)
            width = *limits.max_width;
        if (!intrinsic && !full_width && selected < count) {
            const auto natural = rstd_try(context.measure_intrinsic_child(selected, { {}, available_height }));
            measured_content_width = max(minimum_indicator_width, natural.width - 2 * horizontal_padding);
        }
        const auto indicator = min(height, indicator_height);
        rstd_try(context.measure_child(count, { Some(Scalar(width)), Some(Scalar(indicator)), 0, indicator }));
        return Ok(Size { width, height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto count = context.child_count() - usize(1);
        Scalar offset = padding;
        Rect selected;
        for (usize index {}; index < count; ++index) {
            const auto desired = rstd_try(context.desired_child(index));
            const auto width = scrollable ? desired.width : size.width / Scalar(count.to_primitive());
            const auto x = right_to_left ? size.width - offset - width : offset;
            const Rect slot { x, 0, width, size.height };
            rstd_try(context.place_child(index, { slot, { width, size.height }, {} }));
            if (index == usize(selected_index))
                selected = slot;
            offset += width;
        }
        const auto width = full_width ? selected.width : min(measured_content_width, selected.width);
        const auto height = min(size.height, indicator_height);
        const Rect indicator { selected.x + (selected.width - width) / 2, size.height - height, width, height };
        auto &animation = *motion.get();
        rstd_try(
            animation.position(selected_key, selected_index, selected, indicator, spring, scrollable, right_to_left));
        if (!animation.visible)
            return context.place_child(count, { { 0, size.height, 0, 0 }, { 0, 0 }, {} });
        const auto left = max(Scalar(0), min(size.width, animation.left.sample(animation.time).value));
        const auto right = max(left, min(size.width, animation.right.sample(animation.time).value));
        const Rect bounds { left, indicator.y, right - left, height };
        return context.place_child(count, { bounds, { bounds.width, height }, {} });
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

struct TabStripMotionState {
    Rc<TabStripState> animation;
    NodeRef scroll;
    UiDocument *document {};
    UiId strip;
    BindingGuard guard;

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        auto &frame = *animation.get();
        const bool repaint = frame.moving() && frame.time < context.now_ns();
        frame.time = max(frame.time, context.now_ns());
        if (frame.center_pending) {
            const auto viewport = scroll.id();
            if (viewport.is_ok()) {
                const auto metrics = ScrollView::metrics(*document, *viewport);
                if (metrics.is_ok() && metrics->viewport.width > 0) {
                    frame.center_pending = false;
                    const auto center =
                        max(Scalar(0), min(metrics->maximum.x, frame.selected_center - metrics->viewport.width / 2));
                    if (center != metrics->offset.x) {
                        auto deferred = document->defer(
                            strip,
                            guard,
                            [viewport = UiId(*viewport), center](UiDocument &ui) -> Result<empty, UiError> {
                                rstd_try(ScrollView::animate_offset(ui, viewport, { center, 0 }, scroll_duration));
                                return Ok(empty {});
                            });
                        if (deferred.is_err())
                            return Err(MotionError::Limit);
                    }
                }
            }
        }
        if (repaint)
            rstd_try(document->invalidate_layout(strip), Err(MotionError::Unavailable));
        if (!frame.moving())
            return Ok(MotionStatus::Idle);
        rstd_try(context.request_tick(frame.time + min(sample_interval, ~Serial {} - frame.time)));
        return Ok(MotionStatus::Running);
    }

    auto attach(BehaviorContext &context, Weak<TabStripMotionState> receiver) -> ComposeResult<EffectLease>;
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::TabStripMotionState> : ImplBase<vui::material3::TabStripMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
auto TabStripMotionState::attach(BehaviorContext &context, Weak<TabStripMotionState> receiver) -> ComposeResult<EffectLease> {
    auto &runtime = context.session().motion();
    auto driver =
        rstd_try(runtime.bind(rstd::move(receiver)), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    if (animation->moving() || animation->center_pending) {
        if (runtime.request(driver.id).is_err()) {
            driver.binding.disconnect();
            return Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing)));
        }
    }
    document = &context.document();
    strip = context.target();
    guard = driver.binding.guard();
    animation.get()->runtime = &runtime;
    animation.get()->motion = driver.id;
    return Ok(EffectLease([animation = animation.clone(), binding = rstd::move(driver.binding)]() mutable {
        animation.get()->runtime = nullptr;
        binding.disconnect();
    }));
}

namespace {
struct TabStripMotion {
    using Node = TabStripMotionState;
    Rc<TabStripState> animation;
    NodeRef scroll;

    auto create() const -> ComposeResult<Node> { return Ok(Node { animation.clone(), scroll }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        state.scroll = scroll;
        return Ok(ModifierChange::None);
    }
};

auto tab_item(const TabItem &item, Index index, bool selected, bool rtl, Color active, Color inactive, Color focus,
              const Theme &theme, bool primary, source_location source) -> Element {
    auto color = selected ? active : inactive;
    if (!item.enabled)
        color = color.modulate({ .38f, .38f, .38f, .38f });
    auto format = theme.typography.get(primary ? Primary::LabelTextFont : Secondary::LabelTextFont).format();
    format.alignment = TextAlignment::Center;
    format.max_lines = 2;
    format.overflow = TextOverflow::Ellipsis;
    if (rtl)
        format.direction = TextDirection::RightToLeft;
    const ButtonContentScope scope { color, format, primary ? Primary::IconSize : Secondary::IconSize, leading_gap };
    Vec<Element> children;
    if (item.icon)
        children.push(item.icon->compose(compose::Key { "tab-icon"_str }, scope, source));
    if (item.content)
        children.push(item.content->compose(compose::Key { "tab-content"_str }, scope, source));
    else if (item.show_label && !item.label.is_empty())
        children.push(compose::text(item.label.as_str()).format(format).color(color));
    const bool stacked = children.len() == usize(2) && item.icon_position == TabIconPosition::Top;
    const auto height = stacked ? stacked_tab_height : Primary::ContainerHeight;
    auto content =
        element(TabContentLayout { stacked, rtl, height, Primary::ActiveIndicatorHeight }, rstd::move(children), source)
            .style(NodeStyleBuilder {}
                       .horizontal(Alignment::Stretch)
                       .vertical(Alignment::Stretch)
                       .hit_test_visible(false)
                       .build());
    ButtonStyle style { .container = transparent,
                        .content = color,
                        .outline = transparent,
                        .focus = focus,
                        .disabled_container = transparent,
                        .disabled_content = color,
                        .radius = 0,
                        .content_padding = { horizontal_padding, 0, horizontal_padding, 0 },
                        .outline_width = 0,
                        .minimum_width = 0,
                        .container_height = height,
                        .minimum_interactive_size = Primary::ContainerHeight };
    const ButtonShape shape = ShapeSpec::rounded(0);
    auto visual = button_surface(
        rstd::move(content),
        item.activated,
        style,
        { shape, shape },
        theme.motion,
        { .enabled = item.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing }, .right_to_left = rtl },
        source);
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::Tab;
    semantics.label = item.label.clone();
    semantics.selected = Some(bool(selected));
    semantics.collection_position = Some(SemanticsPosition { 0, index });
    const auto key = item.key.encoded();
    return with_semantics(rstd::move(visual), rstd::move(semantics)).key(compose::Key { key.as_str() });
}

[[vui::compose]]
auto tab_row(Index selected, Vec<TabItem> items, TabRowOptions options, bool primary, bool scrollable,
             source_location source) -> Element {
    const auto valid_color = [](const Option<Color> &color) {
        return !color || color->valid();
    };
    if (!finite(2 * options.edge_padding) || options.edge_padding < 0 || !finite(options.min_tab_width) ||
        options.min_tab_width < 0 || !valid_color(options.container_color) || !valid_color(options.active_color) ||
        !valid_color(options.inactive_color) || !valid_color(options.indicator_color) || items.len() > usize(~Index {}))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto theme = vui::compose::require(current_theme());
    const auto colors = theme.colors;
    const auto background =
        options.container_color.unwrap_or(colors.get(primary ? Primary::ContainerColor : Secondary::ContainerColor));
    const auto active = options.active_color.unwrap_or(
        colors.get(primary ? Primary::ActiveLabelTextColor : Secondary::ActiveLabelTextColor));
    const auto inactive = options.inactive_color.unwrap_or(
        colors.get(primary ? Primary::InactiveLabelTextColor : Secondary::InactiveLabelTextColor));
    const auto focus = colors.get(primary ? Primary::FocusIndicatorColor : Secondary::FocusIndicatorColor);
    const auto indicator_color = options.indicator_color.unwrap_or(
        colors.get(primary ? Primary::ActiveIndicatorColor : Secondary::ActiveIndicatorColor));
    const auto indicator_height = primary ? Primary::ActiveIndicatorHeight : Secondary::ActiveIndicatorHeight;
    const auto selected_key = usize(selected) < items.len()
                                  ? rstd::rc::make_rc<compose::Key>(items[usize(selected)].key)
                                  : Rc<compose::Key> {};
    Vec<Element> children;
    for (usize index {}; index < items.len(); ++index) {
        const auto &item = items[index];
        if (unsigned(item.icon_position) > unsigned(TabIconPosition::Leading))
            vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
        children.push(tab_item(item, Index(index.to_primitive()), index == usize(selected), options.right_to_left, active, inactive, focus, theme, primary, source));
    }
    auto indicator_style =
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_test_visible(false);
    auto indicator = native(LayoutKind::Leaf);
    if (selected_key) {
        if (options.indicator) {
            auto content = options.indicator->compose(compose::Key { "indicator-slot"_str },
                                                      { indicator_color, indicator_height },
                                                      source);
            indicator = compose::Stack { rstd::move(content) };
        } else {
            indicator_style.background(indicator_color);
            if (primary)
                indicator_style.radius(Primary::ActiveIndicatorHeight);
        }
    }
    children.push(rstd::move(indicator).style(rstd::move(indicator_style).build()).key(compose::Key { "indicator"_str }));

    auto remembered = compose::remember<Rc<TabStripState>>([] {
        return rstd::rc::make_rc<TabStripState>();
    });
    auto animation = vui::compose::require(remembered.get())->clone();
    auto scroll_node = compose::node();
    if (options.scroll_reference)
        scroll_node = *options.scroll_reference;
    auto strip =
        element(TabStripLayout { animation.clone(), selected_key, selected, scrollable && !items.is_empty() ? options.edge_padding : 0, options.min_tab_width, indicator_height, theme.motion.default_spatial, scrollable, options.right_to_left, options.indicator_full_width.unwrap_or(!primary) },
                rstd::move(children),
                source)
            .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build())
            .behavior(compose::Key { "tab-strip-motion"_str }, TabStripMotion { rstd::move(animation), scroll_node });
    strip = focus_group(with_semantics(
        rstd::move(strip),
        { .role = SemanticsRole::TabList,
          .collection = Some(SemanticsCollection { Some(Index(1)), Some(Index(items.len().to_primitive())), true }) }));
    if (scrollable) {
        const ScrollStyle scroll { .axes = { .horizontal = true, .vertical = false },
                                   .motion = { .enabled = true },
                                   .reverse_semantics = options.right_to_left };
        strip = scroll_view(rstd::move(strip), scroll, source)
                    .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build())
                    .reference(scroll_node);
    }

    auto divider = options.divider ? options.divider->compose(compose::Key { "divider-slot"_str }, source)
                                   : native(LayoutKind::Leaf)
                                         .style(NodeStyleBuilder {}
                                                    .height(tokens::DividerTokens::Thickness)
                                                    .background(colors.get(tokens::DividerTokens::Color))
                                                    .horizontal(Alignment::Stretch)
                                                    .build());
    divider = compose::Stack { rstd::move(divider) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::End).hit_test_visible(false).build());
    return compose::Stack { rstd::move(divider), rstd::move(strip) }.style(
        NodeStyleBuilder {}.background(background).horizontal(Alignment::Stretch).hit_self(false).build());
}
}

auto primary_tab_row(Index selected, Vec<TabItem> items, TabRowOptions options, source_location source) -> Element {
    return tab_row(selected, rstd::move(items), rstd::move(options), true, false, source);
}
auto secondary_tab_row(Index selected, Vec<TabItem> items, TabRowOptions options, source_location source) -> Element {
    return tab_row(selected, rstd::move(items), rstd::move(options), false, false, source);
}
auto primary_scrollable_tab_row(Index selected, Vec<TabItem> items, TabRowOptions options, source_location source)
    -> Element {
    return tab_row(selected, rstd::move(items), rstd::move(options), true, true, source);
}
auto secondary_scrollable_tab_row(Index selected, Vec<TabItem> items, TabRowOptions options, source_location source)
    -> Element {
    return tab_row(selected, rstd::move(items), rstd::move(options), false, true, source);
}
}
