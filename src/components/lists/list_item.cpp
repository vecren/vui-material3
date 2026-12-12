module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.lists.list_item;
import :components.lists.list_item_layout;
import :components.basics.divider;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
auto ListItemScope::headline() const -> ref<str> { return headline_ ? headline_->as_str() : ""_str; }

auto ListItemScope::text(ref<str> label, source_location source) const -> Element {
    return compose::text(label, source).color(color).format(text_style.view());
}

namespace {
using namespace tokens::ListTokens;

struct ListItemSurface {
    using Node = ListItemSurface;
    ShapeSpec shape;
    Color color;
    bool right_to_left;

    friend auto operator==(const ListItemSurface &, const ListItemSurface &) -> bool = default;

    auto eq(const ListItemSurface &other) const noexcept -> bool { return *this == other; }
    auto ne(const ListItemSurface &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({ 0, 0, size.width, size.height }, right_to_left);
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

auto slot(const OptionalListItemSlot &custom, ref<str> default_text, ref<str> identity, const ListItemScope &style,
          source_location source) -> Option<Element> {
    if (custom)
        return Some(custom->compose(compose::Key { identity }, style, source));
    if (default_text.is_empty())
        return None();
    return Some(style.text(default_text, source));
}

template <class Args>
auto make_list_item(Args &args, Option<ClickAction> clicked, SemanticsRole role, Option<bool> checked,
                    const Theme &theme, source_location source) -> Element {
    require(!args.padding || args.padding->valid(), "list item padding is invalid"_str, source);
    require(unsigned(args.segment) <= unsigned(ListItemSegment::Last), "list item segment is invalid"_str, source);
    require(unsigned(args.vertical_alignment) <= unsigned(ListItemAlignment::Bottom),
            "list item alignment is invalid"_str,
            source);
    require(unsigned(args.variant) <= unsigned(ListItemVariant::Baseline), "list item variant is invalid"_str, source);
    const auto colors = args.colors.unwrap_or(list_item_colors(theme, args.segment != ListItemSegment::None));
    const auto shapes = args.shapes.unwrap_or(list_item_shapes(theme, args.segment, args.variant));
    const bool expressive = args.variant == ListItemVariant::Expressive;
    const bool selected = checked.unwrap_or(false);
    const auto &palette = args.enabled                        ? (selected ? colors.selected : colors.normal)
                          : selected && colors.selected_disabled ? *colors.selected_disabled
                                                                 : colors.disabled;
    const auto rtl = args.right_to_left;
    const auto leading_size = expressive ? ItemLeadingIconExpressiveSize : ItemLeadingIconSize;
    const auto trailing_size = expressive ? ItemTrailingIconExpressiveSize : ItemTrailingIconSize;
    const auto trailing_color = args.trailing ? palette.trailing : palette.trailing_text;
    rstd::rc::Rc<const String> title;
    if (!args.headline.is_empty() && (args.content || args.overline_content || args.supporting_content ||
                                      args.leading || args.trailing || args.footer))
        title = rstd::rc::make_rc<String>(args.headline.clone()).to_const();
    const auto scope = [&](Color color, TypographyRole typography, Index maximum_lines, Scalar icon_size) {
        auto format = theme.typography.get(typography).format();
        if (rtl)
            format.direction = TextDirection::RightToLeft;
        format.max_lines = maximum_lines;
        format.overflow = TextOverflow::Ellipsis;
        return ListItemScope { color, format, icon_size, title };
    };
    auto headline = slot(args.content, args.headline.as_str(), "headline"_str,
                         scope(palette.headline, ItemLabelTextFont, 1, 0), source);
    auto overline = slot(args.overline_content, args.overline.as_str(), "overline"_str,
                         scope(palette.overline, ItemOverlineFont, 1, 0), source);
    auto supporting = slot(args.supporting_content, args.supporting.as_str(), "supporting"_str,
                           scope(palette.supporting, ItemSupportingTextFont, 2, 0), source);
    auto leading = slot(args.leading, ""_str, "leading"_str,
                        scope(palette.leading, ItemLabelTextFont, 1, leading_size), source);
    auto trailing = slot(args.trailing, args.trailing_text.as_str(), "trailing"_str,
                         scope(trailing_color, ItemTrailingSupportingTextFont, 1, trailing_size), source);
    Option<Element> footer;
    if (args.footer)
        footer = Some(args.footer->compose(compose::Key { "footer"_str },
                                           scope(palette.supporting, ItemSupportingTextFont, 0, 0),
                                           source));
    const auto supporting_multiline_height =
        args.supporting_content ? Scalar(30) : Scalar(1.5) * theme.typography.get(ItemSupportingTextFont).line_height;
    auto content = list_item_layout(
        headline.unwrap_or(Element {}), rstd::move(overline), rstd::move(supporting),
        rstd::move(leading), rstd::move(trailing), rstd::move(footer),
        { .padding = args.padding,
          .vertical_alignment = args.vertical_alignment,
          .right_to_left = rtl,
          .variant = args.variant,
          .trailing_fill_height = args.trailing_fill_height && bool(args.trailing) },
        supporting_multiline_height, source);
    const auto shape = selected ? shapes.selected : shapes.normal;
    const auto description = compose::Modifier {}.then(semantics({ .role = Some(role),
                                                                   .label = Some(rstd::move(args.headline)),
                                                                   .value = Some(rstd::move(args.state_description)),
                                                                   .merge_descendants = true,
                                                                   .checked = checked }));
    if (!clicked) {
        auto passive =
            rstd::move(content)
                .style(
                    NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).enabled(args.enabled).build())
                .behavior(ListItemSurface { shape, palette.container, rtl });
        return rstd::move(passive).modifier(description);
    }

    const auto ring = theme.colors.get(FocusIndicatorColor);
    const ButtonStyle style { .container = palette.container,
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
                              .minimum_interactive_size = 48 };
    auto interactive = button_surface(
        rstd::move(content),
        clicked.unwrap(),
        style,
        { shape, shapes.pressed, selected ? None<ShapeSpec>() : Some(ShapeSpec(shapes.hovered)), selected ? None<ShapeSpec>() : shapes.focused },
        theme.motion,
        { .enabled = args.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing }, .right_to_left = rtl },
        source,
        true,
        {},
        {},
        Alignment::Stretch);
    return rstd::move(interactive).modifier(description);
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
        .normal = { container, colors.get(ItemLabelTextColor), colors.get(ItemOverlineColor), colors.get(ItemSupportingTextColor), colors.get(ItemLeadingIconColor), colors.get(ItemTrailingIconColor), colors.get(ItemTrailingSupportingTextColor) },
        .selected = { colors.get(ItemSelectedContainerColor), colors.get(ItemSelectedLabelTextColor), colors.get(ItemSelectedOverlineColor), colors.get(ItemSelectedSupportingTextColor), colors.get(ItemSelectedLeadingIconColor), colors.get(ItemSelectedTrailingIconColor), colors.get(ItemSelectedTrailingSupportingTextColor) },
        .disabled = { container,
                      colors.get(ItemDisabledLabelTextColor).opacity(ItemDisabledLabelTextOpacity),
                      colors.get(ItemDisabledOverlineColor).opacity(ItemDisabledOverlineOpacity),
                      colors.get(ItemDisabledSupportingTextColor).opacity(ItemDisabledSupportingTextOpacity),
                      colors.get(ItemDisabledLeadingIconColor).opacity(ItemDisabledLeadingIconOpacity),
                      colors.get(ItemDisabledTrailingIconColor).opacity(ItemDisabledTrailingIconOpacity),
                      colors.get(ItemDisabledSupportingTextColor).opacity(ItemDisabledSupportingTextOpacity) },
        .selected_disabled = Some(ListItemPalette {
            colors.get(ItemSelectedDisabledContainerColor).opacity(ItemSelectedDisabledContainerOpacity),
            colors.get(ItemSelectedDisabledLabelTextColor).opacity(ItemSelectedDisabledLabelTextOpacity),
            colors.get(ItemSelectedDisabledOverlineColor).opacity(ItemSelectedDisabledOverlineOpacity),
            colors.get(ItemSelectedDisabledSupportingTextColor).opacity(ItemSelectedDisabledSupportingTextOpacity),
            colors.get(ItemSelectedDisabledLeadingIconColor).opacity(ItemSelectedDisabledLeadingIconOpacity),
            colors.get(ItemSelectedDisabledTrailingIconColor).opacity(ItemSelectedDisabledTrailingIconOpacity),
            colors.get(ItemSelectedDisabledTrailingSupportingTextColor).opacity(ItemSelectedDisabledTrailingSupportingTextOpacity),
        }),
    };
}

auto list_item_shapes(const Theme &theme, ListItemSegment segment, ListItemVariant variant) -> ListItemShapes {
    if (variant == ListItemVariant::Baseline) {
        const auto square = theme.shapes.get(ItemContainerShape);
        return { square, square, square, square, None() };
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
    return { resting, theme.shapes.get(ItemSelectedContainerExpressiveShape), theme.shapes.get(ItemPressedContainerExpressiveShape), theme.shapes.get(ItemHoveredContainerExpressiveShape), Some(theme.shapes.get(ItemFocusedContainerExpressiveShape)) };
}

auto list_item_divider(ListItemDividerOptions options) -> Element {
    const auto leading = options.inset ? DividerLeadingSpace : 0;
    const auto trailing =
        options.inset ? (options.variant == ListItemVariant::Baseline ? 24 : DividerTrailingSpace) : 0;
    return horizontal_divider({ .color = options.color,
                                .start_inset = leading,
                                .end_inset = trailing,
                                .right_to_left = options.right_to_left });
}

auto list_item(ListItemArgs args) -> Element {
    const auto role = args.on_click ? SemanticsRole::Button : SemanticsRole::Generic;
    return make_list_item(args, rstd::move(args.on_click).into_option(), role, None(), current_theme(),
                          compose::compiler::context()->source());
}

auto selectable_list_item(SelectableListItemArgs args) -> Element {
    return make_list_item(args, Some(rstd::move(args.on_click)), SemanticsRole::RadioButton, Some(bool(args.selected)),
                          current_theme(), compose::compiler::context()->source());
}

auto toggleable_list_item(ToggleableListItemArgs args) -> Element {
    auto clicked = ClickAction { [changed = rstd::move(args.on_change), checked = args.checked] {
        changed(!checked);
    } };
    return make_list_item(args, Some(rstd::move(clicked)), SemanticsRole::Checkbox, Some(bool(args.checked)),
                          current_theme(), compose::compiler::context()->source());
}
}
