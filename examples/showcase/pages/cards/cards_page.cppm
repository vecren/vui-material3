module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.cards.cards_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

namespace showcase {
namespace {
constexpr Scalar gap = 12;
constexpr Scalar wide_breakpoint = 480;
constexpr Scalar listening_minutes[] { 33, 48, 24, 52, 37, 68, 56 };

struct ListeningChart {
    using Node = ListeningChart;
    Color grid, bar, peak;

    auto eq(const ListeningChart &other) const noexcept -> bool { return grid == other.grid && bar == other.bar && peak == other.peak; }
    auto ne(const ListeningChart &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        if (size.width <= 0 || size.height <= 28)
            return Ok(empty {});
        const auto inset = min(Scalar(20), size.width / 4);
        const auto plot_height = size.height - 28;
        const auto baseline = size.height - 14;
        const auto plot_width = size.width - 2 * inset;
        const auto step = plot_width / 7;
        const auto bar_width = min(step * .68, Scalar(44));

        for (const auto fraction : { 0., .5, 1. })
            canvas.fill(Shape::rectangle({ inset, baseline - plot_height * fraction, plot_width, 1 }), grid);

        auto x = inset + (step - bar_width) / 2;
        for (const auto minutes : listening_minutes) {
            const auto height = plot_height * (minutes / 72);
            canvas.fill(Shape::rounded_rect({ x, baseline - height, bar_width, height }, { 4, 4, 0, 0 }),
                        minutes == 68 ? peak : bar);
            x += step;
        }
        return Ok(empty {});
    }
};
} // namespace
} // namespace showcase

namespace rstd {
template <>
struct Impl<vui::DrawModifier, showcase::ListeningChart> : ImplBase<showcase::ListeningChart> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace showcase {
namespace {
auto frame(Scalar width, Scalar height) -> NodeStyle { return NodeStyleBuilder {}.width(width).height(height).build(); }

auto caption(ref<str> value, const Theme &theme, Color color) -> Element {
    return compose::Stack { label(value, theme, TypographyRole::TitleSmall, color) }.style(
        NodeStyleBuilder {}.padding(16).vertical(Alignment::Center).hit_self(false).build());
}

auto group(Scalar width, Vec<Element> cards) -> Element {
    return native(width >= wide_breakpoint ? LayoutKind::Row : LayoutKind::Column, rstd::move(cards)).gap(gap);
}

auto section(ref<str> title, Element content, const Theme &theme) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(content) }.gap(10);
}

[[vui::compose]]
auto example_card(const Theme &theme, ref<str> title, CardVariant variant, Scalar width) -> Element {
    return card(caption(title, theme, theme.colors.on_surface), { .variant = variant }).style(frame(width, 88));
}

[[vui::compose]]
auto listening_card(const Theme &theme, Scalar width) -> Element {
    auto show_total = compose::state(false);
    auto style = card_style(theme, CardVariant::Outlined);
    style.shape = ShapeSpec::rounded(20);
    return card(CardContent { [theme, show_total] [[vui::compose]] (const CardContentScope &scope) -> Element {
                    const auto expanded = compose::read(show_total.value()).value();
                    auto chart = native(LayoutKind::Leaf)
                                     .style(NodeStyleBuilder {}
                                                .height(102)
                                                .horizontal(Alignment::Stretch)
                                                .background(theme.colors.secondary_container)
                                                .hit_test_visible(false)
                                                .build())
                                     .behavior(
                                               ListeningChart { theme.colors.outline_variant, theme.colors.secondary, theme.colors.on_secondary_container });
                    chart = with_semantics(rstd::move(chart),
                                           { .role = SemanticsRole::Image,
                                             .label = String::make("Listening minutes by day, Monday to Sunday"_str) });
                    auto action = button(String::make(expanded ? "Hide total"_str : "Show total"_str),
                                         ClickAction { [show_total, expanded] {
                                             (void)show_total.set(!expanded);
                                         } },
                                         { .variant = ButtonVariant::Text });
                    auto words =
                        elements({ label("Listening time"_str, theme, TypographyRole::TitleLarge, scope.color) });
                    words.push(expanded
                                   ? label("5 h 18 min this week"_str, theme, TypographyRole::BodyMedium, scope.color)
                                   : label("Monday to Sunday"_str, theme, TypographyRole::BodyMedium, scope.color));
                    words.push(rstd::move(action));
                    auto summary = compose::Column { rstd::move(words) }.gap(6).style(
                        NodeStyleBuilder {}.padding(16).hit_self(false).build());
                    return compose::Column { rstd::move(chart), rstd::move(summary) }.style(
                        NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
                } },
                { .variant = CardVariant::Outlined, .style = Some(rstd::move(style)) })
        .style(NodeStyleBuilder {}.width(width).build());
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto cards_page(const Theme &theme, Scalar width) -> Element {
    const auto card_width = width >= wide_breakpoint ? (width - 2 * gap) / 3 : width;
    auto filled = example_card(theme, "Filled"_str, CardVariant::Filled, card_width);
    auto elevated = example_card(theme, "Elevated"_str, CardVariant::Elevated, card_width);
    auto outlined = example_card(theme, "Outlined"_str, CardVariant::Outlined, card_width);
    auto variants = group(width, elements({ rstd::move(filled), rstd::move(elevated), rstd::move(outlined) }));

    auto result = compose::state("Choose a card"_str);
    auto checked = compose::state(false);
    const auto selected = compose::read(checked.value()).value();
    auto clickable =
        card(CardContent { [theme] [[vui::compose]] (const CardContentScope &scope) -> Element {
                 return caption("Open collection"_str, theme, scope.color);
             } },
             ClickAction { [result] {
                 (void)result.set("Collection opened"_str);
             } },
             { .variant = CardVariant::Elevated })
            .style(frame(card_width, 88));
    auto disabled = card(CardContent { [theme] [[vui::compose]] (const CardContentScope &scope) -> Element {
                             return caption("Archived collection"_str, theme, scope.color);
                         } },
                         ClickAction { [result] {
                             (void)result.set("Archive opened"_str);
                         } },
                         { .enabled = false })
                        .style(frame(card_width, 88));
    auto toggle =
        toggleable_card(CardContent { [theme] [[vui::compose]] (const CardContentScope &scope) -> Element {
                            return caption("Weekly summary"_str, theme, scope.color);
                        } },
                        selected,
                        Action<void(bool)> { [checked, result](bool next) {
                            (void)checked.set(next);
                            (void)result.set(next ? "Weekly summary selected"_str : "Weekly summary cleared"_str);
                        } },
                        { .variant = CardVariant::Outlined })
            .style(frame(card_width, 88));
    auto interactions = group(width, elements({ rstd::move(clickable), rstd::move(disabled), rstd::move(toggle) }));
    auto interaction_demo =
        compose::Column { rstd::move(interactions), label(compose::read(result.value()).value(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) }
            .gap(10);

    auto custom = listening_card(theme, width);
    return compose::Column { section("Variants"_str, rstd::move(variants), theme),
                             section("Interaction"_str, rstd::move(interaction_demo), theme),
                             section("Custom content"_str, rstd::move(custom), theme) }
        .gap(22);
}
} // namespace showcase
