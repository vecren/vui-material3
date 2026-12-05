module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.buttons.button;
import :components.buttons.button_surface;
import :components.indicators.progress_indicator;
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

auto resolve_button(const ButtonOptions &options, bool leading = false, bool trailing = false)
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
        return compose::Row { detail::provide_text_style(slots.content->compose(compose::Key { "content"_str }, scope),
                                                         scope.text_style,
                                                         scope.color) }
            .layout(LayoutStyle { .vertical = Alignment::Center })
            .hit_self(false);

    return scope.text(slots.label);
}

auto button_icon_frame(const ButtonSlot &slot, const ButtonContentScope &scope) -> Element {
    return compose::Stack {
        detail::provide_text_style(slot.compose(compose::Key { "icon"_str }, scope), scope.text_style, scope.color)
    }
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

auto busy_indicator(Option<Scalar> progress, ButtonSize size, Color color, source_location source) -> Element {
    auto indicator = current_theme().is_ok()
                         ? circular_progress_indicator(busy_indicator_options(progress, size, color), source)
                         : with_theme(default_button_theme(), Content { [progress, size, color, source] {
                                          return circular_progress_indicator(busy_indicator_options(progress, size, color), source);
                                      } });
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

namespace {
auto with_button_modifier(Element button, const compose::Modifier &modifier, source_location source) -> Element {
    if (modifier.is_empty())
        return button;
    // The native pressable keeps the button bounds when a caller adds outer space.
    return compose::Stack { { rstd::move(button) }, source }.hit_self(false).modifier(modifier);
}
}

auto button(Element content, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    auto resolved = vui::compose::require(resolve_button(options));
    auto surface = button_surface(rstd::move(content), rstd::move(clicked), rstd::move(resolved.surface), options, source);
    return with_button_modifier(rstd::move(surface), options.modifier, source);
}

auto button(ButtonContent content, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    auto resolved = vui::compose::require(resolve_button(options));
    const auto &scope = resolved.content_scope;
    auto face = detail::provide_text_style(content.compose(compose::Key { "content"_str }, scope.color), scope.text_style, scope.color);
    auto surface = button_surface(rstd::move(face), rstd::move(clicked), rstd::move(resolved.surface), options, source);
    return with_button_modifier(rstd::move(surface), options.modifier, source);
}

auto button(String label, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    return button(ButtonSlots { rstd::move(label) }, rstd::move(clicked), rstd::move(options), source);
}

auto button_content(ButtonSlots slots, const ButtonContentScope &scope, bool right_to_left) -> Element {
    auto label = button_label(slots, scope);
    Vec<Element> children;
    auto append_icon = [&](const Option<ButtonSlot> &slot, ref<str> role) {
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
struct NamedButtonTag {};

template <class Click>
auto slot_button(ButtonSlots slots, Click clicked, ButtonOptions options, source_location source,
                 const BusyButtonState *busy = nullptr) -> Element {
    const bool showing_progress = busy && busy->busy;
    auto resolved = vui::compose::require(resolve_button(options, slots.leading.is_some(), slots.trailing.is_some()));
    auto semantics = Button::default_semantics(!showing_progress);
    semantics.label = String::make(slots.label);
    auto content = button_content(rstd::move(slots), resolved.content_scope, options.right_to_left);
    if (busy) {
        content = compose::Stack { rstd::move(content) }.style(
            NodeStyleBuilder {}.opacity(showing_progress ? 0 : 1).hit_self(false).hit_test_visible(!showing_progress).build());
        if (showing_progress) {
            if (busy->progress && (!finite(*busy->progress) || *busy->progress < 0 || *busy->progress > 1))
                vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
            semantics.progress = Some(SemanticsProgress { .value = busy->progress });
        }
    }
    auto surface = button_surface(rstd::move(content), rstd::move(clicked), rstd::move(resolved.surface), options, source, Alignment::Center, !showing_progress);
    auto face = with_semantics(rstd::move(surface), rstd::move(semantics));
    if (!busy)
        return with_button_modifier(rstd::move(face), options.modifier, source);

    auto children = elements({ rstd::move(face).key(compose::Key { "button"_str }) });
    if (showing_progress)
        children.push(busy_indicator(busy->progress, options.size.unwrap_or(ButtonSize::Small), resolved.content_scope.color, source).key(compose::Key { "progress"_str }));
    auto button = element(BusyButtonLayout {}, rstd::move(children), source).hit_self(false);
    return with_button_modifier(rstd::move(button), options.modifier, source);
}
} // namespace

auto button(ButtonRequired required, rstd::initializer_list<ButtonArg> arguments, source_location source) -> Element {
    auto slots = ButtonSlots { .label = rstd::move(required.label) };
    ButtonOptions options;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        const auto bit = 1u << unsigned(tag);
        vui::compose::require(!(seen & bit), "Duplicate Button option"_str, source);
        seen |= bit;
        switch (tag) {
        case ButtonArg::Tag::Enabled:
            options.enabled = argument.as_Enabled().value;
            break;
        case ButtonArg::Tag::Variant:
            options.variant = argument.as_Variant().value;
            break;
        case ButtonArg::Tag::Size:
            options.size = Some<ButtonSize>(argument.as_Size().value);
            break;
        case ButtonArg::Tag::Leading:
            slots.leading = Some(ButtonSlot(argument.as_Leading().value));
            break;
        case ButtonArg::Tag::Trailing:
            slots.trailing = Some(ButtonSlot(argument.as_Trailing().value));
            break;
        case ButtonArg::Tag::Content:
            slots.content = Some(ButtonSlot(argument.as_Content().value));
            break;
        case ButtonArg::Tag::Modifier:
            options.modifier = argument.as_Modifier().value;
            break;
        }
    }

    rstd::hash::DefaultHasher site;
    const auto file = rstd::ffi::CStr::from_ptr(source.file_name());
    site.write(file.to_bytes());
    site.write_value(source.line());
    site.write_value(source.column());
    return component<NamedButtonTag>(
        compiler::identity({ site.finish().to_primitive(), source }),
        [slots = rstd::move(slots), clicked = rstd::move(required.on_click), options = rstd::move(options), source](CompositionContext &) {
            return slot_button(rstd::as<rstd::clone::Clone>(slots).clone(), clicked, rstd::as<rstd::clone::Clone>(options).clone(), source);
        },
        source);
}

auto button(ButtonSlots slots, ClickAction clicked, ButtonOptions options, source_location source) -> Element {
    return slot_button(rstd::move(slots), rstd::move(clicked), rstd::move(options), source);
}

auto button(String label, ButtonSlot content, ClickAction clicked, ButtonOptions options, source_location source)
    -> Element {
    return button(ButtonSlots { .label = rstd::move(label), .content = Some(rstd::move(content)) }, rstd::move(clicked), rstd::move(options), source);
}

auto button(String label, ClickResultAction clicked, ButtonOptions options, source_location source) -> Element {
    return button(ButtonSlots { rstd::move(label) }, rstd::move(clicked), rstd::move(options), source);
}

auto button(ButtonSlots slots, ClickResultAction clicked, ButtonOptions options, source_location source) -> Element {
    return slot_button(rstd::move(slots), rstd::move(clicked), rstd::move(options), source);
}

auto button(String label, ButtonSlot content, ClickResultAction clicked, ButtonOptions options, source_location source)
    -> Element {
    return button(ButtonSlots { .label = rstd::move(label), .content = Some(rstd::move(content)) }, rstd::move(clicked), rstd::move(options), source);
}

auto busy_button(String label, ClickAction clicked, BusyButtonState state, ButtonOptions options,
                 source_location source) -> Element {
    return busy_button(ButtonSlots { rstd::move(label) }, rstd::move(clicked), state, rstd::move(options), source);
}

auto busy_button(ButtonSlots slots, ClickAction clicked, BusyButtonState state, ButtonOptions options,
                 source_location source) -> Element {
    return slot_button(rstd::move(slots), rstd::move(clicked), rstd::move(options), source, &state);
}
} // namespace vui::material3
