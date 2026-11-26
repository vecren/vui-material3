module vui.material3;
import :button;
import :theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::move;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Color transparent{0, 0, 0, 0};

auto opacity(Color color, float amount) -> Color {
    return color.modulate({amount, amount, amount, amount});
}

struct ButtonSurface {
    using State = ButtonSurface;
    ButtonStyle style;
    bool enabled{};
    UiDocument *document{};

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.style != style || state.enabled != enabled)
            context.document().invalidate_paint(context.target()).unwrap();
        state.style = style;
        state.enabled = enabled;
        state.document = &context.document();
    }
    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        state.document = &context.document();
        return {};
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto status = document ? Button::status(*document, paint.id()) : None<ButtonStatus>();
        const auto size = paint.size();
        const auto shape = Shape::rounded_rect({0, 0, size.width, size.height}, paint.style().radius);
        const auto enabled = paint.style().enabled;
        auto &canvas = paint.canvas();
        canvas.fill(shape, enabled ? style.container : style.disabled_container);
        if (enabled && status) {
            if (status->pressed) canvas.fill(shape, opacity(style.content, .12f));
            else if (status->hovered) canvas.fill(shape, opacity(style.content, .08f));
        }
        auto painted = context.draw_content();
        if (painted.is_err()) return painted;
        if (enabled && status && status->focused) canvas.border(shape, 2, style.focus);
        else if (style.outline.a > 0) canvas.border(shape, 1, enabled ? style.outline : opacity(style.outline, .22f));
        return Ok(empty{});
    }
};

auto make_button(Element content, ClickAction clicked, const ButtonStyle &style, bool enabled,
                 source_location source) -> Element {
    return pressable(move(content), move(clicked), {}, source)
        .style(NodeStyleBuilder{}.min_height(48).min_width(64).padding(16)
            .radius(style.radius).enabled(enabled).build())
        .behavior(compose::Key{"material3-button-surface"_str}, ButtonSurface{style, enabled});
}
}

auto button_style(const Theme &theme, ButtonVariant variant) -> ButtonStyle {
    const auto &colors = theme.colors;
    const auto disabled_content = opacity(colors.on_surface, .38f);
    if (variant == ButtonVariant::Outlined)
        return {transparent, colors.primary, colors.outline, colors.primary,
                transparent, disabled_content, theme.button_radius};
    return {colors.primary, colors.on_primary, transparent, colors.on_primary,
            opacity(colors.on_surface, .12f), disabled_content, theme.button_radius};
}

auto button(Element content, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto theme = current_theme();
    if (theme.is_err()) return Err(theme.unwrap_err());
    auto style = options.style.unwrap_or(button_style(theme.unwrap(), options.variant));
    return Ok(make_button(move(content), move(clicked), style, options.enabled, source));
}

auto button(ref<str> label, ClickAction clicked, ButtonOptions options, source_location source)
    -> ComposeResult<Element> {
    auto theme = current_theme();
    if (theme.is_err()) return Err(theme.unwrap_err());
    auto style = options.style.unwrap_or(button_style(theme.unwrap(), options.variant));
    auto content = text(label)
        .format(TextFormatBuilder{}.size(14).bold(true).build())
        .color(options.enabled ? style.content : style.disabled_content)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center)
            .hit_test_visible(false).build());
    auto result = make_button(move(content), move(clicked), style, options.enabled, source);
    auto semantics = Button::default_semantics();
    semantics.label = String::make(label);
    return Ok(with_semantics(move(result), move(semantics)));
}
}
