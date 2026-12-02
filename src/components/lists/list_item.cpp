module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.lists.list_item;
import :components.lists.list_item_layout;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
using namespace tokens::ListTokens;

auto faded(Color color, float opacity) -> Color { return color.modulate({opacity, opacity, opacity, opacity}); }

struct ListItemSurface {
    using State = ListItemSurface;
    ShapeSpec shape;
    Color color;
    bool right_to_left;

    friend auto operator==(const ListItemSurface &, const ListItemSurface &) -> bool = default;

    auto create() const -> State { return *this; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state != *this) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state = *this;
        }
        return Ok(empty{});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({0, 0, size.width, size.height}, right_to_left);
        auto &canvas = paint.canvas();
        if (color.a > 0)
            canvas.fill(outline, color);
        canvas.save();
        canvas.clip(outline);
        auto drawn = context.draw_content();
        canvas.restore();
        return drawn;
    }
};

struct ListItemDividerSurface {
    using State = ListItemDividerSurface;
    Color color;
    Scalar left, right;

    friend auto operator==(const ListItemDividerSurface &, const ListItemDividerSurface &) -> bool = default;

    auto create() const -> State { return *this; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state != *this) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state = *this;
        }
        return Ok(empty{});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (size.width > left + right)
            paint.canvas().fill(Shape::rectangle({left, 0, size.width - left - right, size.height}), color);
        return Ok(empty{});
    }
};

struct ListItemDividerLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width =
            context.measuring_intrinsics() ? limits.min_width : limits.max_width.unwrap_or(limits.min_width);
        const auto height = rstd::cmp::max(limits.min_height, tokens::DividerTokens::Thickness);
        return Ok(Size{width, rstd::cmp::min(height, limits.max_height.unwrap_or(height))});
    }

    auto arrange(LayoutArrangeContext &, Size) -> Result<empty, UiError> { return Ok(empty{}); }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto scope(const Theme &theme, Color color, TypographyRole typography, Index maximum_lines, Scalar icon_size,
           bool right_to_left) -> ListItemScope {
    auto format = theme.typography.get(typography).format();
    if (right_to_left)
        format.direction = TextDirection::RightToLeft;
    format.max_lines = maximum_lines;
    format.overflow = TextOverflow::Ellipsis;
    return {color, format, icon_size};
}

auto slot(const Option<ListItemSlot> &custom, ref<str> default_text, ref<str> identity, const ListItemScope &style,
          source_location source) -> Option<Element> {
    if (custom)
        return Some(custom->compose(compose::Key{identity}, style, source));
    if (default_text.is_empty())
        return None();
    return Some(text(default_text, source).color(style.color).format(style.text_style.view()));
}

auto make_list_item(ListItemSlots slots, Option<ClickAction> clicked, SemanticsRole role, Option<bool> checked,
                    ListItemOptions options, source_location source) -> Element {
    require(!options.padding || options.padding->valid(), "list item padding is invalid"_str, source);
    require(unsigned(options.segment) <= unsigned(ListItemSegment::Last), "list item segment is invalid"_str, source);
    require(unsigned(options.vertical_alignment) <= unsigned(ListItemAlignment::Bottom),
            "list item alignment is invalid"_str, source);
    require(unsigned(options.variant) <= unsigned(ListItemVariant::Baseline), "list item variant is invalid"_str,
            source);
    const auto theme = require(current_theme(), source);
    const auto colors = options.colors.unwrap_or(list_item_colors(theme, options.segment != ListItemSegment::None));
    const auto shapes = options.shapes.unwrap_or(list_item_shapes(theme, options.segment, options.variant));
    const bool expressive = options.variant == ListItemVariant::Expressive;
    const bool selected = checked.unwrap_or(false);
    const auto &palette = options.enabled                        ? (selected ? colors.selected : colors.normal)
                          : selected && colors.selected_disabled ? *colors.selected_disabled
                                                                 : colors.disabled;
    const auto rtl = options.right_to_left;
    auto headline = slot(slots.headline_content, slots.headline.as_str(), "headline"_str,
                         scope(theme, palette.headline, ItemLabelTextFont, 1, 0, rtl), source);
    auto overline = slot(slots.overline_content, slots.overline.as_str(), "overline"_str,
                         scope(theme, palette.overline, ItemOverlineFont, 1, 0, rtl), source);
    auto supporting = slot(slots.supporting_content, slots.supporting.as_str(), "supporting"_str,
                           scope(theme, palette.supporting, ItemSupportingTextFont, 2, 0, rtl), source);
    auto leading = slot(slots.leading, ""_str, "leading"_str,
                        scope(theme, palette.leading, ItemLabelTextFont, 1,
                              expressive ? ItemLeadingIconExpressiveSize : ItemLeadingIconSize, rtl),
                        source);
    auto trailing =
        slot(slots.trailing, slots.trailing_text.as_str(), "trailing"_str,
             scope(theme, slots.trailing ? palette.trailing : palette.trailing_text, ItemTrailingSupportingTextFont, 1,
                   expressive ? ItemTrailingIconExpressiveSize : ItemTrailingIconSize, rtl),
             source);
    Option<Element> footer;
    if (slots.footer)
        footer = Some(slots.footer->compose(compose::Key{"footer"_str},
                                            scope(theme, palette.supporting, ItemSupportingTextFont, 0, 0, rtl),
                                            source));
    const auto supporting_multiline_height =
        slots.supporting_content ? Scalar(30) : Scalar(1.5) * theme.typography.get(ItemSupportingTextFont).line_height;
    options.trailing_fill_height &= bool(slots.trailing);
    auto content =
        list_item_layout(headline.unwrap_or(Element{}), rstd::move(overline), rstd::move(supporting),
                         rstd::move(leading), rstd::move(trailing), rstd::move(footer), options,
                         supporting_multiline_height, source);
    const auto shape = selected ? shapes.selected : shapes.normal;
    SemanticsProperties semantics = clicked ? Button::default_semantics() : SemanticsProperties{};
    semantics.role = role;
    semantics.label = rstd::move(slots.headline);
    semantics.value = rstd::move(slots.state_description);
    semantics.merge_descendants = true;
    semantics.checked = checked;
    if (!clicked) {
        auto passive =
            rstd::move(content)
                .style(
                    NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).enabled(options.enabled).build())
                .behavior(compose::Key{"list-item-surface"_str}, ListItemSurface{shape, palette.container, rtl});
        return with_semantics(rstd::move(passive), rstd::move(semantics));
    }

    const auto ring = theme.colors.get(FocusIndicatorColor);
    const ButtonStyle style{.container = palette.container,
                            .content = palette.headline,
                            .outline = {},
                            .focus = ring,
                            .disabled_container = palette.container,
                            .disabled_content = palette.headline,
                            .radius = 0,
                            .content_padding = {},
                            .outline_width = 0,
                            .minimum_width = 0,
                            .container_height = 0,
                            .minimum_interactive_size = 48};
    auto interactive = button_surface(
        rstd::move(content), clicked.unwrap(), style,
        {shape, shapes.pressed, selected ? None<ShapeSpec>() : Some(ShapeSpec(shapes.hovered)),
         selected ? None<ShapeSpec>() : shapes.focused},
        theme.motion,
        {.enabled = options.enabled, .indication = {.focus = ButtonFocusIndication::InsetRing}, .right_to_left = rtl},
        source, true, {}, {}, Alignment::Stretch);
    return with_semantics(rstd::move(interactive), rstd::move(semantics));
}
}

auto list_item_segment(Index index, Index count) -> ListItemSegment {
    if (index >= count)
        return ListItemSegment::None;
    if (count == 1)
        return ListItemSegment::Single;
    if (index == 0)
        return ListItemSegment::First;
    return index == count - 1 ? ListItemSegment::Last : ListItemSegment::Middle;
}

auto list_item_segment_gap() -> Scalar { return SegmentedGap; }

auto list_item_colors(const Theme &theme, bool segmented) -> ListItemColors {
    const auto &colors = theme.colors;
    const auto container = colors.get(segmented ? ItemSegmentedContainerColor : ItemContainerColor);
    return {
        .normal = {container, colors.get(ItemLabelTextColor), colors.get(ItemOverlineColor),
                   colors.get(ItemSupportingTextColor), colors.get(ItemLeadingIconColor),
                   colors.get(ItemTrailingIconColor), colors.get(ItemTrailingSupportingTextColor)},
        .selected = {colors.get(ItemSelectedContainerColor), colors.get(ItemSelectedLabelTextColor),
                     colors.get(ItemSelectedOverlineColor), colors.get(ItemSelectedSupportingTextColor),
                     colors.get(ItemSelectedLeadingIconColor), colors.get(ItemSelectedTrailingIconColor),
                     colors.get(ItemSelectedTrailingSupportingTextColor)},
        .disabled = {container, faded(colors.get(ItemDisabledLabelTextColor), ItemDisabledLabelTextOpacity),
                     faded(colors.get(ItemDisabledOverlineColor), ItemDisabledOverlineOpacity),
                     faded(colors.get(ItemDisabledSupportingTextColor), ItemDisabledSupportingTextOpacity),
                     faded(colors.get(ItemDisabledLeadingIconColor), ItemDisabledLeadingIconOpacity),
                     faded(colors.get(ItemDisabledTrailingIconColor), ItemDisabledTrailingIconOpacity),
                     faded(colors.get(ItemDisabledSupportingTextColor), ItemDisabledSupportingTextOpacity)},
        .selected_disabled = Some(ListItemPalette{
            faded(colors.get(ItemSelectedDisabledContainerColor), ItemSelectedDisabledContainerOpacity),
            faded(colors.get(ItemSelectedDisabledLabelTextColor), ItemSelectedDisabledLabelTextOpacity),
            faded(colors.get(ItemSelectedDisabledOverlineColor), ItemSelectedDisabledOverlineOpacity),
            faded(colors.get(ItemSelectedDisabledSupportingTextColor), ItemSelectedDisabledSupportingTextOpacity),
            faded(colors.get(ItemSelectedDisabledLeadingIconColor), ItemSelectedDisabledLeadingIconOpacity),
            faded(colors.get(ItemSelectedDisabledTrailingIconColor), ItemSelectedDisabledTrailingIconOpacity),
            faded(colors.get(ItemSelectedDisabledTrailingSupportingTextColor),
                  ItemSelectedDisabledTrailingSupportingTextOpacity),
        }),
    };
}

auto list_item_shapes(const Theme &theme, ListItemSegment segment, ListItemVariant variant) -> ListItemShapes {
    if (variant == ListItemVariant::Baseline) {
        const auto square = theme.shapes.get(ItemContainerShape);
        return {square, square, square, square, None()};
    }
    auto resting = theme.shapes.get(ItemContainerExpressiveShape);
    const auto outer = theme.shapes.get(ContainerShape);
    if (resting.kind == ShapeKind::RoundedRectangle && outer.kind == ShapeKind::RoundedRectangle &&
        !resting.full_round && !outer.full_round) {
        if (segment == ListItemSegment::Single || segment == ListItemSegment::First) {
            resting.radii.top_left = outer.radii.top_left;
            resting.radii.top_right = outer.radii.top_right;
        }
        if (segment == ListItemSegment::Single || segment == ListItemSegment::Last) {
            resting.radii.bottom_left = outer.radii.bottom_left;
            resting.radii.bottom_right = outer.radii.bottom_right;
        }
    }
    return {resting, theme.shapes.get(ItemSelectedContainerExpressiveShape),
            theme.shapes.get(ItemPressedContainerExpressiveShape),
            theme.shapes.get(ItemHoveredContainerExpressiveShape),
            Some(theme.shapes.get(ItemFocusedContainerExpressiveShape))};
}

auto list_item_divider(ListItemDividerOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto color = options.color.unwrap_or(theme.colors.get(tokens::DividerTokens::Color));
    const auto leading = options.inset ? DividerLeadingSpace : 0;
    const auto trailing =
        options.inset ? (options.variant == ListItemVariant::Baseline ? 24 : DividerTrailingSpace) : 0;
    return element(ListItemDividerLayout{}, {}, source)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_test_visible(false).build())
        .behavior(compose::Key{"list-item-divider"_str},
                  ListItemDividerSurface{color, options.right_to_left ? trailing : leading,
                                         options.right_to_left ? leading : trailing});
}

auto list_item(ListItemSlots slots, ListItemOptions options, source_location source) -> Element {
    return make_list_item(rstd::move(slots), None(), SemanticsRole::Generic, None(), rstd::move(options), source);
}

auto list_item(ListItemSlots slots, ClickAction clicked, ListItemOptions options, source_location source) -> Element {
    return make_list_item(rstd::move(slots), Some(rstd::move(clicked)), SemanticsRole::Button, None(),
                          rstd::move(options), source);
}

auto selectable_list_item(ListItemSlots slots, bool selected, ClickAction clicked, ListItemOptions options,
                          source_location source) -> Element {
    return make_list_item(rstd::move(slots), Some(rstd::move(clicked)), SemanticsRole::RadioButton,
                          Some(bool(selected)), rstd::move(options), source);
}

auto toggleable_list_item(ListItemSlots slots, bool checked, Action<void(bool)> changed, ListItemOptions options,
                          source_location source) -> Element {
    auto clicked = ClickAction{[changed = rstd::move(changed), checked] { changed(!checked); }};
    return make_list_item(rstd::move(slots), Some(rstd::move(clicked)), SemanticsRole::Checkbox, Some(bool(checked)),
                          rstd::move(options), source);
}
}
