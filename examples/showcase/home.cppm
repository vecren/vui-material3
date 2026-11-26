module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:home;
import :style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
struct ButtonArtwork {
    using State = ButtonArtwork;
    ColorScheme colors;

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.colors == colors) return;
        state.colors = colors;
        context.document().invalidate_paint(context.target()).unwrap();
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto size = paint.size();
        auto &canvas = paint.canvas();
        const Scalar unit = rstd::cmp::min(size.width / 180, size.height / 112);
        canvas.save();
        canvas.transform({unit, 0, 0, unit, (size.width - 180 * unit) / 2, (size.height - 112 * unit) / 2});
        canvas.border(Shape::capsule({65, 57, 94, 32}), 1.5, colors.primary);
        canvas.fill(Shape::capsule({21, 23, 112, 40}), colors.primary);
        canvas.fill(Shape::circle({42, 43}, 4), colors.on_primary);
        canvas.fill(Shape::capsule({56, 41, 53, 4}), colors.on_primary);
        canvas.fill(Shape::capsule({89, 71, 46, 4}), colors.primary);
        canvas.restore();
        return Ok(empty{});
    }
};

auto button_card(const MaterialSymbols &font, const Theme &theme, Scalar width, ClickAction open) -> ComposeResult<Element> {
    const auto &colors = theme.colors;
    auto art = native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}.width(width - 24).height(126).radius(17)
            .background(colors.primary_container).hit_test_visible(false).build())
        .behavior(compose::Key{"button-artwork"_str}, ButtonArtwork{colors});
    auto next = rstd_try(vui::material3::symbol(font, symbols::chevron_right, 18, colors.on_surface_variant),
        Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue))));
    auto caption = stack({
        label("Button"_str, theme, TypographyRole::TitleLarge),
        stack({rstd::move(next)})
            .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build()),
    }).style(NodeStyleBuilder{}.width(width - 24).height(34).padding(4).hit_self(false).build());
    auto card_content = column({rstd::move(art), rstd::move(caption)}).gap(8);
    auto style = button_style(theme);
    style.container = colors.surface_container_lowest;
    style.content = colors.on_surface;
    style.radius = 24;
    style.content_padding = {12, 12, 12, 12};
    style.container_height = 192;
    style.elevation = {};
    auto card = rstd_try(button(rstd::move(card_content), rstd::move(open), {
        .style = Some(style),
        .indication = {.focus = ButtonFocusIndication::InsetRing},
    }));
    auto semantics = Button::default_semantics();
    semantics.label = String::make("Button"_str);
    semantics.merge_descendants = true;
    return Ok(with_semantics(rstd::move(card), rstd::move(semantics)));
}
} // namespace
} // namespace showcase

export namespace showcase {
auto home(const MaterialSymbols &font, const Theme &theme, Scalar width, ClickAction open) -> ComposeResult<Element> {
    auto card = rstd_try(button_card(font, theme, rstd::cmp::min(width, Scalar(294)), rstd::move(open)));
    return Ok(column({
        label("Components"_str, theme, width >= 450 ? TypographyRole::DisplayMedium : TypographyRole::HeadlineLarge),
        column({
            label("Actions"_str, theme, TypographyRole::TitleMedium, theme.colors.on_surface_variant),
            rstd::move(card),
        }).gap(10),
    }).gap(24));
}
} // namespace showcase
