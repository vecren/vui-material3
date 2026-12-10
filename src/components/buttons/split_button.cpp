module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.split_button;
import :components.buttons.button_surface;
import :components.options;
import :icons.vector_icons;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens;

struct NamedSplitButtonTag {};

struct SplitMetrics {
    Scalar height, spacing, inner_corner, hovered_corner, pressed_corner;
    Scalar leading_start, leading_end, trailing_start, trailing_end, trailing_icon;
};

constexpr SplitMetrics split_metrics[] {
    [] {
        using namespace SplitButtonXSmallTokens;
        return SplitMetrics { ContainerHeight,
                              BetweenSpace,
                              InnerCornerCornerSize,
                              InnerHoveredCornerCornerSize,
                              InnerPressedCornerCornerSize,
                              LeadingButtonLeadingSpace,
                              LeadingButtonTrailingSpace,
                              TrailingButtonLeadingSpace,
                              TrailingButtonTrailingSpace,
                              TrailingIconSize };
    }(),
    [] {
        using namespace SplitButtonSmallTokens;
        return SplitMetrics { ContainerHeight,
                              BetweenSpace,
                              InnerCornerCornerSize,
                              InnerHoveredCornerCornerSize,
                              InnerPressedCornerCornerSize,
                              LeadingButtonLeadingSpace,
                              LeadingButtonTrailingSpace,
                              TrailingButtonLeadingSpace,
                              TrailingButtonTrailingSpace,
                              TrailingIconSize };
    }(),
    [] {
        using namespace SplitButtonMediumTokens;
        return SplitMetrics { ContainerHeight,
                              BetweenSpace,
                              InnerCornerCornerSize,
                              InnerHoveredCornerCornerSize,
                              InnerPressedCornerCornerSize,
                              LeadingButtonLeadingSpace,
                              LeadingButtonTrailingSpace,
                              TrailingButtonLeadingSpace,
                              TrailingButtonTrailingSpace,
                              TrailingIconSize };
    }(),
    [] {
        using namespace SplitButtonLargeTokens;
        return SplitMetrics { ContainerHeight,
                              BetweenSpace,
                              InnerCornerCornerSize,
                              InnerHoveredCornerCornerSize,
                              InnerPressedCornerCornerSize,
                              LeadingButtonLeadingSpace,
                              LeadingButtonTrailingSpace,
                              TrailingButtonLeadingSpace,
                              TrailingButtonTrailingSpace,
                              TrailingIconSize };
    }(),
    [] {
        using namespace SplitButtonXLargeTokens;
        return SplitMetrics { ContainerHeight,
                              BetweenSpace,
                              InnerCornerCornerSize,
                              InnerHoveredCornerCornerSize,
                              InnerPressedCornerCornerSize,
                              LeadingButtonLeadingSpace,
                              LeadingButtonTrailingSpace,
                              TrailingButtonLeadingSpace,
                              TrailingButtonTrailingSpace,
                              TrailingIconSize };
    }(),
};

struct SplitLayout {
    Scalar spacing;
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints child { limits.max_width, limits.max_height };
        const auto trailing = rstd_try(context.measure_child(usize(1), child));
        const auto gap = limits.max_width ? min(spacing, *limits.max_width - trailing.width) : spacing;
        if (limits.max_width)
            child.max_width = Some(max(Scalar(0), *limits.max_width - trailing.width - gap));
        const auto leading = rstd_try(context.measure_child(usize(0), child));
        return Ok(Size { leading.width + gap + trailing.width, max(leading.height, trailing.height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto trailing = rstd_try(context.desired_child(usize(1)));
        const auto trailing_width = min(trailing.width, size.width);
        const auto gap = min(spacing, size.width - trailing_width);
        const auto leading_width = size.width - trailing_width - gap;
        const Rect leading_slot { right_to_left ? trailing_width + gap : 0, 0, leading_width, size.height };
        const Rect trailing_slot { right_to_left ? 0 : leading_width + gap, 0, trailing_width, size.height };
        rstd_try(context.place_child(usize(0), { leading_slot, { leading_slot.width, size.height }, {} }));
        return context.place_child(usize(1), { trailing_slot, { trailing_slot.width, size.height }, {} });
    }
};

struct SplitElement {
    SplitLayout layout;
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

constexpr PathCommand down_chevron[] {
    { PathVerb::Move, { 5, 9 } }, { PathVerb::Line, { 6.5, 7.5 } }, { PathVerb::Line, { 12, 13 } }, { PathVerb::Line, { 17.5, 7.5 } }, { PathVerb::Line, { 19, 9 } }, { PathVerb::Line, { 12, 16 } }, { PathVerb::Close }
};
constexpr PathCommand up_chevron[] { { PathVerb::Move, { 5, 15 } }, { PathVerb::Line, { 6.5, 16.5 } }, { PathVerb::Line, { 12, 11 } }, { PathVerb::Line, { 17.5, 16.5 } }, { PathVerb::Line, { 19, 15 } }, { PathVerb::Line, { 12, 8 } }, { PathVerb::Close } };
constexpr IconPathSegment collapsed_icon[] { { 0, slice<PathCommand>::from_array(down_chevron), {} } };
constexpr IconPathSegment expanded_icon[] { { 0, slice<PathCommand>::from_array(up_chevron), {} } };

auto split_shapes(const SplitMetrics &metrics) -> SplitButtonShapes {
    const auto outer = metrics.height / 2;
    auto shapes = [&](bool leading) {
        auto segment = [&](Scalar inner) {
            const auto start = leading ? outer : inner;
            const auto end = leading ? inner : outer;
            return ButtonShape::rounded({ start, end, end, start }, true);
        };
        return ButtonShapes { segment(metrics.inner_corner), segment(metrics.pressed_corner), Some(segment(metrics.hovered_corner)) };
    };
    return { shapes(true), shapes(false), ButtonShape {} };
}

} // namespace

auto split_button_layout(Element leading, Element trailing, Scalar spacing, bool right_to_left, source_location source)
    -> Element {
    if (!finite(spacing) || spacing < 0)
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    Vec<Element> children;
    children.push(rstd::move(leading));
    children.push(rstd::move(trailing));
    return element(SplitElement { { spacing, right_to_left } }, rstd::move(children), source)
        .style(NodeStyleBuilder {}.min_height(48).hit_self(false).build());
}

auto split_button(SplitButtonSlots slots, ClickAction on_click, bool expanded, Action<void(bool)> on_expanded_change,
                  SplitButtonOptions options, source_location source) -> Element {
    if (unsigned(options.size) > unsigned(ButtonSize::ExtraLarge) ||
        unsigned(options.variant) > unsigned(ButtonVariant::Elevated) || options.variant == ButtonVariant::Text)
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const auto &split = split_metrics[unsigned(options.size)];
    const auto metrics = button_metrics(theme, options.size, bool(slots.leading.leading), bool(slots.leading.trailing));
    const auto defaults = button_style(theme, options.variant);
    auto leading_style = defaults;
    leading_style.container_height = split.height;
    leading_style.content_padding = { split.leading_start, metrics.padding.top, split.leading_end, metrics.padding.bottom };
    leading_style.outline_width = metrics.outline_width;
    leading_style = options.leading_style.unwrap_or(leading_style);

    auto trailing_style = defaults;
    trailing_style.minimum_width = split.trailing_start + split.trailing_icon + split.trailing_end;
    trailing_style.container_height = split.height;
    const auto icon_padding = (split.height - split.trailing_icon) / 2;
    trailing_style.content_padding = { split.trailing_start, icon_padding, split.trailing_end, icon_padding };
    trailing_style.outline_width = metrics.outline_width;
    trailing_style = options.trailing_style.unwrap_or(trailing_style);
    if (expanded)
        trailing_style.container =
            state_layer_color(trailing_style.container, trailing_style.content, StateLayerTokens::PressedOpacity);
    if (options.right_to_left)
        rstd::swap(trailing_style.content_padding.left, trailing_style.content_padding.right);

    const auto shapes = options.shapes.unwrap_or(split_shapes(split));
    auto leading = button(rstd::move(slots.leading), rstd::move(on_click), { .variant = options.variant, .enabled = options.leading_enabled, .style = Some(leading_style), .size = Some(options.size), .shapes = Some(ButtonShapes(shapes.leading)), .interaction_source = rstd::move(options.leading_interaction_source), .indication = options.indication, .right_to_left = options.right_to_left }, source);

    const auto color = options.trailing_enabled ? trailing_style.content : trailing_style.disabled_content;
    auto label_format = metrics.typography.format();
    if (options.right_to_left)
        label_format.direction = TextDirection::RightToLeft;
    const SplitButtonTrailingScope scope { { color, label_format, split.trailing_icon, metrics.icon_spacing }, expanded };
    auto icon = slots.trailing ? slots.trailing->compose(compose::Key { "icon"_str }, scope)
                               : symbol(VectorIcon { expanded ? slice<IconPathSegment>::from_array(expanded_icon)
                                                              : slice<IconPathSegment>::from_array(collapsed_icon) },
                                        scope.content.icon_size,
                                        color)
                                     .unwrap();
    const auto trailing_shapes =
        expanded ? ButtonShapes { shapes.trailing_expanded, shapes.trailing.pressed } : shapes.trailing;
    auto trailing =
        button_surface(rstd::move(icon), ClickAction { [on_expanded_change, expanded] {
                           on_expanded_change(!expanded);
                       } },
                       trailing_style,
                       trailing_shapes,
                       theme.motion,
                       { .enabled = options.trailing_enabled, .interaction_source = rstd::move(options.trailing_interaction_source), .indication = options.indication, .right_to_left = options.right_to_left },
                       source);
    trailing = rstd::move(trailing).modifier(compose::Modifier {}.then(semantics({
        .label = Some(rstd::move(slots.trailing_label)),
        .checked = Some(expanded),
    })));

    return split_button_layout(rstd::move(leading).key(compose::Key { "leading"_str }),
                               rstd::move(trailing).key(compose::Key { "trailing"_str }),
                               split.spacing,
                               options.right_to_left,
                               source);
}

auto split_button(SplitButtonRequired required, rstd::initializer_list<SplitButtonArg> arguments, source_location source)
    -> Element {
    SplitButtonSlots slots { { rstd::move(required.label) }, rstd::move(required.trailing_label) };
    SplitButtonOptions options;
    compose::Modifier modifier;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate SplitButton option"_str, source);
        switch (tag) {
        case SplitButtonArg::Tag::Variant:
            options.variant = argument.as_Variant().value;
            break;
        case SplitButtonArg::Tag::Size:
            options.size = argument.as_Size().value;
            break;
        case SplitButtonArg::Tag::LeadingEnabled:
            options.leading_enabled = argument.as_LeadingEnabled().value;
            break;
        case SplitButtonArg::Tag::TrailingEnabled:
            options.trailing_enabled = argument.as_TrailingEnabled().value;
            break;
        case SplitButtonArg::Tag::LeadingIcon:
            slots.leading.leading = Some(ButtonSlot(argument.as_LeadingIcon().value));
            break;
        case SplitButtonArg::Tag::LeadingEndIcon:
            slots.leading.trailing = Some(ButtonSlot(argument.as_LeadingEndIcon().value));
            break;
        case SplitButtonArg::Tag::LeadingContent:
            slots.leading.content = Some(ButtonSlot(argument.as_LeadingContent().value));
            break;
        case SplitButtonArg::Tag::TrailingContent:
            slots.trailing = Some(SplitButtonTrailingSlot(argument.as_TrailingContent().value));
            break;
        case SplitButtonArg::Tag::LeadingStyle:
            options.leading_style = Some(ButtonStyle(argument.as_LeadingStyle().value));
            break;
        case SplitButtonArg::Tag::TrailingStyle:
            options.trailing_style = Some(ButtonStyle(argument.as_TrailingStyle().value));
            break;
        case SplitButtonArg::Tag::Shapes:
            options.shapes = Some(SplitButtonShapes(argument.as_Shapes().value));
            break;
        case SplitButtonArg::Tag::LeadingInteractionSource:
            options.leading_interaction_source = Some(ButtonInteractionSource(argument.as_LeadingInteractionSource().value));
            break;
        case SplitButtonArg::Tag::TrailingInteractionSource:
            options.trailing_interaction_source = Some(ButtonInteractionSource(argument.as_TrailingInteractionSource().value));
            break;
        case SplitButtonArg::Tag::Indication:
            options.indication = argument.as_Indication().value;
            break;
        case SplitButtonArg::Tag::RightToLeft:
            options.right_to_left = argument.as_RightToLeft().value;
            break;
        case SplitButtonArg::Tag::Modifier:
            modifier = argument.as_Modifier().value;
            break;
        }
    }
    return component<NamedSplitButtonTag>(
               detail::named_call_identity(source),
               [slots = rstd::move(slots), options = rstd::move(options), clicked = rstd::move(required.on_click), expanded = required.expanded, changed = rstd::move(required.on_expanded_change), source](CompositionContext &) {
                   return split_button(rstd::as<rstd::clone::Clone>(slots).clone(), clicked, expanded, changed, rstd::as<rstd::clone::Clone>(options).clone(), source);
               },
               source)
        .modifier(modifier);
}
} // namespace vui::material3
