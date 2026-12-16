module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.button;
import :components.buttons.button_surface;
import :components.indicators.progress_indicator;
import :components.popups.tooltip_host;
import :styles.theme;
import :styles.text;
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
constexpr SizeTokens sizes[] {
    [] {
        using namespace ButtonXSmallTokens;
        return SizeTokens { ContainerHeight,
                            LeadingSpace,
                            TrailingSpace,
                            6,
                            IconSize,
                            IconLabelSpace,
                            OutlinedOutlineWidth,
                            ContainerShapeRound,
                            ContainerShapeSquare,
                            PressedContainerShape,
                            LabelText };
    }(),
    [] {
        using namespace ButtonSmallTokens;
        return SizeTokens { ContainerHeight,
                            LeadingSpace,
                            TrailingSpace,
                            10,
                            IconSize,
                            IconLabelSpace,
                            OutlinedOutlineWidth,
                            ContainerShapeRound,
                            ContainerShapeSquare,
                            PressedContainerShape,
                            LabelText };
    }(),
    [] {
        using namespace ButtonMediumTokens;
        return SizeTokens { ContainerHeight,
                            LeadingSpace,
                            TrailingSpace,
                            16,
                            IconSize,
                            IconLabelSpace,
                            OutlinedOutlineWidth,
                            ContainerShapeRound,
                            ContainerShapeSquare,
                            PressedContainerShape,
                            LabelText };
    }(),
    [] {
        using namespace ButtonLargeTokens;
        return SizeTokens { ContainerHeight,
                            LeadingSpace,
                            TrailingSpace,
                            32,
                            IconSize,
                            IconLabelSpace,
                            OutlinedOutlineWidth,
                            ContainerShapeRound,
                            ContainerShapeSquare,
                            PressedContainerShape,
                            LabelText };
    }(),
    [] {
        using namespace ButtonXLargeTokens;
        return SizeTokens { ContainerHeight,
                            LeadingSpace,
                            TrailingSpace,
                            48,
                            IconSize,
                            IconLabelSpace,
                            OutlinedOutlineWidth,
                            ContainerShapeRound,
                            ContainerShapeSquare,
                            PressedContainerShape,
                            LabelText };
    }(),
};

constexpr Color transparent { 0, 0, 0, 0 };

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0)
        return { 0, 0, 0, alpha };
    return { color.r / color.a * alpha, color.g / color.a * alpha, color.b / color.a * alpha, alpha };
}

auto default_button_theme() -> const Theme & {
    static const auto theme = light_theme();
    return theme;
}

struct ResolvedButton {
    ButtonSurfaceSpec surface;
    ButtonContentScope content_scope;
};

template <class Args>
auto resolve_button(const Theme &active_theme, const Args &options, bool leading, bool trailing)
    -> ComposeResult<ResolvedButton> {
    const auto size = options.size ? *options.size : ButtonSize::Small;
    if (unsigned(size) > unsigned(ButtonSize::ExtraLarge))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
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

    const auto normal = default_style && style.radius == ButtonStyle {}.radius ? metrics.shapes.normal
                                                                               : ButtonShape::rounded(style.radius);
    auto shapes = options.shapes ? *options.shapes : ButtonShapes { normal, normal };
    auto text_style = options.label_format ? options.label_format->view() : metrics.typography.format();
    if (options.right_to_left)
        text_style.direction = TextDirection::RightToLeft;
    const auto color = options.enabled ? style.content : style.disabled_content;
    const auto icon_size = options.size || options.shapes ? metrics.icon_size : BaselineButtonTokens::IconSize;
    return Ok(ResolvedButton {
        .surface = { .style = style, .shapes = shapes, .motion = active_theme.motion, .animate_configuration = false },
        .content_scope = { .color = color,
                           .text_style = text_style,
                           .icon_size = icon_size,
                           .icon_spacing = metrics.icon_spacing },
    });
}

auto button_label(const ButtonSlots &slots, const ButtonContentScope &scope) -> Element {
    if (slots.content)
        return compose::Row { compose_button_slot(*slots.content, "content"_str, scope) }
            .layout(LayoutStyle { .vertical = Alignment::Center })
            .hit_self(false);

    return scope.text(slots.label);
}

auto button_icon_frame(const ButtonSlot &slot, const ButtonContentScope &scope) -> Element {
    return compose::Stack { compose_button_slot(slot, "icon"_str, scope) }
        .layout(LayoutStyle { .width = Some(Scalar(scope.icon_size)),
                              .height = Some(Scalar(scope.icon_size)),
                              .vertical = Alignment::Center })
        .hit_self(false);
}

struct BusyButtonLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (context.child_count() > usize(1))
            rstd_try(context.measure_child(usize(1), { limits.max_width, limits.max_height }));
        return context.measure_child(usize(0), limits);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.place_child(usize(0), { { 0, 0, size.width, size.height }, size, {} }));
        if (context.child_count() == usize(1))
            return Ok(empty {});
        const auto indicator = rstd_try(context.desired_child(usize(1)));
        const auto width = rstd::cmp::min(indicator.width, size.width);
        const auto height = rstd::cmp::min(indicator.height, size.height);
        return context.arrange_child(usize(1), { (size.width - width) / 2, (size.height - height) / 2, width, height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto busy_indicator_options(Option<Scalar> progress, ButtonSize size, Color color) -> ProgressIndicatorOptions {
    constexpr Scalar extent[] { 12, 12, 18, 18, 26 };
    return { .progress = progress,
             .extent = Some(Scalar(extent[unsigned(size)])),
             .thickness = Some(Scalar(2)),
             .gap = Some(Scalar(0)),
             .color = Some(Color(color)),
             .track_color = Some(Color(transparent)),
             .animate = progress.is_none() };
}

auto busy_indicator(Option<Scalar> progress, ButtonSize size, Color color) -> Element {
    auto indicator = circular_progress_indicator(busy_indicator_options(progress, size, color));
    return with_semantics(rstd::move(indicator), { .exclude_subtree = true });
}
} // namespace

auto ButtonContentScope::text(ref<str> label, source_location source) const -> Element {
    return compose::text(label, source)
        .format(text_style.view())
        .color(color)
        .layout(LayoutStyle { .horizontal = Alignment::Center, .vertical = Alignment::Center })
        .hit_test_visible(false);
}

auto ButtonContentScope::icon(VectorIcon icon, ButtonIconOptions options) const -> Element {
    return compose::require(
        symbol(icon, options.size ? *options.size : icon_size, options.color ? *options.color : color, options.fill),
        [](UiError error) {
            return ComposeError(ComposeStage::Evaluation, Some(error));
        });
}

auto button_icon_slot(VectorIcon icon, ButtonIconOptions options) -> ButtonSlot {
    return ButtonSlot { [icon, options](const ButtonContentScope &scope) {
        return scope.icon(icon, options);
    } };
}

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
    return { token.height,
             token.icon,
             token.spacing,
             token.outline,
             { leading, token.vertical, trailing, token.vertical },
             theme.typography.get(token.typography),
             theme.shapes.get(token.square),
             { theme.shapes.get(token.normal), theme.shapes.get(token.pressed) } };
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
    return { color, button_metrics(theme, size).outline_width };
}

auto button_style(const Theme &theme, ButtonVariant variant) -> ButtonStyle {
    const auto &colors = theme.colors;
    ButtonStyle style {
        .container = transparent,
        .outline = transparent,
        .focus = colors.secondary,
        .disabled_container = transparent,
        .radius = theme.button_radius,
        .content_padding = { BaselineButtonTokens::LeadingSpace, MeasurementTokens::Space100, BaselineButtonTokens::TrailingSpace, MeasurementTokens::Space100 },
        .container_height = BaselineButtonTokens::ContainerHeight,
        .minimum_interactive_size = theme.minimum_interactive_size,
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
        container(ContainerColor, DisabledContainerColor, DisabledContainerOpacity, { ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation, DisabledContainerElevation });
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
            ContainerColor,
            DisabledContainerColor,
            .12f,
            { ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation, 0 });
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
        container(ContainerColor, DisabledContainerColor, DisabledContainerOpacity, { ContainerElevation, PressedContainerElevation, FocusedContainerElevation, HoveredContainerElevation, DisabledContainerElevation });
        content(LabelTextColor, DisabledLabelTextColor, DisabledLabelTextOpacity);
        break;
    }
    }
    return style;
}

auto compose_button_slot(const ButtonSlot &slot, ref<str> key, const ButtonContentScope &scope) -> Element {
    return detail::provide_text_style(slot.compose(compose::Key { key }, scope), scope.text_style, scope.color);
}

auto button_content(ButtonSlots slots, const ButtonContentScope &scope, bool right_to_left) -> Element {
    auto label = button_label(slots, scope);
    Vec<Element> children;
    auto append_icon = [&](const OptionalButtonSlot &slot, ref<str> role) {
        if (slot)
            children.push(button_icon_frame(*slot, scope).key(compose::Key { role }));
    };
    if (right_to_left)
        append_icon(slots.trailing, "trailing"_str);
    else
        append_icon(slots.leading, "leading"_str);
    children.push(rstd::move(label).key(compose::Key { "label"_str }));
    if (right_to_left)
        append_icon(slots.leading, "leading"_str);
    else
        append_icon(slots.trailing, "trailing"_str);
    return compose::Row { rstd::move(children) }
        .layout(LayoutStyle { .gap = scope.icon_spacing, .horizontal = Alignment::Center, .vertical = Alignment::Center })
        .hit_self(false);
}

namespace {
template <class Args>
auto slot_button(Args &args, const Theme &theme, source_location source, const BusyButtonState *busy = nullptr) -> Element {
    require(!args.label.as_str().is_empty(), "button needs a label"_str, source);
    ButtonSlots slots { rstd::move(args.label),
                        rstd::move(args.leading),
                        rstd::move(args.trailing),
                        rstd::move(args.content) };
    const bool showing_progress = busy && busy->busy;
    auto resolved = vui::compose::require(resolve_button(theme, args, slots.leading.is_some(), slots.trailing.is_some()));
    SemanticsPatch description { .label = Some(String::make(slots.label)) };
    auto content = button_content(rstd::move(slots), resolved.content_scope, args.right_to_left);
    if (busy) {
        content = compose::Stack { rstd::move(content) }.style(
            NodeStyleBuilder {}.opacity(showing_progress ? 0 : 1).hit_self(false).hit_test_visible(!showing_progress).build());
        if (showing_progress) {
            if (busy->progress && (!finite(*busy->progress) || *busy->progress < 0 || *busy->progress > 1))
                vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
            description.progress = Some(SemanticsProgress { .value = busy->progress });
        }
    }
    auto surface = button_surface(
        rstd::move(content),
        rstd::move(args.on_click),
        rstd::move(resolved.surface),
        { .enabled = args.enabled,
          .interaction_source = rstd::move(args.interaction_source),
          .indication = args.indication,
          .right_to_left = args.right_to_left },
        source,
        Alignment::Center,
        !showing_progress);
    auto face = rstd::move(surface).modifier(compose::Modifier {}.then(semantics(rstd::move(description))));
    if (!busy)
        return rstd::move(face).modifier(args.modifier);

    auto children = elements({ rstd::move(face).key(compose::Key { "button"_str }) });
    if (showing_progress)
        children.push(busy_indicator(busy->progress, args.size.unwrap_or(ButtonSize::Small), resolved.content_scope.color).key(compose::Key { "progress"_str }));
    return element(BusyButtonLayout {}, rstd::move(children), source).hit_self(false).modifier(args.modifier);
}
} // namespace

auto button_tooltip(const String &label, TooltipOptions options, bool right_to_left) -> compose::Modifier {
    options.right_to_left |= right_to_left;
    return tooltip_trigger([text = label.clone(), rtl = options.right_to_left] {
        return plain_tooltip({ .label = text.clone(), .style = { .right_to_left = rtl } });
    }, options);
}

auto button(ButtonArgs args) -> Element {
    if (args.tooltip)
        args.modifier = args.modifier.then(button_tooltip(args.label, *args.tooltip, args.right_to_left));
    return slot_button(args, current_theme(), compose::compiler::context()->source());
}

auto busy_button(BusyButtonArgs args) -> Element {
    if (args.tooltip)
        args.modifier = args.modifier.then(button_tooltip(args.label, *args.tooltip, args.right_to_left));
    return slot_button(args, current_theme(), compose::compiler::context()->source(), &args.state);
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::button>;
