module vui.material3;
import :button;
import :theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::move;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Color transparent{0, 0, 0, 0};
constexpr Scalar minimum_width = 58;
constexpr Scalar minimum_container_height = 40;
constexpr Scalar minimum_interactive_height = 48;

auto opacity(Color color, float amount) -> Color {
    return color.modulate({amount, amount, amount, amount});
}

auto with_alpha(Color color, float alpha) -> Color {
    if (color.a == 0) return {0, 0, 0, alpha};
    return {color.r / color.a * alpha, color.g / color.a * alpha,
        color.b / color.a * alpha, alpha};
}

struct ButtonSurface {
    using State = ButtonSurface;
    ButtonStyle style;
    UiDocument *document{};
    Rect container;

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &) const { state.style = style; }
    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        state.document = &context.document();
        return {};
    }
    auto measure(ModifierMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto &padding = style.content_padding;
        const auto horizontal = padding.left + padding.right;
        const auto vertical = padding.top + padding.bottom;
        auto inset = [](Option<Scalar> limit, Scalar amount) -> Option<Scalar> {
            return limit ? Some(max(Scalar{}, *limit - amount)) : None();
        };
        auto content = context.measure_content({
            inset(constraints.max_width, horizontal), inset(constraints.max_height, vertical),
        });
        if (content.is_err()) return Err(content.unwrap_err());
        const auto width = max(max(minimum_width, constraints.min_width), content->width + horizontal);
        const auto height = max(max(minimum_interactive_height, constraints.min_height), content->height + vertical);
        return Ok(Size{min(width, constraints.max_width.unwrap_or(width)),
            min(height, constraints.max_height.unwrap_or(height))});
    }
    auto arrange(ModifierArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto &padding = style.content_padding;
        const auto desired = context.desired_content();
        const auto height = min(size.height, max(minimum_container_height, desired.height + padding.top + padding.bottom));
        container = {0, (size.height - height) / 2, size.width, height};
        const Rect slot{min(padding.left, size.width), container.y + min(padding.top, height),
            max(Scalar{}, size.width - padding.left - padding.right),
            max(Scalar{}, height - padding.top - padding.bottom)};
        return context.place_content({slot, {slot.width, slot.height}, {}});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto status = document ? Button::status(*document, paint.id()) : None<ButtonStatus>();
        const auto shape = Shape::rounded_rect(container, paint.style().radius);
        const auto enabled = paint.style().enabled;
        auto &canvas = paint.canvas();
        const auto &levels = style.elevation;
        const auto elevation = !enabled ? levels.disabled
            : status && status->pressed ? levels.pressed
            : status && status->hovered ? levels.hovered
            : status && status->focused ? levels.focused
            : levels.normal;
        if (elevation > 0)
            canvas.shadow(shape, {.color = style.shadow_color, .offset = {0, elevation}, .sigma = .75 * elevation});
        const auto background = enabled ? style.container : style.disabled_container;
        if (background.a > 0) canvas.fill(shape, background);
        if (enabled && status) {
            if (status->pressed) canvas.fill(shape, opacity(style.content, .12f));
            else if (status->hovered) canvas.fill(shape, opacity(style.content, .08f));
        }
        canvas.save();
        canvas.clip(shape);
        auto painted = context.draw_content();
        canvas.restore();
        if (painted.is_err()) return painted;
        const auto outline = enabled ? style.outline : style.disabled_outline.unwrap_or(opacity(style.outline, .10f));
        if (outline.a > 0) canvas.border(shape, style.outline_width, outline);
        if (enabled && status && status->focused) canvas.border(shape, 2, style.focus);
        return Ok(empty{});
    }
};

auto make_button(Element content, ClickAction clicked, const ButtonStyle &style, bool enabled,
                 source_location source) -> Element {
    auto centered = stack({move(content)})
        .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center)
            .hit_self(false).build());
    return pressable(move(centered), move(clicked), {}, source)
        .style(NodeStyleBuilder{}.radius(style.radius).enabled(enabled).build())
        .behavior(compose::Key{"material3-button-surface"_str}, ButtonSurface{style});
}

auto resolve_style(const ButtonOptions &options) -> ComposeResult<ButtonStyle> {
    if (options.style) return Ok(ButtonStyle(*options.style));
    auto theme = current_theme();
    if (theme.is_err()) return Err(theme.unwrap_err());
    return Ok(button_style(*theme, options.variant));
}
}

auto button_style(const Theme &theme, ButtonVariant variant) -> ButtonStyle {
    const auto &colors = theme.colors;
    ButtonStyle result{
        .container = colors.primary,
        .content = colors.on_primary,
        .outline = transparent,
        .focus = colors.on_primary,
        .disabled_container = with_alpha(colors.on_surface, .10f),
        .disabled_content = with_alpha(colors.on_surface_variant, .38f),
        .radius = theme.button_radius,
    };
    switch (variant) {
    case ButtonVariant::Filled:
        break;
    case ButtonVariant::Outlined:
        result.container = result.disabled_container = transparent;
        result.content = colors.on_surface_variant;
        result.focus = colors.primary;
        result.outline = colors.outline_variant;
        result.disabled_outline = Some(with_alpha(colors.outline_variant, .10f));
        break;
    case ButtonVariant::FilledTonal:
        result.container = colors.secondary_container;
        result.content = result.focus = colors.on_secondary_container;
        result.disabled_container = with_alpha(colors.on_surface, .12f);
        result.disabled_content = with_alpha(colors.on_surface, .38f);
        break;
    case ButtonVariant::Text:
        result.container = result.disabled_container = transparent;
        result.content = result.focus = colors.primary;
        result.content_padding.left = result.content_padding.right = 12;
        break;
    case ButtonVariant::Elevated:
        result.container = colors.surface_container_low;
        result.content = result.focus = colors.primary;
        result.elevation = {.normal = 1, .pressed = 1, .focused = 1, .hovered = 3};
        break;
    }
    return result;
}

auto button(Element content, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto style = resolve_style(options);
    if (style.is_err()) return Err(style.unwrap_err());
    return Ok(make_button(move(content), move(clicked), *style, options.enabled, source));
}

auto button(ButtonContent content, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto style = resolve_style(options);
    if (style.is_err()) return Err(style.unwrap_err());
    const auto color = options.enabled ? style->content : style->disabled_content;
    return Ok(make_button(content(color), move(clicked), *style, options.enabled, source));
}

auto button(ref<str> label, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto style = resolve_style(options);
    if (style.is_err()) return Err(style.unwrap_err());
    auto content = text(label)
        .format(TextFormatBuilder{}.size(14).bold(true).character_spacing(.1).build())
        .color(options.enabled ? style->content : style->disabled_content)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center)
            .hit_test_visible(false).build());
    auto result = make_button(move(content), move(clicked), *style, options.enabled, source);
    auto semantics = Button::default_semantics();
    semantics.label = String::make(label);
    return Ok(with_semantics(move(result), move(semantics)));
}
}
