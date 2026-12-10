module vui.material3;
import :components.buttons.icon_button;
import :components.buttons.button_surface;
import :components.options;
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

auto icon_style(const Theme &theme, IconButtonVariant variant, const IconButtonMetrics &metrics, Option<bool> checked)
    -> ButtonStyle {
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
        style.content = colors.get(selected ? T::SelectedColor : checked ? T::UnselectedColor
                                                                         : T::Color);
        style.disabled_content = with_alpha(colors.get(T::DisabledColor), T::DisabledOpacity);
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

template <class A>
auto make_icon_button(ref<str> label, ButtonSlot content, A clicked, IconButtonOptions options, Option<bool> checked,
                      source_location source) -> Element {
    if (unsigned(options.variant) > unsigned(IconButtonVariant::Outlined) ||
        unsigned(options.size) > unsigned(ButtonSize::ExtraLarge) ||
        unsigned(options.width) > unsigned(IconButtonWidth::Wide) ||
        unsigned(options.shape) > unsigned(IconButtonShape::Square))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const bool selected = checked == Some(true);
    const auto &override_style = selected && options.checked_style ? options.checked_style : options.style;
    auto theme = current_theme();
    const auto has_theme = theme.is_ok();
    if (!has_theme) {
        auto error = theme.unwrap_err();
        if (!override_style || error.stage != ComposeStage::Evaluation)
            vui::compose::fail(rstd::move(error));
    }
    static const auto default_theme = light_theme();
    const auto &active = has_theme ? *theme : default_theme;
    const auto metrics = icon_button_metrics(active, options.size, options.width, options.shape);
    auto style = override_style ? *override_style : icon_style(active, options.variant, metrics, checked);
    const auto &normal = metrics.shapes.normal;
    const auto shapes = options.shapes ? *options.shapes : IconButtonShapes { normal, normal, normal };
    const auto target = selected ? shapes.checked : shapes.normal;
    if (options.right_to_left)
        swap(style.content_padding.left, style.content_padding.right);

    const auto color = options.enabled ? style.content : style.disabled_content;
    const ButtonContentScope scope { color, button_metrics(active, options.size).typography.format(), metrics.icon_size, 0 };
    auto icon =
        compose::Stack { content.compose(compose::Key { "icon"_str }, scope) }.style(NodeStyleBuilder {}
                                                                                         .width(metrics.icon_size)
                                                                                         .height(metrics.icon_size)
                                                                                         .horizontal(Alignment::Center)
                                                                                         .vertical(Alignment::Center)
                                                                                         .hit_self(false)
                                                                                         .build());
    auto element = button_surface(rstd::move(icon), rstd::move(clicked), { .style = style, .shapes = { target, shapes.pressed }, .motion = active.motion }, { .enabled = options.enabled, .interaction_source = rstd::move(options.interaction_source), .indication = options.indication, .right_to_left = options.right_to_left }, source);
    return rstd::move(element).modifier(compose::Modifier {}.then(semantics({
        .role = checked ? Some(SemanticsRole::Checkbox) : None<SemanticsRole>(),
        .label = Some(String::make(label)),
        .checked = rstd::move(checked),
    })));
}

struct NamedIconButtonTag {};
struct NamedIconToggleButtonTag {};

template <class Tag>
auto named_icon_button(String label, ButtonSlot content, ClickResultAction clicked, Option<bool> checked,
                       rstd::initializer_list<IconButtonArg> arguments, source_location source) -> Element {
    IconButtonOptions options;
    compose::Modifier modifier;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate IconButton option"_str, source);
        switch (tag) {
        case IconButtonArg::Tag::Enabled:
            options.enabled = argument.as_Enabled().value;
            break;
        case IconButtonArg::Tag::Variant:
            options.variant = argument.as_Variant().value;
            break;
        case IconButtonArg::Tag::Size:
            options.size = argument.as_Size().value;
            break;
        case IconButtonArg::Tag::Width:
            options.width = argument.as_Width().value;
            break;
        case IconButtonArg::Tag::Shape:
            options.shape = argument.as_Shape().value;
            break;
        case IconButtonArg::Tag::Shapes:
            options.shapes = Some(IconButtonShapes(argument.as_Shapes().value));
            break;
        case IconButtonArg::Tag::Style:
            options.style = Some(ButtonStyle(argument.as_Style().value));
            break;
        case IconButtonArg::Tag::CheckedStyle:
            options.checked_style = Some(ButtonStyle(argument.as_CheckedStyle().value));
            break;
        case IconButtonArg::Tag::InteractionSource:
            options.interaction_source = Some(ButtonInteractionSource(argument.as_InteractionSource().value));
            break;
        case IconButtonArg::Tag::Indication:
            options.indication = argument.as_Indication().value;
            break;
        case IconButtonArg::Tag::RightToLeft:
            options.right_to_left = argument.as_RightToLeft().value;
            break;
        case IconButtonArg::Tag::Modifier:
            modifier = argument.as_Modifier().value;
            break;
        }
    }
    return component<Tag>(detail::named_call_identity(source), [label = rstd::move(label), content = rstd::move(content), clicked = rstd::move(clicked), checked = rstd::move(checked), options = rstd::move(options), source](CompositionContext &) {
               return make_icon_button(label.as_str(), content, clicked, rstd::as<rstd::clone::Clone>(options).clone(), checked, source);
           },
                          source)
        .modifier(modifier);
}
} // namespace

auto icon_button(IconButtonRequired required, rstd::initializer_list<IconButtonArg> options, source_location source)
    -> Element {
    return named_icon_button<NamedIconButtonTag>(rstd::move(required.label), rstd::move(required.content), rstd::move(required.on_click), None(), options, source);
}

auto icon_toggle_button(IconToggleButtonRequired required, rstd::initializer_list<IconButtonArg> options, source_location source)
    -> Element {
    const auto checked = required.checked;
    auto clicked = ClickResultAction { [checked, on_change = rstd::move(required.on_change)] {
        on_change(!checked);
    } };
    return named_icon_button<NamedIconToggleButtonTag>(rstd::move(required.label), rstd::move(required.content), rstd::move(clicked), Some(bool(checked)), options, source);
}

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

auto icon_button(String label, ButtonSlot content, ClickAction clicked, IconButtonOptions options,
                 source_location source) -> Element {
    return make_icon_button(label, rstd::move(content), rstd::move(clicked), rstd::move(options), None(), source);
}

auto icon_button(String label, ButtonSlot content, ClickResultAction clicked, IconButtonOptions options,
                 source_location source) -> Element {
    return make_icon_button(label, rstd::move(content), rstd::move(clicked), rstd::move(options), None(), source);
}

auto icon_toggle_button(String label, ButtonSlot content, bool checked, Action<void(bool)> on_change,
                        IconButtonOptions options, source_location source) -> Element {
    return make_icon_button(label, rstd::move(content), ClickAction { [checked, on_change = rstd::move(on_change)] {
                                on_change(!checked);
                            } },
                            rstd::move(options),
                            Some(checked),
                            source);
}
} // namespace vui::material3
