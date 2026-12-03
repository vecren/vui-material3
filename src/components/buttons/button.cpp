module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.button;
import :components.buttons.button_surface;
import :styles.theme;
import vui.material3.tokens.button;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::swap;

namespace vui::material3 {
using namespace tokens;
namespace {
struct SizeTokens {
    Scalar height, leading, trailing, vertical, icon, spacing, outline;
    ShapeRole normal, square, pressed;
    TypographyRole typography;
};
constexpr SizeTokens sizes[]{
    [] {
        using namespace ButtonXSmallTokens;
        return SizeTokens{ContainerHeight,
                          LeadingSpace,
                          TrailingSpace,
                          6,
                          IconSize,
                          IconLabelSpace,
                          OutlinedOutlineWidth,
                          ContainerShapeRound,
                          ContainerShapeSquare,
                          PressedContainerShape,
                          LabelText};
    }(),
    [] {
        using namespace ButtonSmallTokens;
        return SizeTokens{ContainerHeight,
                          LeadingSpace,
                          TrailingSpace,
                          10,
                          IconSize,
                          IconLabelSpace,
                          OutlinedOutlineWidth,
                          ContainerShapeRound,
                          ContainerShapeSquare,
                          PressedContainerShape,
                          LabelText};
    }(),
    [] {
        using namespace ButtonMediumTokens;
        return SizeTokens{ContainerHeight,
                          LeadingSpace,
                          TrailingSpace,
                          16,
                          IconSize,
                          IconLabelSpace,
                          OutlinedOutlineWidth,
                          ContainerShapeRound,
                          ContainerShapeSquare,
                          PressedContainerShape,
                          LabelText};
    }(),
    [] {
        using namespace ButtonLargeTokens;
        return SizeTokens{ContainerHeight,
                          LeadingSpace,
                          TrailingSpace,
                          32,
                          IconSize,
                          IconLabelSpace,
                          OutlinedOutlineWidth,
                          ContainerShapeRound,
                          ContainerShapeSquare,
                          PressedContainerShape,
                          LabelText};
    }(),
    [] {
        using namespace ButtonXLargeTokens;
        return SizeTokens{ContainerHeight,
                          LeadingSpace,
                          TrailingSpace,
                          48,
                          IconSize,
                          IconLabelSpace,
                          OutlinedOutlineWidth,
                          ContainerShapeRound,
                          ContainerShapeSquare,
                          PressedContainerShape,
                          LabelText};
    }(),
};

constexpr Color transparent{0, 0, 0, 0};

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0)
        return {0, 0, 0, alpha};
    return {color.r / color.a * alpha, color.g / color.a * alpha, color.b / color.a * alpha, alpha};
}

auto default_button_theme() -> const Theme & {
    static const auto theme = light_theme();
    return theme;
}

struct ResolvedButton {
    ButtonStyle style;
    ButtonShapes shapes;
    ButtonContentScope content;
    MotionScheme motion;
};

auto resolve(const ButtonOptions &options, bool leading = false, bool trailing = false)
    -> ComposeResult<ResolvedButton> {
    const auto size = options.size ? *options.size : ButtonSize::Small;
    if (unsigned(size) > unsigned(ButtonSize::ExtraLarge))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto theme = current_theme();
    const auto has_theme = theme.is_ok();
    if (!has_theme) {
        auto error = theme.unwrap_err();
        if (!options.style || error.stage != ComposeStage::Evaluation)
            return Err(rstd::move(error));
    }
    const auto &active_theme = has_theme ? *theme : default_button_theme();
    const auto metrics = button_metrics(active_theme, size, leading, trailing, options.precision_pointer);
    ButtonStyle style;
    const bool default_style = options.style.is_none();
    if (default_style) {
        style = button_style(active_theme, options.variant);
        style.container_height = metrics.height;
        if (options.size || options.shapes) {
            style.content_padding = metrics.padding;
            style.outline_width = metrics.outline_width;
        } else if (options.variant == ButtonVariant::Text) {
            if (leading)
                style.content_padding.right = MeasurementTokens::Space200;
            if (trailing)
                style.content_padding.left = MeasurementTokens::Space200;
        } else {
            if (leading)
                style.content_padding.left = MeasurementTokens::Space200;
            if (trailing)
                style.content_padding.right = MeasurementTokens::Space200;
        }
    } else {
        style = *options.style;
    }
    if (options.right_to_left)
        swap(style.content_padding.left, style.content_padding.right);

    const auto normal = default_style && style.radius == ButtonStyle{}.radius ? metrics.shapes.normal
                                                                              : ButtonShape::rounded(style.radius);
    auto shapes = options.shapes ? *options.shapes : ButtonShapes{normal, normal};
    auto text_style = options.label_format ? options.label_format->view() : metrics.typography.format();
    if (options.right_to_left)
        text_style.direction = TextDirection::RightToLeft;
    const auto color = options.enabled ? style.content : style.disabled_content;
    const auto icon_size = options.size || options.shapes ? metrics.icon_size : BaselineButtonTokens::IconSize;
    return Ok(ResolvedButton{style, shapes, {color, text_style, icon_size, metrics.icon_spacing}, active_theme.motion});
}

auto button_label(ref<str> label, const ButtonContentScope &scope) -> Element {
    return text(label)
        .format(scope.text_style.view())
        .color(scope.color)
        .style(NodeStyleBuilder{}
                   .horizontal(Alignment::Center)
                   .vertical(Alignment::Center)
                   .hit_test_visible(false)
                   .build());
}

auto icon(const ButtonSlot &slot, const ButtonContentScope &scope) -> Element {
    return compose::Stack{slot.compose(compose::Key{"icon"_str}, scope)}.style(NodeStyleBuilder{}
                                                                                   .width(scope.icon_size)
                                                                                   .height(scope.icon_size)
                                                                                   .vertical(Alignment::Center)
                                                                                   .hit_self(false)
                                                                                   .build());
}
} // namespace

auto button_metrics(const Theme &theme, ButtonSize size, bool leading_icon, bool trailing_icon, bool precision_pointer)
    -> ButtonMetrics {
    const auto index = unsigned(size);
    auto token = sizes[index < unsigned(ButtonSize::ExtraLarge) + 1 ? index : unsigned(ButtonSize::Small)];
    auto leading = token.leading, trailing = token.trailing;
    if (size == ButtonSize::Small && precision_pointer) {
        token.height = 36;
        token.vertical = 8;
        if (leading_icon)
            leading = MeasurementTokens::Space150;
        if (trailing_icon)
            trailing = MeasurementTokens::Space150;
    }
    return {token.height,
            token.icon,
            token.spacing,
            token.outline,
            {leading, token.vertical, trailing, token.vertical},
            theme.typography.get(token.typography),
            theme.shapes.get(token.square),
            {theme.shapes.get(token.normal), theme.shapes.get(token.pressed)}};
}

auto button_metrics(ButtonSize size, bool leading_icon, bool trailing_icon, bool precision_pointer) -> ButtonMetrics {
    return button_metrics(default_button_theme(), size, leading_icon, trailing_icon, precision_pointer);
}

auto button_metrics_for(const Theme &theme, Scalar height, bool leading_icon, bool trailing_icon,
                        bool precision_pointer) -> ButtonMetrics {
    auto size = ButtonSize::ExtraSmall;
    for (unsigned i = 1; i < 5; ++i) {
        const auto candidate = ButtonSize(i);
        if (height < button_metrics(theme, candidate, false, false, precision_pointer).height)
            break;
        size = candidate;
    }
    return button_metrics(theme, size, leading_icon, trailing_icon, precision_pointer);
}

auto button_metrics_for(Scalar height, bool leading_icon, bool trailing_icon, bool precision_pointer) -> ButtonMetrics {
    return button_metrics_for(default_button_theme(), height, leading_icon, trailing_icon, precision_pointer);
}

auto button_shapes_for(const Theme &theme, Scalar height, bool precision_pointer) -> ButtonShapes {
    for (unsigned i = 0; i < 4; ++i) {
        auto current = button_metrics(theme, ButtonSize(i), false, false, precision_pointer);
        auto next = button_metrics(theme, ButtonSize(i + 1), false, false, precision_pointer);
        if (height <= (current.height + next.height) / 2)
            return current.shapes;
    }
    return button_metrics(theme, ButtonSize::ExtraLarge).shapes;
}

auto button_shapes_for(Scalar height, bool precision_pointer) -> ButtonShapes {
    return button_shapes_for(default_button_theme(), height, precision_pointer);
}

auto outlined_button_border(const Theme &theme, bool enabled, ButtonSize size) -> ButtonBorder {
    using namespace OutlinedButtonTokens;
    const auto color = enabled ? theme.colors.get(OutlineColor)
                               : with_alpha(theme.colors.get(DisabledOutlineColor), DisabledContainerOpacity);
    return {color, button_metrics(theme, size).outline_width};
}

auto button_style(const Theme &theme, ButtonVariant variant) -> ButtonStyle {
    const auto &colors = theme.colors;
    ButtonStyle style{
        .container = transparent,
        .outline = transparent,
        .focus = colors.secondary,
        .disabled_container = transparent,
        .radius = theme.button_radius,
        .content_padding = {BaselineButtonTokens::LeadingSpace, MeasurementTokens::Space100,
                            BaselineButtonTokens::TrailingSpace, MeasurementTokens::Space100},
        .container_height = BaselineButtonTokens::ContainerHeight,
        .focus_inner = Some(Color(colors.on_secondary)),
    };
    auto content = [&](ColorRole normal, ColorRole disabled, float alpha) {
        style.content = colors.get(normal);
        style.disabled_content = with_alpha(colors.get(disabled), alpha);
    };
    auto container = [&](ColorRole normal, ColorRole disabled, float alpha, ButtonElevation elevation) {
        style.container = colors.get(normal);
        style.disabled_container = with_alpha(colors.get(disabled), alpha);
        style.elevation = elevation;
    };
    switch (variant) {
    case ButtonVariant::Filled: {
        using namespace FilledButtonTokens;
        container(ContainerColor, DisabledContainerColor, DisabledContainerOpacity,
                  {ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation,
                   DisabledContainerElevation});
        content(LabelTextColor, DisabledLabelTextColor, DisabledLabelTextOpacity);
        break;
    }
    case ButtonVariant::Outlined: {
        using namespace OutlinedButtonTokens;
        content(LabelTextColor, DisabledLabelTextColor, DisabledLabelTextOpacity);
        style.outline = outlined_button_border(theme).color;
        style.disabled_outline = Some(outlined_button_border(theme, false).color);
        break;
    }
    case ButtonVariant::FilledTonal: {
        using namespace FilledTonalButtonTokens;
        // Preserve the AndroidX FilledTonalButton defaults that override the generated tokens.
        container(
            ContainerColor, DisabledContainerColor, .12f,
            {ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation, 0});
        content(LabelTextColor, ColorRole::OnSurface, DisabledLabelTextOpacity);
        break;
    }
    case ButtonVariant::Text: {
        using namespace TextButtonTokens;
        content(LabelTextColor, DisabledLabelTextColor, DisabledLabelTextOpacity);
        style.content_padding.left = style.content_padding.right = MeasurementTokens::Space150;
        break;
    }
    case ButtonVariant::Elevated: {
        using namespace ElevatedButtonTokens;
        container(ContainerColor, DisabledContainerColor, DisabledContainerOpacity,
                  {ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation,
                   DisabledContainerElevation});
        content(LabelTextColor, DisabledLabelTextColor, DisabledLabelTextOpacity);
        break;
    }
    }
    return style;
}

auto button(Element content, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    const auto resolved = vui::compose::require(resolve(options));
    return button_surface(rstd::move(content), rstd::move(clicked), resolved.style, resolved.shapes, resolved.motion,
                          options, source, false);
}

auto button(ButtonContent content, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    const auto resolved = vui::compose::require(resolve(options));
    auto face = content.compose(compose::Key{"content"_str}, resolved.content.color);
    return button_surface(rstd::move(face), rstd::move(clicked), resolved.style, resolved.shapes, resolved.motion,
                          options, source, false);
}

auto button(String label, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    return button(ButtonSlots{rstd::move(label)}, rstd::move(clicked), rstd::move(options), source);
}

auto button_content(ButtonSlots slots, const ButtonContentScope &scope, bool right_to_left) -> Element {
    auto label = slots.content ? compose::Row{slots.content->compose(compose::Key{"content"_str}, scope)}.style(
                                     NodeStyleBuilder{}.vertical(Alignment::Center).hit_self(false).build())
                               : button_label(slots.label, scope);
    auto &first = right_to_left ? slots.trailing : slots.leading;
    auto &last = right_to_left ? slots.leading : slots.trailing;
    Vec<Element> content;
    if (first)
        content.push(icon(*first, scope).key(compose::Key{right_to_left ? "trailing"_str : "leading"_str}));
    content.push(rstd::move(label).key(compose::Key{"label"_str}));
    if (last)
        content.push(icon(*last, scope).key(compose::Key{right_to_left ? "leading"_str : "trailing"_str}));
    return compose::Row{rstd::move(content)}.style(NodeStyleBuilder{}
                                                       .gap(scope.icon_spacing)
                                                       .vertical(Alignment::Center)
                                                       .horizontal(Alignment::Center)
                                                       .hit_self(false)
                                                       .build());
}

auto button(ButtonSlots slots, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    const auto resolved = vui::compose::require(resolve(options, slots.leading.is_some(), slots.trailing.is_some()));
    auto semantics = Button::default_semantics();
    semantics.label = String::make(slots.label);
    auto result =
        button_surface(button_content(rstd::move(slots), resolved.content, options.right_to_left), rstd::move(clicked),
                       resolved.style, resolved.shapes, resolved.motion, options, source, false);
    return with_semantics(rstd::move(result), rstd::move(semantics));
}
} // namespace vui::material3
