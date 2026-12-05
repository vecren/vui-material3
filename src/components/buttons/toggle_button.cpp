module vui.material3;
import :components.buttons.toggle_button;
import :components.buttons.button_surface;
import vui.material3.tokens.button;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::swap;

namespace vui::material3 {
using namespace tokens;
namespace {
constexpr Color transparent { 0, 0, 0, 0 };

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0)
        return { 0, 0, 0, alpha };
    return { color.r / color.a * alpha, color.g / color.a * alpha, color.b / color.a * alpha, alpha };
}

auto toggle_style(const Theme &theme, ButtonVariant variant, bool checked, const ButtonMetrics &metrics)
    -> ButtonStyle {
    auto style = button_style(theme, variant);
    const auto &colors = theme.colors;
    style.container_height = metrics.height;
    style.minimum_width = 0;
    style.content_padding = metrics.padding;
    style.outline_width = metrics.outline_width;
    switch (variant) {
    case ButtonVariant::Filled: {
        using namespace FilledButtonTokens;
        style.container = colors.get(checked ? SelectedContainerColor : UnselectedContainerColor);
        style.content = colors.get(checked ? SelectedPressedLabelTextColor : UnselectedPressedLabelTextColor);
        break;
    }
    case ButtonVariant::Elevated: {
        using namespace ElevatedButtonTokens;
        style.container = colors.get(checked ? SelectedContainerColor : UnselectedContainerColor);
        style.content = colors.get(checked ? SelectedPressedLabelTextColor : UnselectedPressedLabelTextColor);
        break;
    }
    case ButtonVariant::FilledTonal: {
        using namespace FilledTonalButtonTokens;
        style.container = colors.get(checked ? SelectedContainerColor : UnselectedContainerColor);
        style.content = colors.get(checked ? SelectedLabelTextColor : UnselectedLabelTextColor);
        style.disabled_container = with_alpha(colors.get(DisabledContainerColor), DisabledContainerOpacity);
        break;
    }
    case ButtonVariant::Outlined: {
        using namespace OutlinedButtonTokens;
        style.container = checked ? colors.get(SelectedContainerColor) : transparent;
        style.content = colors.get(checked ? SelectedLabelTextColor : UnselectedLabelTextColor);
        style.disabled_container = with_alpha(colors.get(DisabledOutlineColor), DisabledContainerOpacity);
        if (checked) {
            style.outline = transparent;
            style.disabled_outline = None();
        }
        break;
    }
    case ButtonVariant::Text:
        break;
    }
    return style;
}
} // namespace

auto toggle_button_shapes(const Theme &theme, ButtonSize size) -> ToggleButtonShapes {
    const auto metrics = button_metrics(theme, size);
    const auto normal = theme.shapes.get(ButtonSmallTokens::ContainerShapeRound);
    const auto checked =
        size == ButtonSize::Small ? theme.shapes.get(ButtonSmallTokens::SelectedContainerShapeSquare) : metrics.square;
    return { normal, metrics.shapes.pressed, checked };
}

auto toggle_button_style(const Theme &theme, ButtonVariant variant, bool checked, ButtonSize size,
                         bool precision_pointer) -> ButtonStyle {
    return toggle_style(theme, variant, checked, button_metrics(theme, size, false, false, precision_pointer));
}

auto toggle_button(ButtonSlots slots, bool checked, Action<void(bool)> on_change, ToggleButtonOptions options,
                   source_location source) -> Element {
    if (unsigned(options.variant) > unsigned(ButtonVariant::Elevated) || options.variant == ButtonVariant::Text ||
        unsigned(options.size) > unsigned(ButtonSize::ExtraLarge))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto &override_style = checked && options.checked_style ? options.checked_style : options.style;
    auto theme = current_theme();
    const auto has_theme = theme.is_ok();
    if (!has_theme) {
        auto error = theme.unwrap_err();
        if (!override_style || error.stage != ComposeStage::Evaluation)
            vui::compose::fail(rstd::move(error));
    }
    static const auto default_theme = light_theme();
    const auto &active = has_theme ? *theme : default_theme;
    const auto metrics = button_metrics(active, options.size, slots.leading.is_some(), slots.trailing.is_some(), options.precision_pointer);
    auto style = override_style ? *override_style : toggle_style(active, options.variant, checked, metrics);
    const auto shapes = options.shapes ? *options.shapes : toggle_button_shapes(active, options.size);
    const auto target = checked ? shapes.checked : shapes.normal;
    auto format = options.label_format ? options.label_format->view() : metrics.typography.format();
    if (options.right_to_left) {
        swap(style.content_padding.left, style.content_padding.right);
        format.direction = TextDirection::RightToLeft;
    }
    const ButtonContentScope scope { options.enabled ? style.content : style.disabled_content, rstd::move(format), metrics.icon_size, metrics.icon_spacing };
    SemanticsPatch description { .role = Some(SemanticsRole::Checkbox),
                                 .label = Some(String::make(slots.label)),
                                 .checked = Some(checked) };
    auto element = button_surface(button_content(rstd::move(slots), scope, options.right_to_left),
                                  ClickAction { [checked, on_change = rstd::move(on_change)] {
                                      on_change(!checked);
                                  } },
                                  style,
                                  { target, shapes.pressed },
                                  active.motion,
                                  { .enabled = options.enabled,
                                    .interaction_source = rstd::move(options.interaction_source),
                                    .indication = options.indication,
                                    .right_to_left = options.right_to_left },
                                  source);
    return rstd::move(element).modifier(compose::Modifier {}.then(semantics(rstd::move(description))));
}

auto toggle_button(String label, bool checked, Action<void(bool)> on_change, ToggleButtonOptions options,
                   source_location source) -> Element {
    return toggle_button(ButtonSlots { rstd::move(label) }, checked, rstd::move(on_change), rstd::move(options), source);
}
} // namespace vui::material3
