module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.segmented_button;
import :components.buttons.button_surface;
import :icons.vector_icons;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::OutlinedSegmentedButtonTokens;
constexpr Scalar icon_spacing = 8;
constexpr Scalar selected_z_index = 5;

struct SegmentedContentLayout {
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints child { limits.max_width, limits.max_height };
        if (context.child_count() == usize(1))
            return context.measure_child(usize(0), child);
        const auto icon = rstd_try(context.measure_child(usize(1), child));
        auto gap = icon_spacing;
        if (limits.max_width) {
            const auto remaining = *limits.max_width - icon.width;
            gap = min(gap, remaining);
            child.max_width = Some(remaining - gap);
        }
        const auto label = rstd_try(context.measure_child(usize(0), child));
        return Ok(Size { icon.width + gap + label.width, max(icon.height, label.height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (context.child_count() == usize(1))
            return context.arrange_child(usize(0), { 0, 0, size.width, size.height });
        const auto label = rstd_try(context.desired_child(usize(0)));
        const auto icon = rstd_try(context.desired_child(usize(1)));
        const auto icon_width = min(size.width, icon.width);
        const auto gap = min(icon_spacing, size.width - icon_width);
        const auto label_width = min(label.width, size.width - icon_width - gap);
        const auto icon_x = right_to_left ? label_width + gap : 0;
        const auto label_x = right_to_left ? 0 : icon_width + gap;
        rstd_try(context.arrange_child(usize(1), { icon_x, 0, icon_width, size.height }));
        return context.arrange_child(usize(0), { label_x, 0, label_width, size.height });
    }
};

struct SegmentedLayout {
    Scalar overlap;
    bool right_to_left, equal_widths;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto count = context.child_count();
        if (count == usize())
            return Ok(Size {});
        const auto columns = Scalar(count.to_primitive());
        const auto overlap_limit = limits.max_width ? min(overlap, *limits.max_width / columns) : overlap;
        LayoutConstraints child { limits.max_width, limits.max_height };
        if (limits.max_width && equal_widths)
            child.max_width = Some((*limits.max_width + overlap_limit * (columns - 1)) / columns);
        Size largest {};
        Scalar total {};
        for (usize index {}; index < count; ++index) {
            const auto desired = rstd_try(context.measure_child(index, child));
            largest.width = max(largest.width, desired.width);
            largest.height = max(largest.height, desired.height);
            total += desired.width - (index == usize() ? 0 : min(overlap_limit, desired.width));
        }
        const auto width = equal_widths
                               ? largest.width + max(Scalar(0), largest.width - overlap_limit) * (columns - 1)
                               : total;
        return Ok(Size { width, largest.height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto count = context.child_count();
        if (count == usize())
            return Ok(empty {});
        const auto columns = Scalar(count.to_primitive());
        const auto gap = min(overlap, size.width / columns);
        if (!equal_widths) {
            Scalar natural {};
            for (usize index {}; index < count; ++index)
                natural += rstd_try(context.desired_child(index)).width;
            if (natural > 0) {
                const auto factor = (size.width + gap * (columns - 1)) / natural;
                Scalar position {};
                for (usize index {}; index < count; ++index) {
                    const auto desired = rstd_try(context.desired_child(index));
                    const auto width = desired.width * factor;
                    const auto x = right_to_left ? size.width - position - width : position;
                    rstd_try(context.place_child(index, { { x, 0, width, size.height }, { width, size.height }, {} }));
                    position += width - gap;
                }
                return Ok(empty {});
            }
        }
        const auto width = (size.width + gap * (columns - 1)) / columns;
        const auto stride = width - gap;
        for (usize index {}; index < count; ++index) {
            const auto position = right_to_left ? count - index - usize(1) : index;
            const Rect slot { Scalar(position.to_primitive()) * stride, 0, width, size.height };
            rstd_try(context.place_child(index, { slot, { width, size.height }, {} }));
        }
        return Ok(empty {});
    }
};

template <class Layout>
struct SegmentedElement {
    Layout layout;
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

constexpr PathCommand check_path[] { { PathVerb::Move, { 3, 12.5 } },
                                     { PathVerb::Line, { 4.5, 11 } },
                                     { PathVerb::Line, { 9, 15.5 } },
                                     { PathVerb::Line, { 19.5, 5 } },
                                     { PathVerb::Line, { 21, 6.5 } },
                                     { PathVerb::Line, { 9, 18.5 } },
                                     { PathVerb::Close } };
constexpr IconPathSegment check_icon[] { { 0, slice<PathCommand>::from_array(check_path), {} } };

auto alpha(Color color, float opacity) -> Color { return color.modulate({ opacity, opacity, opacity, opacity }); }

auto segmented_style(const Theme &theme, bool selected) -> ButtonStyle {
    const auto &colors = theme.colors;
    auto style = button_style(theme, ButtonVariant::Outlined);
    style.container = selected ? colors.get(SelectedContainerColor) : Color { 0, 0, 0, 0 };
    style.disabled_container = style.container;
    style.content = colors.get(selected ? SelectedLabelTextColor : UnselectedLabelTextColor);
    style.disabled_content = alpha(colors.get(DisabledLabelTextColor), DisabledLabelTextOpacity);
    style.outline = colors.get(OutlineColor);
    style.disabled_outline = Some(alpha(style.outline, DisabledOutlineOpacity));
    style.focus = colors.get(FocusIndicatorColor);
    style.container_height = ContainerHeight;
    style.outline_width = OutlineWidth;
    style.content_padding.left = style.content_padding.right = 12;
    return style;
}

auto segmented_row(slice<SegmentedButtonItem> items, Action<void(compose::Key, bool)> changed,
                   const SegmentedButtonOptions &options, SemanticsRole role, source_location source) -> Element {
    const auto count = items.len();
    const auto overlap = options.overlap ? *options.overlap : OutlineWidth;
    if (!finite(overlap) || overlap < 0 || count > usize(~Index {}))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto selected = options.selected_style ? *options.selected_style : segmented_style(theme, true);
    const auto unselected = options.unselected_style ? *options.unselected_style : segmented_style(theme, false);
    const auto metrics = options.size ? Some(button_metrics(theme, *options.size)) : None<ButtonMetrics>();
    const auto base_shape = options.shape ? *options.shape
                            : metrics     ? ButtonShape::rounded(metrics->height / 2)
                                          : theme.shapes.get(tokens::OutlinedSegmentedButtonTokens::Shape);
    auto format = theme.typography.get(LabelTextFont).format();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    if (options.right_to_left)
        format.direction = TextDirection::RightToLeft;
    Vec<Element> children;
    for (usize index {}; index < count; ++index) {
        const auto &item = items[index];
        auto style = item.selected ? selected : unselected;
        if (metrics && !(item.selected ? options.selected_style : options.unselected_style)) {
            style.container_height = metrics->height;
            style.minimum_interactive_size = metrics->height;
            style.minimum_width = metrics->height;
            style.content_padding.top = style.content_padding.bottom = 0;
            style.outline_width = metrics->outline_width;
        }
        if (options.right_to_left)
            rstd::swap(style.content_padding.left, style.content_padding.right);
        const ButtonContentScope scope { item.enabled ? style.content : style.disabled_content, format, IconSize, icon_spacing };
        const auto &configured_icon = item.selected ? item.selected_icon : item.unselected_icon;
        auto icon = configured_icon ? Some(ButtonSlot(*configured_icon)) : None<ButtonSlot>();
        if (!icon && item.selected && options.show_default_icon) {
            icon = Some(ButtonSlot { [](const ButtonContentScope &scope) {
                return symbol(VectorIcon { slice<IconPathSegment>::from_array(check_icon) }, scope.icon_size, scope.color)
                    .unwrap();
            } });
        }
        auto label_slot = item.content ? Some(ButtonSlot(*item.content)) : None<ButtonSlot>();
        Vec<Element> slots;
        slots.push(button_content({ .label = item.label.clone(), .content = rstd::move(label_slot) }, scope, options.right_to_left));
        if (icon)
            slots.push(
                compose::Stack { icon->compose(compose::Key { "icon"_str }, scope) }.style(NodeStyleBuilder {}
                                                                                               .width(scope.icon_size)
                                                                                               .height(scope.icon_size)
                                                                                               .vertical(Alignment::Center)
                                                                                               .hit_self(false)
                                                                                               .build()));
        auto content =
            element(SegmentedElement { SegmentedContentLayout { options.right_to_left } }, rstd::move(slots), source)
                .style(NodeStyleBuilder {}
                           .vertical(Alignment::Center)
                           .horizontal(Alignment::Center)
                           .hit_self(false)
                           .build());
        auto shape = base_shape;
        if (item.shape)
            shape = *item.shape;
        else if (count > usize(1)) {
            const auto corners = (index == usize() ? 9u : 0u) | (index + usize(1) == count ? 6u : 0u);
            shape = base_shape.with_corners(corners);
        }
        auto action = ClickAction { [key = item.key, selected = item.selected, changed] {
            changed(key, !selected);
        } };
        auto interaction = item.interaction_source ? Some(ButtonInteractionSource(*item.interaction_source))
                                                   : None<ButtonInteractionSource>();
        auto button = button_surface(rstd::move(content), rstd::move(action), style, { shape, shape }, theme.motion, { .enabled = item.enabled, .interaction_source = rstd::move(interaction), .indication = options.indication, .right_to_left = options.right_to_left }, source, true, Some(item.selected ? selected_z_index : Scalar(0)));
        auto description = semantics({ .role = Some(role),
                                       .label = Some(String::make(item.label)),
                                       .checked = Some(bool(item.selected)) });
        children.push(rstd::move(button).modifier(compose::Modifier {}.then(rstd::move(description))).key(item.key));
    }
    auto row = element(SegmentedElement { SegmentedLayout { overlap, options.right_to_left, options.equal_widths } },
                       rstd::move(children),
                       source)
                   .style(NodeStyleBuilder {}.hit_self(false).build());
    if (count == usize())
        return rstd::move(row);
    SemanticsProperties collection;
    collection.collection = Some(SemanticsCollection { Some(Index(1)), Some(Index(count.to_primitive())), true });
    return with_semantics(rstd::move(row), rstd::move(collection));
}
} // namespace

auto single_choice_segmented_button_row(Vec<SegmentedButtonItem> items, Action<void(compose::Key)> on_selected,
                                        SegmentedButtonOptions options, source_location source) -> Element {
    return segmented_row(items.as_slice(), Action<void(compose::Key, bool)> { [on_selected](compose::Key key, bool) {
                             on_selected(rstd::move(key));
                         } },
                         options,
                         SemanticsRole::RadioButton,
                         source);
}

auto multi_choice_segmented_button_row(Vec<SegmentedButtonItem> items,
                                       Action<void(compose::Key, bool)> on_selection_change,
                                       SegmentedButtonOptions options, source_location source) -> Element {
    return segmented_row(items.as_slice(), rstd::move(on_selection_change), options, SemanticsRole::Checkbox, source);
}
} // namespace vui::material3
