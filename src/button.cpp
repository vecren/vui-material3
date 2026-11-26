module vui.material3;
import :button;
import :button_surface;
import :theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::swap;

namespace vui::material3 {
namespace {
struct SizeTokens {
    Scalar height, padding, vertical, icon, spacing, outline, square, pressed;
    ButtonTypography typography;
};
constexpr SizeTokens sizes[]{
    {32, 12, 6, 20, 4, 1, 12, 8, {14, 20, .1, 500}},
    {40, 16, 10, 20, 8, 1, 12, 8, {14, 20, .1, 500}},
    {56, 24, 16, 24, 8, 1, 16, 12, {16, 24, .15, 500}},
    {96, 48, 32, 32, 12, 2, 28, 16, {24, 32, 0, 400}},
    {136, 64, 48, 40, 16, 3, 28, 16, {32, 40, 0, 400}},
};

constexpr Color transparent{0, 0, 0, 0};

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0) return {0, 0, 0, alpha};
    return {color.r / color.a * alpha, color.g / color.a * alpha,
        color.b / color.a * alpha, alpha};
}

struct ResolvedButton {
    ButtonStyle style;
    ButtonShapes shapes;
    ButtonContentScope content;
    Scalar line_height;
};

auto resolve(const ButtonOptions &options, bool leading = false, bool trailing = false)
    -> ComposeResult<ResolvedButton> {
    const auto size = options.size ? *options.size : ButtonSize::Small;
    if (unsigned(size) > unsigned(ButtonSize::ExtraLarge))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto metrics = button_metrics(size, leading, trailing, options.precision_pointer);
    ButtonStyle style;
    bool default_style = options.style.is_none();
    if (default_style) {
        auto theme = current_theme();
        if (theme.is_err()) return Err(theme.unwrap_err());
        style = button_style(*theme, options.variant);
        style.container_height = metrics.height;
        if (options.size || options.shapes) {
            style.content_padding = metrics.padding;
            style.outline_width = metrics.outline_width;
        } else if (options.variant == ButtonVariant::Text) {
            if (leading) style.content_padding.right = 16;
            if (trailing) style.content_padding.left = 16;
        } else {
            if (leading) style.content_padding.left = 16;
            if (trailing) style.content_padding.right = 16;
        }
    } else {
        style = *options.style;
    }
    if (options.right_to_left) swap(style.content_padding.left, style.content_padding.right);

    const auto normal = default_style && style.radius == Theme{}.button_radius
        ? ButtonShape{} : ButtonShape::rounded(style.radius);
    auto shapes = options.shapes ? *options.shapes : ButtonShapes{normal, normal};
    auto text_style = options.label_format ? *options.label_format : metrics.typography.format();
    if (options.right_to_left) text_style.direction = TextDirection::RightToLeft;
    const auto color = options.enabled ? style.content : style.disabled_content;
    const auto icon_size = options.size || options.shapes ? metrics.icon_size : Scalar(18);
    return Ok(ResolvedButton{style, shapes, {color, text_style, icon_size, metrics.icon_spacing},
        options.label_format ? 0 : metrics.typography.line_height});
}

auto button_label(ref<str> label, const ResolvedButton &button) -> Element {
    return text(label).format(button.content.text_style).color(button.content.color)
        .style(NodeStyleBuilder{}.min_height(button.line_height).horizontal(Alignment::Center)
            .vertical(Alignment::Center).hit_test_visible(false).build());
}

auto icon(const ButtonSlot &slot, const ButtonContentScope &scope) -> Element {
    return stack({slot(scope)})
        .style(NodeStyleBuilder{}.width(scope.icon_size).height(scope.icon_size)
            .vertical(Alignment::Center).hit_self(false).build());
}
} // namespace

auto ButtonShape::resolve(Rect bounds) const -> Shape {
    if (kind == ShapeKind::RoundedRectangle && full_round) return Shape::capsule(bounds);
    return Shape{bounds, kind == ShapeKind::RoundedRectangle ? radii : CornerRadii{}, kind}.normalized();
}

auto ButtonTypography::format() const -> TextFormat {
    return TextFormatBuilder{}.size(size).character_spacing(tracking).bold(weight >= 500).build();
}

auto button_metrics(ButtonSize size, bool leading_icon, bool trailing_icon, bool precision_pointer)
    -> ButtonMetrics {
    const auto index = unsigned(size);
    auto token = sizes[index < 5 ? index : unsigned(ButtonSize::Small)];
    auto leading = token.padding, trailing = token.padding;
    if (size == ButtonSize::Small && precision_pointer) {
        token.height = 36;
        token.vertical = 8;
        if (leading_icon) leading = 12;
        if (trailing_icon) trailing = 12;
    }
    return {token.height, token.icon, token.spacing, token.outline, {leading, token.vertical, trailing, token.vertical},
            token.typography, ButtonShape::rounded(token.square), {{}, ButtonShape::rounded(token.pressed)}};
}

auto button_metrics_for(Scalar height, bool leading_icon, bool trailing_icon, bool precision_pointer)
    -> ButtonMetrics {
    auto size = ButtonSize::ExtraSmall;
    for (unsigned i = 1; i < 5; ++i) {
        const auto candidate = ButtonSize(i);
        if (height < button_metrics(candidate, false, false, precision_pointer).height) break;
        size = candidate;
    }
    return button_metrics(size, leading_icon, trailing_icon, precision_pointer);
}

auto button_shapes_for(Scalar height, bool precision_pointer) -> ButtonShapes {
    for (unsigned i = 0; i < 4; ++i) {
        auto current = button_metrics(ButtonSize(i), false, false, precision_pointer);
        auto next = button_metrics(ButtonSize(i + 1), false, false, precision_pointer);
        if (height <= (current.height + next.height) / 2) return current.shapes;
    }
    return button_metrics(ButtonSize::ExtraLarge).shapes;
}

auto outlined_button_border(const Theme &theme, bool enabled, ButtonSize size) -> ButtonBorder {
    const auto color = theme.colors.outline_variant;
    return {enabled ? color : with_alpha(color, .10f), button_metrics(size).outline_width};
}

auto button_style(const Theme &theme, ButtonVariant variant) -> ButtonStyle {
    const auto &colors = theme.colors;
    ButtonStyle result{
        .container = colors.primary,
        .content = colors.on_primary,
        .outline = transparent,
        .focus = colors.secondary,
        .disabled_container = with_alpha(colors.on_surface, .10f),
        .disabled_content = with_alpha(colors.on_surface_variant, .38f),
        .radius = theme.button_radius,
        .elevation = {.hovered = 1},
        .focus_inner = Some(Color(colors.on_secondary)),
    };
    switch (variant) {
    case ButtonVariant::Filled:
        break;
    case ButtonVariant::Outlined:
        result.container = result.disabled_container = transparent;
        result.content = colors.on_surface_variant;
        result.outline = outlined_button_border(theme).color;
        result.disabled_outline = Some(outlined_button_border(theme, false).color);
        result.elevation = {};
        break;
    case ButtonVariant::FilledTonal:
        result.container = colors.secondary_container;
        result.content = colors.on_secondary_container;
        result.disabled_container = with_alpha(colors.on_surface, .12f);
        result.disabled_content = with_alpha(colors.on_surface, .38f);
        break;
    case ButtonVariant::Text:
        result.container = result.disabled_container = transparent;
        result.content = colors.primary;
        result.content_padding.left = result.content_padding.right = 12;
        result.elevation = {};
        break;
    case ButtonVariant::Elevated:
        result.container = colors.surface_container_low;
        result.content = colors.primary;
        result.elevation = {.normal = 1, .pressed = 1, .focused = 1, .hovered = 3};
        break;
    }
    return result;
}

auto button(Element content, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto resolved = resolve(options);
    if (resolved.is_err()) return Err(resolved.unwrap_err());
    return Ok(button_surface(rstd::move(content), rstd::move(clicked),
        resolved->style, resolved->shapes, options, source));
}

auto button(ButtonContent content, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto resolved = resolve(options);
    if (resolved.is_err()) return Err(resolved.unwrap_err());
    return Ok(button_surface(content(resolved->content.color), rstd::move(clicked),
        resolved->style, resolved->shapes, options, source));
}

auto button(ref<str> label, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    return button(ButtonSlots{label}, rstd::move(clicked), rstd::move(options), source);
}

auto button(ButtonSlots slots, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto resolved = resolve(options, slots.leading.is_some(), slots.trailing.is_some());
    if (resolved.is_err()) return Err(resolved.unwrap_err());
    auto label = slots.content ? (*slots.content)(resolved->content) : button_label(slots.label, *resolved);
    auto &first = options.right_to_left ? slots.trailing : slots.leading;
    auto &last = options.right_to_left ? slots.leading : slots.trailing;
    Vec<Element> content;
    if (first) content.push(icon(*first, resolved->content)
        .key(compose::Key{options.right_to_left ? "trailing"_str : "leading"_str}));
    content.push(rstd::move(label).key(compose::Key{"label"_str}));
    if (last) content.push(icon(*last, resolved->content)
        .key(compose::Key{options.right_to_left ? "leading"_str : "trailing"_str}));
    auto arranged = row(rstd::move(content)).style(NodeStyleBuilder{}.gap(resolved->content.icon_spacing)
        .vertical(Alignment::Center).horizontal(Alignment::Center).hit_self(false).build());
    auto result = button_surface(rstd::move(arranged), rstd::move(clicked), resolved->style, resolved->shapes, options, source);
    auto semantics = Button::default_semantics();
    semantics.label = String::make(slots.label);
    return Ok(with_semantics(rstd::move(result), rstd::move(semantics)));
}
} // namespace vui::material3
