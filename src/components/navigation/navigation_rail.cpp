module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.navigation_rail;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using namespace vui::material3::tokens::NavigationRailBaselineItemTokens;
using namespace vui::material3::tokens::NavigationRailCollapsedTokens;
using namespace vui::material3::tokens::NavigationRailColorTokens;
using namespace vui::material3::tokens::NavigationRailVerticalItemTokens;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Scalar rail_padding = 4;
constexpr Scalar header_spacing = 8 + 2 * rail_padding;
constexpr Scalar label_bottom_padding = 4;
constexpr float disabled_opacity = .38f;
constexpr Scalar wide_item_inset = 20;
constexpr Scalar wide_item_minimum_height = 48;

namespace Expanded = tokens::NavigationRailExpandedTokens;
namespace Horizontal = tokens::NavigationRailHorizontalItemTokens;

struct RailLayout {
    Insets insets;
    Scalar preferred_width;
    bool has_header;

    auto gap_before(usize index) const -> Scalar {
        if (index == usize())
            return 0;
        return has_header && index == usize(1) ? header_spacing : rail_padding;
    }

    auto content_width(Scalar width) const -> Scalar { return max(Scalar(0), width - insets.left - insets.right); }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width = max(limits.min_width, min(preferred_width, limits.max_width.unwrap_or(preferred_width)));
        const auto vertical_padding = insets.top + insets.bottom + 2 * rail_padding;
        LayoutConstraints child{Some(content_width(width)), {}};
        Scalar occupied{};
        for (usize index{}; index < context.child_count(); ++index) {
            occupied += gap_before(index);
            if (limits.max_height)
                child.max_height = Some(max(Scalar(0), *limits.max_height - vertical_padding - occupied));
            const auto desired = rstd_try(context.measure_child(index, child));
            occupied += desired.height;
        }
        if (has_header && context.child_count() == usize(1))
            occupied += header_spacing - rail_padding;
        return Ok(Size{width, limits.max_height.unwrap_or(max(limits.min_height, occupied + vertical_padding))});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto left = min(insets.left, size.width);
        const auto top = min(insets.top + rail_padding, size.height);
        const auto bottom = max(top, size.height - insets.bottom - rail_padding);
        const auto width = content_width(size.width);
        auto y = top;
        for (usize index{}; index < context.child_count(); ++index) {
            y = min(bottom, y + gap_before(index));
            const auto desired = rstd_try(context.desired_child(index));
            const auto child_width = min(width, desired.width);
            const auto child_height = min(bottom - y, desired.height);
            rstd_try(context.arrange_child(index, {left + (width - child_width) / 2, y, child_width, child_height}));
            y = min(bottom, y + child_height);
        }
        return context.set_clip({true, Shape::rectangle({0, 0, size.width, size.height})});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto disabled(Color color) -> Color {
    return color.modulate({disabled_opacity, disabled_opacity, disabled_opacity, disabled_opacity});
}

struct WideRailTarget {
    Scalar width, spacing;
    SpringSpec motion;

    auto operator==(const WideRailTarget &) const -> bool = default;
};

struct WideRailSize {
    WideRailTarget target{};
    SpringTransition width, spacing;
    bool initialized{}, pending{};
    Serial time{};
    MotionRuntime *runtime{};
    MotionId driver;

    auto retarget(WideRailTarget desired) -> Result<empty, UiError> {
        if (!initialized) {
            width = SpringTransition(desired.width, .1, .1);
            spacing.snap(desired.spacing, time);
            initialized = true;
        } else if (target != desired) {
            if (runtime)
                rstd_try(runtime->request(driver), Err(UiError::Routing));
            pending = true;
        }
        target = desired;
        return Ok(empty{});
    }

    auto running() const -> bool { return width.running(time) || spacing.running(time); }

    void sample(Serial now) {
        time = max(time, now);
        if (!pending)
            return;
        width.retarget(target.width, time, target.motion);
        spacing.retarget(target.spacing, time, target.motion);
        pending = false;
    }
};

struct WideRailLayout {
    Rc<WideRailSize> frame;
    Insets insets;
    Scalar top_padding, header_spacing;
    Option<Scalar> expanded_width;
    ShapeSpec shape;
    SpringSpec motion;
    WideNavigationRailArrangement arrangement, collapsed_arrangement;
    bool header, footer, expanded, right_to_left;

    auto target_spacing() const -> Scalar { return expanded ? Scalar(0) : ItemVerticalSpace; }

    auto item_spacing() const -> Scalar {
        return max(Scalar(0), min(ItemVerticalSpace, frame->spacing.sample(frame->time).value));
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto horizontal = insets.left + insets.right;
        const auto vertical = insets.top + top_padding + insets.bottom;
        const bool intrinsic = context.measuring_intrinsics();
        auto desired = expanded ? expanded_width.unwrap_or(Expanded::ContainerWidthMinimum) : ContainerWidth;
        const bool fit_contents = expanded && !expanded_width;
        const auto preferred = fit_contents ? Expanded::ContainerWidthMaximum : desired;
        const auto width_limit = limits.max_width.unwrap_or(preferred + horizontal);
        const auto inner = min(preferred, max(Scalar(0), width_limit - horizontal));
        const auto gap = intrinsic || !frame->initialized ? target_spacing() : item_spacing();
        const auto item_height =
            wide_item_minimum_height + (ContainerHeight - wide_item_minimum_height) * (gap / ItemVerticalSpace);
        Scalar occupied{};
        auto measure_child = [&](usize index, Scalar minimum_height) -> Result<empty, UiError> {
            const auto height =
                limits.max_height ? Some(max(Scalar(0), *limits.max_height - vertical - occupied)) : None<Scalar>();
            const auto min_height = height ? min(minimum_height, *height) : minimum_height;
            const auto child = rstd_try(context.measure_child(index, {Some(Scalar(inner)), height, 0, min_height}));
            occupied += child.height;
            if (fit_contents)
                desired = max(desired, child.width);
            return Ok(empty{});
        };
        const auto first_item = header ? usize(1) : usize();
        const auto item_end = context.child_count() - usize(footer ? 1 : 0);
        if (header)
            rstd_try(measure_child(usize(), 0));
        const auto first_gap = occupied > 0 ? header_spacing : Scalar(0);
        if (footer)
            rstd_try(measure_child(item_end, 0));
        for (auto index = first_item; index < item_end; ++index) {
            occupied += index == first_item ? first_gap : gap;
            rstd_try(measure_child(index, item_height));
        }
        if (!intrinsic)
            rstd_try(frame.get()->retarget({desired, target_spacing(), motion}));
        const auto sampled =
            intrinsic
                ? desired
                : max(ContainerWidth, min(Expanded::ContainerWidthMaximum, frame->width.sample(frame->time).value));
        const auto width =
            max(limits.min_width, min(sampled + horizontal, limits.max_width.unwrap_or(sampled + horizontal)));
        const auto height = limits.max_height.unwrap_or(max(limits.min_height, occupied + vertical));
        return Ok(Size{width, height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.set_clip({true, shape.resolve({0, 0, size.width, size.height}, right_to_left)}));
        const auto start = min(insets.left, size.width);
        const auto end = min(insets.right, size.width - start);
        const auto available = size.width - start - end;
        const auto top = min(insets.top + top_padding, size.height);
        const auto bottom = max(top, size.height - insets.bottom);
        auto place = [&](usize index, Size desired, Scalar y, Scalar limit) {
            const auto width = min(available, desired.width);
            const auto x = right_to_left ? size.width - start - width : start;
            return context.arrange_child(index, {x, y, width, min(limit - y, desired.height)});
        };

        const auto first_item = header ? usize(1) : usize();
        const auto item_end = context.child_count() - usize(footer ? 1 : 0);
        auto origin = top;
        if (header) {
            const auto desired = rstd_try(context.desired_child(usize()));
            rstd_try(place(usize(), desired, top, bottom));
            origin = min(bottom, top + desired.height);
        }
        auto items_bottom = bottom;
        Size footer_size{};
        if (footer) {
            footer_size = rstd_try(context.desired_child(item_end));
            items_bottom = max(origin, bottom - footer_size.height);
        }
        if (origin > top)
            origin = min(items_bottom, origin + header_spacing);

        const auto gap = item_spacing();
        if (item_end > first_item && (arrangement != WideNavigationRailArrangement::Top ||
                                      collapsed_arrangement != WideNavigationRailArrangement::Top)) {
            Scalar occupied = gap * Scalar((item_end - first_item - usize(1)).to_primitive());
            for (auto index = first_item; index < item_end; ++index)
                occupied += rstd_try(context.desired_child(index)).height;
            const auto latest = items_bottom - occupied;
            const auto aligned = [&](WideNavigationRailArrangement value) {
                if (value == WideNavigationRailArrangement::Top)
                    return origin;
                const auto y =
                    value == WideNavigationRailArrangement::Center ? (insets.top + bottom - occupied) / 2 : latest;
                return max(origin, min(y, latest));
            };
            const auto expanded_origin = aligned(arrangement);
            const auto collapsed_origin =
                arrangement == collapsed_arrangement ? expanded_origin : aligned(collapsed_arrangement);
            origin = expanded_origin + (collapsed_origin - expanded_origin) * (gap / ItemVerticalSpace);
        }
        for (auto index = first_item; index < item_end; ++index) {
            const auto desired = rstd_try(context.desired_child(index));
            rstd_try(place(index, desired, origin, items_bottom));
            origin = min(items_bottom, origin + desired.height + gap);
        }
        if (footer)
            return place(item_end, footer_size, items_bottom, bottom);
        return Ok(empty{});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct HorizontalRailItemLayout {
    bool right_to_left;

    auto insets(Scalar width) const -> Insets {
        const auto full = Horizontal::FullWidthLeadingSpace + Horizontal::FullWidthTrailingSpace;
        const auto fraction = min(Scalar(1), max(Scalar(0), width - IconSize) / full);
        return {Horizontal::FullWidthLeadingSpace * fraction, 0, Horizontal::FullWidthTrailingSpace * fraction, 0};
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto padding = insets(limits.max_width.unwrap_or(IconSize + Horizontal::FullWidthLeadingSpace +
                                                               Horizontal::FullWidthTrailingSpace));
        const auto height =
            min(Horizontal::ActiveIndicatorHeight, limits.max_height.unwrap_or(Horizontal::ActiveIndicatorHeight));
        const auto icon = rstd_try(context.measure_child(usize(), {limits.max_width, Some(Scalar(height))}));
        const auto occupied = padding.left + icon.width + Horizontal::IconLabelSpace + padding.right;
        const auto remaining = limits.max_width ? Some(max(Scalar(0), *limits.max_width - occupied)) : None<Scalar>();
        const auto label = rstd_try(context.measure_child(usize(1), {remaining, Some(Scalar(height))}));
        const auto width = occupied + label.width;
        return Ok(Size{min(limits.max_width.unwrap_or(width), width), height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto padding = insets(size.width);
        const auto place = [&](usize index, Scalar start, Size wanted) {
            const auto width = min(wanted.width, max(Scalar(0), size.width - start));
            const auto height = min(wanted.height, size.height);
            const auto x = right_to_left ? size.width - start - width : start;
            return context.arrange_child(index, {x, (size.height - height) / 2, width, height});
        };
        const auto icon = rstd_try(context.desired_child(usize()));
        const auto label = rstd_try(context.desired_child(usize(1)));
        rstd_try(place(usize(), padding.left, icon));
        const auto label_start = min(size.width, padding.left + icon.width + Horizontal::IconLabelSpace);
        return place(usize(1), label_start, label);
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

struct WideRailMotionState {
    Rc<WideRailSize> frame;
    UiDocument *document{};
    UiId node;

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!frame->pending && !frame->running())
            return Ok(MotionStatus::Idle);
        frame.get()->sample(context.now_ns());
        rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        if (!frame->running())
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(frame->time + min(interval, ~Serial{} - frame->time)));
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::WideRailMotionState> : ImplBase<vui::material3::WideRailMotionState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct WideRailMotion {
    using State = WideRailMotionState;
    Rc<WideRailSize> frame;

    auto create() const -> State { return {frame.clone()}; }
    auto update(State &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty{}); }
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto &runtime = context.session().motion();
        auto driver =
            rstd_try(runtime.bind(rstd::move(receiver)), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        state.document = &context.document();
        state.node = context.target();
        state.frame.get()->runtime = &runtime;
        state.frame.get()->driver = driver.id;
        return Ok(EffectLease([frame = state.frame.clone(), binding = rstd::move(driver.binding)]() mutable {
            frame.get()->runtime = nullptr;
            binding.disconnect();
        }));
    }
};
}

auto navigation_rail_width(Insets insets, Option<Scalar> width) -> Scalar {
    return width.unwrap_or(NarrowContainerWidth) + insets.left + insets.right;
}

auto navigation_rail(Vec<Element> items, NavigationRailOptions options, source_location source) -> Element {
    const auto preferred_width = navigation_rail_width(options.insets, options.width);
    if (!options.insets.valid() || !finite(preferred_width) ||
        (options.width && *options.width < NarrowContainerWidth) ||
        !finite(options.insets.top + options.insets.bottom + 2 * rail_padding) ||
        (options.container_color && !options.container_color->valid()) || items.len() > usize(~Index{}))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const auto color = options.container_color.unwrap_or(theme.colors.get(ContainerColor));
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection{Some(Index(items.len().to_primitive())), Some(Index(1)), false});
    const bool has_header = options.header.is_some();
    if (has_header)
        items.insert(usize(),
                     compose::Stack{rstd::move(*options.header)}.style(NodeStyleBuilder{}.hit_self(false).build()));
    auto rail = element(RailLayout{options.insets, preferred_width, has_header}, rstd::move(items), source)
                    .style(NodeStyleBuilder{}.background(color).vertical(Alignment::Stretch).hit_self(false).build());
    return with_semantics(rstd::move(rail), rstd::move(semantics));
}

auto navigation_rail_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                          NavigationRailItemOptions options, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto &colors = theme.colors;
    const auto icon_color = options.enabled ? colors.get(selected ? ItemActiveIcon : ItemInactiveIcon)
                                            : disabled(colors.get(ItemInactiveIcon));
    const auto label_color = options.enabled ? colors.get(selected ? ItemActiveLabelText : ItemInactiveLabelText)
                                             : disabled(colors.get(ItemInactiveLabelText));
    auto format = theme.typography.get(LabelTextFont).format();
    format.alignment = TextAlignment::Center;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;

    const bool has_label = !label.is_empty() || options.label_content.is_some();
    const bool show_label = has_label && (options.always_show_label || selected);
    const auto indicator_height = has_label ? ActiveIndicatorHeight : ActiveIndicatorWidth;
    const auto centered =
        NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build();
    auto glyph =
        compose::Stack{icon.compose(compose::Key{"icon"_str}, {icon_color, format, IconSize, IconLabelSpace})}.style(
            NodeStyleBuilder(centered).width(IconSize).height(IconSize).build());
    Vec<Element> content;
    content.push(compose::Stack{rstd::move(glyph)}.style(
        NodeStyleBuilder(centered).width(ActiveIndicatorWidth).height(indicator_height).build()));
    if (show_label) {
        const ButtonContentScope scope{label_color, format, IconSize, IconLabelSpace};
        auto caption = options.label_content ? options.label_content->compose(compose::Key{"label"_str}, scope)
                                             : compose::text(label).format(format).color(label_color);
        content.push(compose::Stack{rstd::move(caption)}.style(centered));
    }
    auto face = compose::Column{rstd::move(content)}.style(centered).gap(IconLabelSpace);
    if (!label.is_empty())
        face = with_semantics(rstd::move(face), {.exclude_subtree = true});

    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = NarrowContainerWidth;
    style.container_height = ActiveIndicatorWidth;
    style.content_padding = {0, 0, 0, show_label ? label_bottom_padding : 0};
    style.content = colors.get(selected ? ItemActivePressedStateLayer : ItemInactivePressedStateLayer);
    style.container = selected ? colors.get(ItemActiveIndicator) : Color{0, 0, 0, 0};
    style.disabled_container = style.container;
    const auto shape = theme.shapes.get(ActiveIndicatorShape);
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, {shape, shape}, theme.motion,
                               {.enabled = options.enabled, .indication = {.focus = ButtonFocusIndication::InsetRing}},
                               source, true, {}, {}, Alignment::Center,
                               Some(ButtonContentFrame{.width = Some(Scalar(ActiveIndicatorWidth)),
                                                       .height = Some(Scalar(indicator_height))}));
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::Tab;
    semantics.label = String::make(label);
    semantics.selected = Some(bool(selected));
    return with_semantics(rstd::move(item), rstd::move(semantics));
}

auto wide_navigation_rail(Vec<Element> items, bool expanded, WideNavigationRailOptions options, source_location source)
    -> Element {
    const auto fixed = options.expanded_width.unwrap_or(Expanded::ContainerWidthMinimum);
    const auto collapsed_arrangement = options.collapsed_arrangement.unwrap_or(options.arrangement);
    const auto header_spacing = options.header_spacing.unwrap_or(HeaderSpaceMinimum);
    if (!options.insets.valid() ||
        !finite(Expanded::ContainerWidthMaximum + options.insets.left + options.insets.right) ||
        !finite(options.insets.top + options.top_padding + options.insets.bottom) || options.top_padding < 0 ||
        !finite(header_spacing) || header_spacing < 0 ||
        !finite(fixed) || fixed < Expanded::ContainerWidthMinimum || fixed > Expanded::ContainerWidthMaximum ||
        (options.container_color && !options.container_color->valid()) || items.len() > usize(~Index{}) ||
        unsigned(options.arrangement) > unsigned(WideNavigationRailArrangement::Bottom) ||
        unsigned(collapsed_arrangement) > unsigned(WideNavigationRailArrangement::Bottom))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const bool modal = options.modal && expanded;
    const auto role = modal ? Expanded::ModalContainerColor : expanded ? Expanded::ContainerColor : ContainerColor;
    const auto color = options.container_color.unwrap_or(theme.colors.get(role));
    const auto shape =
        theme.shapes.get(modal ? Expanded::ModalContainerShape : tokens::NavigationRailCollapsedTokens::ContainerShape);
    const auto motion = options.modal ? theme.motion.fast_spatial : theme.motion.default_spatial;
    const auto destinations = Index(items.len().to_primitive());
    const bool has_header = options.header.is_some();
    if (has_header)
        items.insert(usize(), compose::Stack{rstd::move(*options.header)}
                                  .style(NodeStyleBuilder{}.hit_self(false).build())
                                  .key(compose::Key{"wide-navigation-rail-header"_str}));
    const bool has_footer = options.footer.is_some();
    if (has_footer)
        items.push(compose::Stack{rstd::move(*options.footer)}
                       .style(NodeStyleBuilder{}.hit_self(false).build())
                       .key(compose::Key{"wide-navigation-rail-footer"_str}));
    const auto state = compose::remember<Rc<WideRailSize>>([] { return rstd::rc::make_rc<WideRailSize>(); });
    auto frame = vui::compose::require(state.get())->clone();
    auto rail = element(WideRailLayout{frame.clone(), options.insets, options.top_padding, header_spacing, options.expanded_width,
                                       shape, motion, options.arrangement, collapsed_arrangement, has_header,
                                       has_footer, expanded, options.right_to_left},
                        rstd::move(items), source)
                    .style(NodeStyleBuilder{}.background(color).vertical(Alignment::Stretch).hit_self(false).build())
                    .behavior(compose::Key{"wide-navigation-rail-motion"_str}, WideRailMotion{rstd::move(frame)});
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection{Some(Index(destinations)), Some(Index(1)), false});
    return with_semantics(rstd::move(rail), rstd::move(semantics));
}

auto wide_navigation_rail_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                               WideNavigationRailItemOptions options, source_location source) -> Element {
    if (unsigned(options.icon_position) > unsigned(NavigationItemIconPosition::Start))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto &colors = theme.colors;
    const bool has_label = !label.is_empty() || options.label_content.is_some();
    const bool horizontal = has_label && options.icon_position == NavigationItemIconPosition::Start;
    const auto icon_color = options.enabled ? colors.get(selected ? ItemActiveIcon : ItemInactiveIcon)
                                            : disabled(colors.get(ItemInactiveIcon));
    const auto label_color =
        !options.enabled
            ? disabled(colors.get(ItemInactiveLabelText))
            : colors.get(selected ? (horizontal ? ItemActiveIcon : ItemActiveLabelText) : ItemInactiveLabelText);
    auto format = theme.typography.get(horizontal ? Horizontal::LabelTextFont : LabelTextFont).format();
    format.alignment = horizontal ? TextAlignment::Natural : TextAlignment::Center;
    format.wrap = TextWrap::Word;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    const auto gap = horizontal ? Horizontal::IconLabelSpace : IconLabelSpace;
    const auto centered =
        NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build();
    auto glyph = compose::Stack{icon.compose(compose::Key{"icon"_str}, {icon_color, format, IconSize, gap})}.style(
        NodeStyleBuilder(centered).width(IconSize).height(IconSize).build());

    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = horizontal ? Scalar(0) : ContainerWidth;
    style.container_height = horizontal  ? Horizontal::ActiveIndicatorHeight
                             : has_label ? Scalar(0)
                                         : ActiveIndicatorWidth;
    style.content_padding =
        horizontal ? (options.right_to_left ? Insets{0, 0, wide_item_inset, 0} : Insets{wide_item_inset, 0, 0, 0})
                   : Insets{};
    style.content = colors.get(selected ? ItemActivePressedStateLayer : ItemInactivePressedStateLayer);
    style.container = colors.get(ItemActiveIndicator);
    style.disabled_container = style.container;

    const auto indicator_height = has_label ? ActiveIndicatorHeight : ActiveIndicatorWidth;
    ButtonContentFrame frame{.selected = Some(bool(selected))};
    Vec<Element> children;
    if (horizontal) {
        children.push(rstd::move(glyph));
    } else {
        frame.width = Some(Scalar(ActiveIndicatorWidth));
        frame.height = Some(Scalar(indicator_height));
        if (has_label)
            frame.vertical_content_alignment = Alignment::Start;
        children.push(compose::Stack{rstd::move(glyph)}.style(
            NodeStyleBuilder(centered).width(ActiveIndicatorWidth).height(indicator_height).build()));
    }
    if (has_label) {
        const ButtonContentScope scope{label_color, format, IconSize, gap};
        auto caption = options.label_content ? options.label_content->compose(compose::Key{"label"_str}, scope)
                                             : compose::text(label).format(format).color(label_color);
        children.push(compose::Stack{rstd::move(caption)}.style(centered));
    }
    auto face = horizontal
                    ? element(HorizontalRailItemLayout{options.right_to_left}, rstd::move(children)).style(centered)
                    : compose::Column{rstd::move(children)}.style(centered).gap(gap);
    if (!label.is_empty())
        face = with_semantics(rstd::move(face), {.exclude_subtree = true});
    const auto shape = theme.shapes.get(ActiveIndicatorShape);
    const auto alignment = horizontal ? (options.right_to_left ? Alignment::End : Alignment::Start) : Alignment::Center;
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, {shape, shape}, theme.motion,
                               {.enabled = options.enabled,
                                .indication = {.focus = ButtonFocusIndication::InsetRing},
                                .right_to_left = options.right_to_left},
                               source, true, {}, {}, alignment, Some(frame));
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::Tab;
    semantics.label = String::make(label);
    semantics.selected = Some(bool(selected));
    return with_semantics(rstd::move(item), rstd::move(semantics));
}

}
