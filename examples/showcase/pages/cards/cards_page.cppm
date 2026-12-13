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
    auto item = card({
        .variant = variant,
        .content =
            [title = String::make(title), theme] {
                return caption(title.as_str(), theme, theme.colors.on_surface);
            },
    });
    return rstd::move(item).style(frame(width, 88));
}

[[vui::compose]]
auto listening_card(const Theme &theme, Scalar width) -> Element {
    auto show_total = compose::state(false);
    auto style = card_style(theme, CardVariant::Outlined);
    style.shape = ShapeSpec::rounded(20);
    auto item = card({
        .variant = CardVariant::Outlined,
        .style = Some(rstd::move(style)),
        .content = [theme, show_total](const CardContentScope &scope) -> Element {
            const auto expanded = show_total.get();
            auto chart = native(LayoutKind::Leaf)
                             .style(NodeStyleBuilder {}
                                        .height(102)
                                        .horizontal(Alignment::Stretch)
                                        .background(theme.colors.secondary_container)
                                        .hit_test_visible(false)
                                        .build())
                             .behavior(ListeningChart { theme.colors.outline_variant,
                                                        theme.colors.secondary,
                                                        theme.colors.on_secondary_container });
            chart =
                with_semantics(rstd::move(chart),
                               { .role = SemanticsRole::Image,
                                 .label = String::make("Listening minutes by day, Monday to Sunday"_str) });
            auto action = button({
                .label = String::make(expanded ? "Hide total"_str : "Show total"_str),
                .on_click =
                    [show_total, expanded] {
                        (void)show_total.set(!expanded);
                    },
                .variant = ButtonVariant::Text,
            });
            auto words =
                elements({ label("Listening time"_str, theme, TypographyRole::TitleLarge, scope.color) });
            words.push(
                expanded ? label("5 h 18 min this week"_str, theme, TypographyRole::BodyMedium, scope.color)
                         : label("Monday to Sunday"_str, theme, TypographyRole::BodyMedium, scope.color));
            words.push(rstd::move(action));
            auto summary = compose::Column { rstd::move(words) }.gap(6).style(
                NodeStyleBuilder {}.padding(16).hit_self(false).build());
            return compose::Column { rstd::move(chart), rstd::move(summary) }.style(
                NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
        },
    });
    return rstd::move(item).style(NodeStyleBuilder {}.width(width).build());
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
    const auto selected = checked.get();
    auto clickable = card({
        .on_click =
            [result] {
                (void)result.set("Collection opened"_str);
            },
        .variant = CardVariant::Elevated,
        .content = [theme](const CardContentScope &scope) -> Element {
            return caption("Open collection"_str, theme, scope.color);
        },
    });
    auto disabled = card({
        .on_click =
            [result] {
                (void)result.set("Archive opened"_str);
            },
        .enabled = false,
        .content = [theme](const CardContentScope &scope) -> Element {
            return caption("Archived collection"_str, theme, scope.color);
        },
    });
    auto toggle = toggleable_card({
        .checked = selected,
        .on_change =
            [checked, result](bool next) {
                (void)checked.set(next);
                (void)result.set(next ? "Weekly summary selected"_str
                                      : "Weekly summary cleared"_str);
            },
        .variant = CardVariant::Outlined,
        .content = [theme](const CardContentScope &scope) -> Element {
            return caption("Weekly summary"_str, theme, scope.color);
        },
    });
    auto interactions = group(width, elements({
                                         rstd::move(clickable).style(frame(card_width, 88)),
                                         rstd::move(disabled).style(frame(card_width, 88)),
                                         rstd::move(toggle).style(frame(card_width, 88)),
                                     }));
    auto interaction_demo =
        compose::Column { rstd::move(interactions),
                          label(result.get(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) }
            .gap(10);

    auto custom = listening_card(theme, width);
    return compose::Column { section("Variants"_str, rstd::move(variants), theme),
                             section("Interaction"_str, rstd::move(interaction_demo), theme),
                             section("Custom content"_str, rstd::move(custom), theme) }
        .gap(22);
}
} // namespace showcase
