module vui.material3;
import :components.buttons.icon_button;
import :components.buttons.button_surface;
import :styles.surface_context;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::swap;

namespace vui::material3 {
using namespace tokens;
namespace {
struct SizeTokens {
    Scalar height, icon, outline, leading[3], trailing[3];
    ShapeRole normal[2], pressed, checked[2];
};

constexpr SizeTokens sizes[] {
    [] {
        using namespace IconButtonXSmallTokens;
        return SizeTokens { ContainerHeight,
                            IconSize,
                            OutlinedOutlineWidth,
                            { NarrowLeadingSpace, DefaultLeadingSpace, WideLeadingSpace },
                            { NarrowTrailingSpace, DefaultTrailingSpace, WideTrailingSpace },
                            { ContainerShapeRound, ContainerShapeSquare },
                            PressedContainerShape,
                            { SelectedContainerShapeRound, SelectedContainerShapeSquare } };
    }(),
    [] {
        using namespace IconButtonSmallTokens;
        return SizeTokens { ContainerHeight,
                            IconSize,
                            OutlinedOutlineWidth,
                            { NarrowLeadingSpace, DefaultLeadingSpace, WideLeadingSpace },
                            { NarrowTrailingSpace, DefaultTrailingSpace, WideTrailingSpace },
                            { ContainerShapeRound, ContainerShapeSquare },
                            PressedContainerShape,
                            { SelectedContainerShapeRound, SelectedContainerShapeSquare } };
    }(),
    [] {
        using namespace IconButtonMediumTokens;
        return SizeTokens { ContainerHeight,
                            IconSize,
                            OutlinedOutlineWidth,
                            { NarrowLeadingSpace, DefaultLeadingSpace, WideLeadingSpace },
                            { NarrowTrailingSpace, DefaultTrailingSpace, WideTrailingSpace },
                            { ContainerShapeRound, ContainerShapeSquare },
                            PressedContainerShape,
                            { SelectedContainerShapeRound, SelectedContainerShapeSquare } };
    }(),
    [] {
        using namespace IconButtonLargeTokens;
        return SizeTokens { ContainerHeight,
                            IconSize,
                            OutlinedOutlineWidth,
                            { NarrowLeadingSpace, DefaultLeadingSpace, WideLeadingSpace },
                            { NarrowTrailingSpace, DefaultTrailingSpace, WideTrailingSpace },
                            { ContainerShapeRound, ContainerShapeSquare },
                            PressedContainerShape,
                            { SelectedContainerShapeRound, SelectedContainerShapeSquare } };
    }(),
    [] {
        using namespace IconButtonXLargeTokens;
        return SizeTokens { ContainerHeight,
                            IconSize,
                            OutlinedOutlineWidth,
                            { NarrowLeadingSpace, DefaultLeadingSpace, WideLeadingSpace },
                            { NarrowTrailingSpace, DefaultTrailingSpace, WideTrailingSpace },
                            { ContainerShapeRound, ContainerShapeSquare },
                            PressedContainerShape,
                            { SelectedContainerShapeRound, SelectedContainerShapeSquare } };
    }(),
};

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0)
        return { 0, 0, 0, alpha };
    return { color.r / color.a * alpha, color.g / color.a * alpha, color.b / color.a * alpha, alpha };
}

auto icon_style(const Theme &theme, IconButtonVariant variant, const IconButtonMetrics &metrics, Option<bool> checked,
                CompositionContext *context = nullptr) -> ButtonStyle {
    const auto &colors = theme.colors;
    const auto selected = checked == Some(true);
    auto style = button_style(theme, ButtonVariant::Text);
    style.container_height = metrics.container.height;
    style.minimum_width = metrics.container.width;
    style.content_padding = metrics.content_padding;
    style.outline_width = metrics.outline_width;
    switch (variant) {
    case IconButtonVariant::Standard: {
        namespace T = StandardIconButtonTokens;
        if (checked) {
            style.content = colors.get(selected ? T::SelectedColor : T::UnselectedColor);
            style.disabled_content = with_alpha(colors.get(T::DisabledColor), T::DisabledOpacity);
        } else {
            style.content = context ? detail::inherited_content_color(*context, colors) : colors.on_surface;
            style.disabled_content = with_alpha(style.content, T::DisabledOpacity);
        }
        break;
    }
    case IconButtonVariant::Filled: {
        namespace T = FilledIconButtonTokens;
        style.container = colors.get(selected  ? T::SelectedContainerColor
                                     : checked ? T::UnselectedContainerColor
                                               : T::ContainerColor);
        style.content = colors.get(selected ? T::SelectedColor : checked ? T::UnselectedColor
                                                                         : T::Color);
        style.disabled_container = with_alpha(colors.get(T::DisabledContainerColor), T::DisabledContainerOpacity);
        style.disabled_content = with_alpha(colors.get(T::DisabledColor), T::DisabledOpacity);
        break;
    }
    case IconButtonVariant::FilledTonal: {
        namespace T = FilledTonalIconButtonTokens;
        style.container = colors.get(selected  ? T::SelectedContainerColor
                                     : checked ? T::UnselectedContainerColor
                                               : T::ContainerColor);
        style.content = colors.get(selected ? T::SelectedColor : checked ? T::UnselectedColor
                                                                         : T::Color);
        style.disabled_container = with_alpha(colors.get(T::DisabledContainerColor), T::DisabledContainerOpacity);
        style.disabled_content = with_alpha(colors.get(T::DisabledColor), T::DisabledOpacity);
        break;
    }
    case IconButtonVariant::Outlined: {
        namespace T = OutlinedIconButtonTokens;
        style.content = colors.get(selected ? T::SelectedColor : checked ? T::UnselectedColor
                                                                         : T::Color);
        style.disabled_content = with_alpha(colors.get(T::DisabledColor), T::DisabledOpacity);
        if (selected) {
            style.container = colors.get(T::SelectedContainerColor);
        } else {
            style.outline = colors.get(checked ? T::UnselectedOutlineColor : T::OutlineColor);
            style.disabled_outline = Some(with_alpha(
                colors.get(checked ? T::UnselectedDisabledOutlineColor : T::DisabledOutlineColor),
                T::DisabledOpacity));
        }
        break;
    }
    }
    return style;
}

template <class Args, class Click>
auto make_icon_button(Args &options, Click clicked, Option<bool> checked, const Theme &active,
                      CompositionContext &context) -> Element {
    const auto source = context.source();
    require(!options.label.as_str().is_empty(), "icon button needs a label"_str, source);
    if (unsigned(options.variant) > unsigned(IconButtonVariant::Outlined) ||
        unsigned(options.size) > unsigned(ButtonSize::ExtraLarge) ||
        unsigned(options.width) > unsigned(IconButtonWidth::Wide) ||
        unsigned(options.shape) > unsigned(IconButtonShape::Square))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const bool selected = checked == Some(true);
    const auto &override_style = selected && options.checked_style ? options.checked_style : options.style;
    const auto metrics = icon_button_metrics(active, options.size, options.width, options.shape);
    auto style = override_style ? *override_style : icon_style(active, options.variant, metrics, checked, &context);
    const auto &normal = metrics.shapes.normal;
    const auto shapes = options.shapes ? *options.shapes : IconButtonShapes { normal, normal, normal };
    const auto target = selected ? shapes.checked : shapes.normal;
    if (options.right_to_left)
        swap(style.content_padding.left, style.content_padding.right);

    const auto color = options.enabled ? style.content : style.disabled_content;
    const ButtonContentScope scope { color, button_metrics(active, options.size).typography.format(), metrics.icon_size, 0 };
    auto content = options.content.compose(compose::Key { "icon"_str }, scope);
    auto icon = compose::Stack { provide({ detail::content_color_binding(color) }, rstd::move(content)) }
                    .style(NodeStyleBuilder {}
                               .width(metrics.icon_size)
                               .height(metrics.icon_size)
                               .horizontal(Alignment::Center)
                               .vertical(Alignment::Center)
                               .hit_self(false)
                               .build());
    auto element = button_surface(rstd::move(icon), rstd::move(clicked), { .style = style, .shapes = { target, shapes.pressed }, .motion = active.motion }, { .enabled = options.enabled, .interaction_source = rstd::move(options.interaction_source), .indication = options.indication, .right_to_left = options.right_to_left }, source);
    if (options.reference)
        element = rstd::move(element).reference(*options.reference);
    if (options.focus_requester)
        element = compose::focus_requester(rstd::move(element), *options.focus_requester);
    return rstd::move(element).modifier(compose::Modifier {}.then(semantics({
                                            .role = checked ? Some(SemanticsRole::Checkbox) : None<SemanticsRole>(),
                                            .label = Some(rstd::move(options.label)),
                                            .checked = rstd::move(checked),
                                        })))
        .modifier(options.modifier);
}

} // namespace

auto icon_button_metrics(const Theme &theme, ButtonSize size, IconButtonWidth width, IconButtonShape shape)
    -> IconButtonMetrics {
    const auto index =
        unsigned(size) <= unsigned(ButtonSize::ExtraLarge) ? unsigned(size) : unsigned(ButtonSize::Small);
    const auto width_index =
        unsigned(width) <= unsigned(IconButtonWidth::Wide) ? unsigned(width) : unsigned(IconButtonWidth::Uniform);
    const auto shape_index = shape == IconButtonShape::Square ? 1 : 0;
    const auto &token = sizes[index];
    const auto leading = token.leading[width_index];
    const auto trailing = token.trailing[width_index];
    const auto vertical = (token.height - token.icon) / 2;
    return { { leading + token.icon + trailing, token.height },
             token.icon,
             token.outline,
             { leading, vertical, trailing, vertical },
             { theme.shapes.get(token.normal[shape_index]), theme.shapes.get(token.pressed), theme.shapes.get(token.checked[shape_index]) } };
}

auto icon_button_style(const Theme &theme, IconButtonVariant variant, ButtonSize size, IconButtonWidth width)
    -> ButtonStyle {
    return icon_style(theme, variant, icon_button_metrics(theme, size, width), None());
}

auto icon_toggle_button_style(const Theme &theme, IconButtonVariant variant, bool checked, ButtonSize size,
                              IconButtonWidth width) -> ButtonStyle {
    return icon_style(theme, variant, icon_button_metrics(theme, size, width), Some(checked));
}

auto icon_button(IconButtonArgs args) -> Element {
    if (args.tooltip)
        args.modifier = args.modifier.then(button_tooltip(args.label, *args.tooltip, args.right_to_left));
    return make_icon_button(args, rstd::move(args.on_click), None(), current_theme(), *compose::compiler::context());
}

auto icon_toggle_button(IconToggleButtonArgs args) -> Element {
    if (args.tooltip)
        args.modifier = args.modifier.then(button_tooltip(args.label, *args.tooltip, args.right_to_left));
    auto clicked = ClickAction { [checked = args.checked, on_change = rstd::move(args.on_change)] {
        on_change(!checked);
    } };
    return make_icon_button(args, rstd::move(clicked), Some(bool(args.checked)), current_theme(), *compose::compiler::context());
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::icon_button>;
