module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.cards.card;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
namespace Filled = tokens::FilledCardTokens;
namespace Elevated = tokens::ElevatedCardTokens;
namespace Outlined = tokens::OutlinedCardTokens;

constexpr Color transparent{0, 0, 0, 0};
constexpr float disabled_content_opacity = .38f;
constexpr float checked_layer_opacity = .16f, dragged_layer_opacity = .08f;
constexpr Scalar checked_icon_margin = 8;

auto opacity(Color color, float amount) -> Color { return color.modulate({amount, amount, amount, amount}); }

auto card_colors(const Theme &theme, ColorRole role, Color disabled) -> CardColors {
    const auto container = theme.colors.get(role);
    const auto content = content_color_for(theme.colors, role).unwrap_or(theme.colors.on_surface);
    return {container, content, disabled, opacity(content, disabled_content_opacity)};
}

auto valid_style(const CardStyle &style, bool right_to_left) -> bool {
    const auto &colors = style.colors;
    if (!colors.container.valid() || !colors.content.valid() || !colors.disabled_container.valid() ||
        !colors.disabled_content.valid() || !style.shape.resolve({0, 0, 100, 100}, right_to_left).valid())
        return false;
    if (style.border && (!style.border->color.valid() || !style.border->disabled_color.valid() ||
                         !finite(style.border->width) || style.border->width < 0))
        return false;
    const auto &lift = style.elevation;
    for (auto elevation : {lift.resting, lift.pressed, lift.focused, lift.hovered, lift.dragged, lift.disabled})
        if (!finite(elevation) || elevation < 0)
            return false;
    return true;
}

auto checked_path() -> const Path & {
    static constexpr PathCommand outline[]{
        {PathVerb::Move, {12, 2}},
        {PathVerb::Cubic, {2, 12}, {6.48, 2}, {2, 6.48}},
        {PathVerb::Cubic, {12, 22}, {2, 17.52}, {6.48, 22}},
        {PathVerb::Cubic, {22, 12}, {17.52, 22}, {22, 17.52}},
        {PathVerb::Cubic, {12, 2}, {22, 6.48}, {17.52, 2}},
        {PathVerb::Close},
        {PathVerb::Move, {10, 17}},
        {PathVerb::Line, {5, 12}},
        {PathVerb::Line, {6.41, 10.59}},
        {PathVerb::Line, {10, 14.17}},
        {PathVerb::Line, {17.59, 6.58}},
        {PathVerb::Line, {19, 8}},
        {PathVerb::Close},
    };
    static const auto path = Path::create(slice<PathCommand>::from_array(outline)).unwrap();
    return path;
}

struct CardDecoration {
    using State = CardDecoration;
    Color layer, checked_icon;
    bool right_to_left;

    auto operator==(const CardDecoration &) const -> bool = default;
    auto create() const -> State { return *this; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state == *this)
            return Ok(empty{});
        rstd_try(context.document().invalidate_paint(context.target()),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
        state = *this;
        return Ok(empty{});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        if (layer.a > 0)
            canvas.fill(Shape::rectangle({0, 0, size.width, size.height}), layer);
        if (checked_icon.a > 0) {
            const auto shortest = min(size.width, size.height);
            const auto inset = min(checked_icon_margin, shortest / 4);
            const auto icon_size = min(Filled::IconSize, max(Scalar(0), shortest - inset * 2));
            if (icon_size > 0) {
                const auto scale = icon_size / Filled::IconSize;
                const auto x = right_to_left ? inset : size.width - inset - icon_size;
                canvas.save();
                canvas.transform({scale, 0, 0, scale, x, inset});
                canvas.fill_path(Path(checked_path()), checked_icon, PathFillRule::EvenOdd);
                canvas.restore();
            }
        }
        return Ok(empty{});
    }
};

auto style_for(CardOptions options, const Theme &theme, source_location source) -> CardStyle {
    require(unsigned(options.variant) <= unsigned(CardVariant::Outlined), "card variant is invalid"_str, source);
    const auto style = options.style.unwrap_or(card_style(theme, options.variant));
    require(valid_style(style, options.right_to_left), "card style is invalid"_str, source);
    return style;
}

auto card_body(CardContent content, const CardStyle &style, bool enabled, Option<bool> checked, source_location source)
    -> Element {
    const CardContentScope scope{enabled ? style.colors.content : style.colors.disabled_content, enabled, checked};
    return content.compose(compose::Key{"card-content"_str}, scope, source);
}

auto card_face(Element content, Option<ClickAction> clicked, Option<bool> checked, const CardOptions &options,
               const CardStyle &style, const Theme &theme, source_location source) -> Element {
    const auto enabled = options.enabled;
    const auto selected = checked.unwrap_or(false);
    const auto dragged = enabled && options.dragged;
    const auto accent = theme.colors.secondary;
    const auto layer = selected  ? opacity(accent, checked_layer_opacity)
                       : dragged ? opacity(theme.colors.on_surface, dragged_layer_opacity)
                                 : transparent;
    const auto icon =
        selected && options.show_checked_icon ? opacity(accent, enabled ? 1.f : disabled_content_opacity) : transparent;
    const auto border = style.border ? selected && !options.style ? accent : style.border->color : transparent;
    const auto focus = theme.colors.get(Filled::FocusIndicatorColor);
    const auto &colors = style.colors;
    const auto &elevation = style.elevation;
    const bool clickable = clicked.is_some();
    ButtonStyle appearance{
        .container = colors.container,
        .content = colors.content,
        .outline = border,
        .focus = focus,
        .disabled_container = colors.disabled_container,
        .disabled_content = colors.disabled_content,
        .radius = 0,
        .content_padding = {},
        .outline_width = style.border ? style.border->width : 0,
        .disabled_outline = style.border ? Some(Color(style.border->disabled_color)) : None<Color>(),
        .elevation = {elevation.resting, elevation.pressed, elevation.focused, elevation.hovered, elevation.disabled},
        .minimum_width = 0,
        .container_height = 0,
        .minimum_interactive_size = clickable ? Scalar(48) : Scalar(0)};
    auto body =
        compose::Column{{rstd::move(content)}, source}
            .style(
                NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
            .behavior(compose::Key{"material3-card-decoration"_str},
                      CardDecoration{layer, icon, options.right_to_left});
    auto face = container_surface(rstd::move(body), rstd::move(clicked), appearance, style.shape, theme.motion,
                                  {.enabled = enabled,
                                   .indication = {.focus = ButtonFocusIndication::InsetRing},
                                   .right_to_left = options.right_to_left},
                                  dragged ? Some(Scalar(elevation.dragged)) : None<Scalar>(), source);
    if (clickable) {
        auto semantics = Button::default_semantics();
        semantics.merge_descendants = true;
        if (checked) {
            semantics.role = SemanticsRole::Checkbox;
            semantics.checked = checked;
        }
        face = with_semantics(rstd::move(face), rstd::move(semantics));
    }
    return compose::Stack{{rstd::move(face)}, source}.style(NodeStyleBuilder{}.hit_self(false).build());
}

auto toggle_action(bool checked, Action<void(bool)> changed) -> ClickAction {
    return ClickAction{[checked, changed = rstd::move(changed)] { changed(!checked); }};
}
} // namespace

auto card_style(const Theme &theme, CardVariant variant) -> CardStyle {
    const auto &colors = theme.colors;
    switch (variant) {
    case CardVariant::Elevated: {
        const auto disabled = colors.get(Elevated::DisabledContainerColor);
        return {card_colors(theme, Elevated::ContainerColor, disabled),
                theme.shapes.get(Elevated::ContainerShape),
                {Elevated::ContainerElevation, Elevated::PressedContainerElevation, Elevated::FocusContainerElevation,
                 Elevated::HoverContainerElevation, Elevated::DraggedContainerElevation,
                 Elevated::DisabledContainerElevation}};
    }
    case CardVariant::Outlined: {
        const auto disabled_outline =
            state_layer_color(colors.get(Elevated::ContainerColor), colors.get(Outlined::DisabledOutlineColor),
                              Outlined::DisabledOutlineOpacity);
        return {card_colors(theme, Outlined::ContainerColor, colors.get(Outlined::ContainerColor)),
                theme.shapes.get(Outlined::ContainerShape),
                {Outlined::ContainerElevation, Outlined::ContainerElevation, Outlined::ContainerElevation,
                 Outlined::ContainerElevation, Outlined::DraggedContainerElevation,
                 Outlined::DisabledContainerElevation},
                Some(CardBorder{colors.get(Outlined::OutlineColor), disabled_outline, Outlined::OutlineWidth})};
    }
    case CardVariant::Filled:
    default: {
        const auto disabled =
            state_layer_color(colors.get(Filled::ContainerColor), colors.get(Filled::DisabledContainerColor),
                              Filled::DisabledContainerOpacity);
        return {card_colors(theme, Filled::ContainerColor, disabled),
                theme.shapes.get(Filled::ContainerShape),
                {Filled::ContainerElevation, Filled::PressedContainerElevation, Filled::FocusContainerElevation,
                 Filled::HoverContainerElevation, Filled::DraggedContainerElevation,
                 Filled::DisabledContainerElevation}};
    }
    }
}

auto card(Element content, CardOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    return card_face(rstd::move(content), None(), None(), options, style_for(options, theme, source), theme, source);
}

auto card(CardContent content, CardOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto style = style_for(options, theme, source);
    return card_face(card_body(rstd::move(content), style, options.enabled, None(), source), None(), None(), options,
                     style, theme, source);
}

auto card(Element content, ClickAction clicked, CardOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    return card_face(rstd::move(content), Some(rstd::move(clicked)), None(), options, style_for(options, theme, source),
                     theme, source);
}

auto card(CardContent content, ClickAction clicked, CardOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto style = style_for(options, theme, source);
    return card_face(card_body(rstd::move(content), style, options.enabled, None(), source), Some(rstd::move(clicked)),
                     None(), options, style, theme, source);
}

auto toggleable_card(Element content, bool checked, Action<void(bool)> changed, CardOptions options,
                     source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    return card_face(rstd::move(content), Some(toggle_action(checked, rstd::move(changed))), Some(bool(checked)),
                     options, style_for(options, theme, source), theme, source);
}

auto toggleable_card(CardContent content, bool checked, Action<void(bool)> changed, CardOptions options,
                     source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto style = style_for(options, theme, source);
    const auto selected = Some(bool(checked));
    return card_face(card_body(rstd::move(content), style, options.enabled, selected, source),
                     Some(toggle_action(checked, rstd::move(changed))), selected, options, style, theme, source);
}
} // namespace vui::material3
