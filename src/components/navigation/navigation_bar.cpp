module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.navigation_bar;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace vui::compose;
using namespace vui::material3::tokens::NavigationBarTokens;
using namespace vui::material3::tokens::NavigationBarVerticalItemTokens;
using rstd::cmp::max;
using rstd::cmp::min;
namespace HorizontalItem = vui::material3::tokens::NavigationBarHorizontalItemTokens;

namespace vui::material3 {
namespace {
constexpr Scalar item_gap = 8;
constexpr Scalar label_gap = 4;
constexpr Scalar horizontal_indicator_vertical_padding = HorizontalItem::ActiveIndicatorHeight - ItemIconSize;
constexpr float disabled_opacity = .38f;

struct BarGeometry {
    Scalar start, top, width, height, gap, min_item_width, max_item_width;
};

struct NavigationBarLayout {
    Insets insets;
    bool right_to_left;
    NavigationBarArrangement arrangement;
    bool short_bar;

    auto geometry(Size size, Scalar count) const -> BarGeometry {
        const auto start = min(insets.left, size.width);
        const auto end = min(insets.right, size.width - start);
        const auto top = min(insets.top, size.height);
        const auto bottom = min(insets.bottom, size.height - top);
        const auto width = size.width - start - end;
        const auto gap = count > 1 ? min(short_bar ? ItemBetweenSpace : item_gap, width / count) : Scalar(0);
        const auto spacing = gap * (count - 1);
        const auto fraction = arrangement == NavigationBarArrangement::Centered ? min(Scalar(1), (count + 3) / 10) : 1;
        return { start,
                 top,
                 width,
                 size.height - top - bottom,
                 gap,
                 max(Scalar(0), (width * fraction - spacing) / count),
                 (width - spacing) / count };
    }

    auto measure_short(LayoutMeasureContext &context, LayoutConstraints limits) const -> Result<Size, UiError> {
        const auto count = context.child_count();
        const auto preferred = short_navigation_bar_height(insets);
        const auto min_height = max(preferred, limits.min_height);
        auto max_height = limits.max_height;
        if (count == usize())
            return Ok(
                Size { limits.max_width.unwrap_or(limits.min_width), min(min_height, max_height.unwrap_or(min_height)) });

        const auto vertical_insets = insets.top + insets.bottom;
        const auto max_item_height = max_height ? Some(max(Scalar(0), *max_height - vertical_insets)) : None<Scalar>();
        const auto bounds = geometry({ limits.max_width.unwrap_or(0), preferred }, Scalar(count.to_primitive()));
        Vec<Size> measured;
        Scalar width {}, tallest {};
        for (usize index {}; index < count; ++index) {
            LayoutConstraints child { {}, max_item_height };
            if (limits.max_width) {
                auto item_width = bounds.min_item_width;
                if (bounds.min_item_width < bounds.max_item_width) {
                    const auto natural = rstd_try(context.measure_intrinsic_child(index));
                    item_width = min(bounds.max_item_width, max(item_width, natural.width));
                }
                child.min_width = item_width;
                child.max_width = Some(item_width);
            }
            const auto size = rstd_try(context.measure_child(index, child));
            measured.push(Size { size });
            tallest = max(tallest, size.height);
            width += size.width;
        }
        const auto desired_height = max(min_height, tallest + vertical_insets);
        const auto height = min(desired_height, max_height.unwrap_or(desired_height));
        const auto item_height = max(Scalar(0), height - vertical_insets);
        for (usize index {}; index < count; ++index) {
            const auto size = measured[index];
            if (size.height != item_height)
                rstd_try(context.measure_child(
                    index,
                    { Some(Scalar(size.width)), Some(Scalar(item_height)), size.width, item_height }));
        }
        return Ok(Size { limits.max_width.unwrap_or(max(limits.min_width, width + insets.left + insets.right)), height });
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (short_bar)
            return measure_short(context, limits);
        const auto preferred_height = navigation_bar_height(insets);
        const auto height = min(preferred_height, limits.max_height.unwrap_or(preferred_height));
        const auto count = context.child_count();
        if (count == usize())
            return Ok(Size { limits.max_width.unwrap_or(limits.min_width), height });
        const auto columns = Scalar(count.to_primitive());
        const auto bounds = geometry({ limits.max_width.unwrap_or(0), height }, columns);
        const auto max_width = limits.max_width ? Some(Scalar(bounds.max_item_width)) : None<Scalar>();
        LayoutConstraints child { max_width, Some(Scalar(bounds.height)), max_width ? bounds.min_item_width : Scalar(0), bounds.height };
        Scalar largest {};
        for (usize index {}; index < count; ++index) {
            const auto desired = rstd_try(context.measure_child(index, child));
            largest = max(largest, desired.width);
        }
        const auto natural = insets.left + insets.right + largest * columns + item_gap * (columns - 1);
        return Ok(Size { limits.max_width.unwrap_or(max(limits.min_width, natural)), height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto count = context.child_count();
        if (count == usize())
            return Ok(empty {});
        const auto bounds = geometry(size, Scalar(count.to_primitive()));
        auto item_width = [&](usize index) -> Result<Scalar, UiError> {
            if (!short_bar && bounds.min_item_width == bounds.max_item_width)
                return Ok(Scalar(bounds.max_item_width));
            const auto desired = rstd_try(context.desired_child(index));
            return Ok(short_bar ? desired.width
                                : min(bounds.max_item_width, max(bounds.min_item_width, desired.width)));
        };
        Scalar occupied = bounds.gap * Scalar((count - usize(1)).to_primitive());
        for (usize index {}; index < count; ++index) {
            occupied += rstd_try(item_width(index));
        }
        auto edge = bounds.start + (bounds.width + (right_to_left ? occupied : -occupied)) / 2;
        for (usize index {}; index < count; ++index) {
            const auto width = rstd_try(item_width(index));
            if (right_to_left)
                edge -= width;
            const Rect slot { edge, bounds.top, width, bounds.height };
            rstd_try(context.place_child(index, { slot, { width, bounds.height }, {} }));
            edge += right_to_left ? -bounds.gap : width + bounds.gap;
        }
        return short_bar ? context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) }) : Ok(empty {});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct ShortNavigationContentLayout {
    bool horizontal, right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints child { limits.max_width, limits.max_height };
        if (horizontal && child.max_height)
            child.max_height = Some(max(Scalar(0), *child.max_height - horizontal_indicator_vertical_padding));
        const auto icon = rstd_try(context.measure_child(usize(0), child));
        if (context.child_count() == usize(1))
            return Ok(Size { icon });

        if (horizontal) {
            if (child.max_width)
                child.max_width =
                    Some(max(Scalar(0), *child.max_width - icon.width - ItemActiveIndicatorIconLabelSpace));
            const auto label = rstd_try(context.measure_child(usize(1), child));
            const auto width = icon.width + label.width + ItemActiveIndicatorIconLabelSpace +
                               HorizontalItem::ActiveIndicatorLeadingSpace +
                               HorizontalItem::ActiveIndicatorTrailingSpace;
            return Ok(Size { width, max(icon.height, label.height) + horizontal_indicator_vertical_padding });
        }
        if (child.max_height)
            child.max_height = Some(max(Scalar(0), *child.max_height - icon.height - label_gap));
        const auto label = rstd_try(context.measure_child(usize(1), child));
        return Ok(Size { max(icon.width, label.width), icon.height + label_gap + label.height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (context.child_count() == usize(1)) {
            rstd_try(context.arrange_child(usize(0), { 0, 0, size.width, size.height }));
            return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
        }

        const auto icon = rstd_try(context.desired_child(usize(0)));
        if (horizontal) {
            const auto label = rstd_try(context.desired_child(usize(1)));
            const auto icon_width = min(icon.width, size.width);
            const auto gap = min(ItemActiveIndicatorIconLabelSpace, size.width - icon_width);
            const auto label_width = min(label.width, size.width - icon_width - gap);
            const auto start = (size.width - icon_width - gap - label_width) / 2;
            const auto icon_x = right_to_left ? start + label_width + gap : start;
            const auto label_x = right_to_left ? start : start + icon_width + gap;
            rstd_try(context.arrange_child(usize(0), { icon_x, 0, icon_width, size.height }));
            rstd_try(context.arrange_child(usize(1), { label_x, 0, label_width, size.height }));
        } else {
            const auto icon_height = min(icon.height, size.height);
            const auto label_y = min(size.height, icon_height + label_gap);
            rstd_try(context.arrange_child(usize(0), { 0, 0, size.width, icon_height }));
            rstd_try(context.arrange_child(usize(1), { 0, label_y, size.width, size.height - label_y }));
        }
        return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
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
    return color.modulate({ disabled_opacity, disabled_opacity, disabled_opacity, disabled_opacity });
}

auto make_navigation_bar(Vec<Element> items, NavigationBarOptions options, bool short_bar, source_location source)
    -> Element {
    const auto elevation = options.tonal_elevation.unwrap_or(short_bar ? 0 : ContainerElevation);
    const auto height = short_bar ? short_navigation_bar_height(options.insets) : navigation_bar_height(options.insets);
    if (!options.insets.valid() || !finite(options.insets.left + options.insets.right) || !finite(height) ||
        !finite(elevation) || elevation < 0 || (options.container_color && !options.container_color->valid()) ||
        items.len() > usize(~Index {}) || unsigned(options.arrangement) > unsigned(NavigationBarArrangement::Centered))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto color = options.container_color.unwrap_or(theme.colors.get(ContainerColor));
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection { Some(Index(1)), Some(Index(items.len().to_primitive())), true });
    auto bar =
        element(NavigationBarLayout { options.insets, options.right_to_left, options.arrangement, short_bar },
                rstd::move(items),
                source)
            .style(NodeStyleBuilder {}
                       .background(color == theme.colors.surface ? surface_color_at_elevation(theme.colors, elevation)
                                                                 : color)
                       .horizontal(Alignment::Stretch)
                       .hit_self(false)
                       .build());
    return with_semantics(rstd::move(bar), rstd::move(semantics));
}

auto navigation_item_semantics(ref<str> label, bool selected) -> SemanticsProperties {
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::Tab;
    semantics.label = String::make(label);
    semantics.selected = Some(bool(selected));
    return semantics;
}
} // namespace

auto navigation_bar_height(Insets insets) -> Scalar { return TallContainerHeight + insets.top + insets.bottom; }

auto navigation_bar(Vec<Element> items, NavigationBarOptions options, source_location source) -> Element {
    return make_navigation_bar(rstd::move(items), options, false, source);
}

auto navigation_bar_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                         NavigationBarItemOptions options, source_location source) -> Element {
    const auto indicator_width = options.indicator_width.unwrap_or(ActiveIndicatorWidth);
    if (!finite(indicator_width) || indicator_width <= 0)
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto &colors = theme.colors;
    const auto icon_color = colors.get(selected ? ItemActiveIconColor : ItemInactiveIconColor);
    const auto label_color = colors.get(selected ? ItemActiveLabelTextColor : ItemInactiveLabelTextColor);
    auto format = theme.typography.get(LabelTextFont).format();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    const auto centered =
        NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build();
    const ButtonContentScope icon_scope { options.enabled ? icon_color : disabled(colors.get(ItemInactiveIconColor)),
                                          format,
                                          ItemIconSize,
                                          label_gap };
    auto glyph =
        compose::Stack { icon.compose(compose::Key { "icon"_str }, icon_scope) }.style(NodeStyleBuilder {}
                                                                                           .width(ItemIconSize)
                                                                                           .height(ItemIconSize)
                                                                                           .horizontal(Alignment::Center)
                                                                                           .vertical(Alignment::Center)
                                                                                           .hit_test_visible(false)
                                                                                           .build());
    Vec<Element> content;
    content.push(compose::Stack { rstd::move(glyph) }.style(NodeStyleBuilder {}
                                                                .width(ActiveIndicatorWidth)
                                                                .height(ActiveIndicatorHeight)
                                                                .horizontal(Alignment::Center)
                                                                .hit_test_visible(false)
                                                                .build()));
    Option<ButtonSelectionLabel> selection_label;
    if (!label.is_empty()) {
        const auto color = options.enabled ? label_color : disabled(colors.get(ItemInactiveLabelTextColor));
        const ButtonContentScope label_scope { color, format, ItemIconSize, label_gap };
        auto caption = options.label_content ? options.label_content->compose(compose::Key { "label"_str }, label_scope)
                                             : compose::text(label).format(format).color(color);
        auto caption_box = compose::Stack { rstd::move(caption) }.style(centered);
        if (!options.always_show_label) {
            auto reference = compose::node();
            caption_box = rstd::move(caption_box).reference(reference);
            selection_label = Some(ButtonSelectionLabel { rstd::move(reference),
                                                          (ActiveIndicatorHeight - ItemIconSize) / 4 });
        }
        content.push(rstd::move(caption_box));
    }
    auto face =
        with_semantics(compose::Column { rstd::move(content) }.style(centered).gap(label_gap), { .exclude_subtree = true });
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = ActiveIndicatorWidth;
    style.container_height = TallContainerHeight;
    style.content_padding = { 0, 0, 0, 0 };
    style.content = colors.get(ItemInactiveIconColor);
    style.container = colors.get(ItemActiveIndicatorColor);
    style.disabled_container = style.container;
    const auto shape = ButtonShape::rounded(ActiveIndicatorHeight / 2);
    const auto frame = Some(ButtonContentFrame {
        .width = Some(Scalar(indicator_width)),
        .height = Some(Scalar(ActiveIndicatorHeight)),
        .selected = Some(bool(selected)),
        .selection_motion = Some(ButtonSelectionMotion { theme.motion.fast_spatial, theme.motion.default_effects }),
    });
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, { shape, shape }, theme.motion, { .enabled = options.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing } }, source, true, {}, {}, Alignment::Center, frame, rstd::move(selection_label));
    return with_semantics(rstd::move(item), navigation_item_semantics(label, selected));
}

auto short_navigation_bar_height(Insets insets) -> Scalar { return ContainerHeight + insets.top + insets.bottom; }

auto short_navigation_bar(Vec<Element> items, NavigationBarOptions options, source_location source) -> Element {
    return make_navigation_bar(rstd::move(items), options, true, source);
}

auto short_navigation_bar_item(String label, ButtonSlot icon, bool selected, ClickAction activated,
                               ShortNavigationBarItemOptions options, source_location source) -> Element {
    if (unsigned(options.icon_position) > unsigned(NavigationItemIconPosition::Start))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto &colors = theme.colors;
    const bool has_label = !label.is_empty() || options.label_content.is_some();
    const bool start_icon = options.icon_position == NavigationItemIconPosition::Start;
    const bool horizontal = has_label && start_icon;
    const auto icon_color = options.enabled ? colors.get(selected ? ItemActiveIconColor : ItemInactiveIconColor)
                                            : disabled(colors.get(ItemInactiveIconColor));
    const auto selected_label_color = start_icon ? ItemActiveIconColor : ItemActiveLabelTextColor;
    const auto label_color = options.enabled ? colors.get(selected ? selected_label_color : ItemInactiveLabelTextColor)
                                             : disabled(colors.get(ItemInactiveLabelTextColor));
    auto format = theme.typography.get(start_icon ? HorizontalItem::LabelTextFont : LabelTextFont).format();
    format.alignment = horizontal ? TextAlignment::Natural : TextAlignment::Center;
    format.wrap = TextWrap::Word;
    const auto gap = horizontal ? ItemActiveIndicatorIconLabelSpace : label_gap;
    const auto centered =
        NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build();
    auto glyph = compose::Stack { icon.compose(compose::Key { "icon"_str }, { icon_color, format, ItemIconSize, gap }) }.style(
        NodeStyleBuilder(centered).width(ItemIconSize).height(ItemIconSize).build());
    const auto indicator_height = start_icon ? HorizontalItem::ActiveIndicatorHeight : ActiveIndicatorHeight;
    if (!horizontal)
        glyph = compose::Stack { rstd::move(glyph) }.style(
            NodeStyleBuilder(centered).width(ActiveIndicatorWidth).height(indicator_height).build());
    Vec<Element> parts;
    parts.push(rstd::move(glyph));
    if (has_label) {
        const ButtonContentScope label_scope { label_color, format, ItemIconSize, gap };
        auto caption = options.label_content ? options.label_content->compose(compose::Key { "label"_str }, label_scope)
                                             : compose::text(label).format(format).color(label_color);
        parts.push(element(ShortNavigationContentLayout {}, elements({ rstd::move(caption) })).style(centered));
    }
    const auto vertical_alignment = has_label && !horizontal ? Alignment::Start : Alignment::Center;
    auto face = element(ShortNavigationContentLayout { horizontal, options.right_to_left }, rstd::move(parts))
                    .style(NodeStyleBuilder(centered).vertical(vertical_alignment).build());
    if (!label.is_empty())
        face = with_semantics(rstd::move(face), { .exclude_subtree = true });

    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = 0;
    style.container_height = 0;
    const auto vertical_padding = vertical_alignment == Alignment::Start ? ContainerBetweenSpace : 0;
    style.content_padding = { 0, vertical_padding, 0, vertical_padding };
    style.content = colors.get(selected ? ItemActiveIconColor : ItemInactiveIconColor);
    style.container = colors.get(ItemActiveIndicatorColor);
    style.disabled_container = style.container;
    const auto shape = theme.shapes.get(ItemActiveIndicatorShape);
    const auto frame = Some(ButtonContentFrame {
        .width = horizontal ? None<Scalar>() : Some(Scalar(ActiveIndicatorWidth)),
        .height = horizontal ? None<Scalar>() : Some(Scalar(indicator_height)),
        .vertical_content_alignment = vertical_alignment,
        .selected = Some(bool(selected)),
    });
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, { shape, shape }, theme.motion, { .enabled = options.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing }, .right_to_left = options.right_to_left }, source, true, {}, {}, Alignment::Center, frame);
    return with_semantics(rstd::move(item), navigation_item_semantics(label, selected));
}
}
