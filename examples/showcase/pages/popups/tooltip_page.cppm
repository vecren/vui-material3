export module vui.material3.showcase:pages.popups.tooltip_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
auto sample(ref<str> title, Element content, const Theme &theme, Scalar width) -> Element {
    return compose::Column { label(title, theme, TypographyRole::TitleMedium),
                             panel(rstd::move(content), theme, width, 16) }
        .gap(8);
}

[[vui::compose]]
auto positioned_tooltip(ref<str> title, TooltipPlacement placement, State<ref<str>> feedback) -> Element {
    auto anchor = button(String::make(title), ClickAction { [feedback, title] {
                             (void)feedback.set(title);
                         } },
                         { .variant = ButtonVariant::Outlined });
    return tooltip_box(rstd::move(anchor), TooltipContent { [title] [[vui::compose]] (const TooltipScope &) -> Element {
                           return plain_tooltip(String::make(title));
                       } },
                       { .placement = placement });
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto tooltip_page(const Theme &theme, Scalar width) -> Element {
    auto favorite = compose::state(false);
    auto feedback = compose::state("Choose a placement"_str);
    const auto saved = compose::read(favorite.value()).value();
    const auto favorite_label = saved ? "Remove from favorites"_str : "Add to favorites"_str;
    auto favorite_button =
        icon_button(String::make(favorite_label), ButtonSlot { [saved](const ButtonContentScope &scope) {
                        return symbol(symbols::favorite(), scope.icon_size, scope.color, saved ? 1 : 0).unwrap();
                    } },
                    ClickAction { [favorite, saved] {
                        (void)favorite.set(!saved);
                    } });
    auto plain = tooltip_box(rstd::move(favorite_button),
                             TooltipContent { [favorite_label] [[vui::compose]] (const TooltipScope &) -> Element {
                                 return plain_tooltip(String::make(favorite_label));
                             } })
                     .modifier(Modifier {}.background(theme.colors.surface_container_high, 12).padding(8));
    auto plain_row = compose::Row { rstd::move(plain),
                                    center_in_row(label("Hover, focus, or touch and hold"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant)) }
                         .gap(8);
    auto unavailable =
        button("Install update"_Str, ClickAction { [] {} }, { .variant = ButtonVariant::Outlined, .enabled = false });
    auto disabled =
        tooltip_box(rstd::move(unavailable), TooltipContent { [] [[vui::compose]] (const TooltipScope &) -> Element {
                        return plain_tooltip("Connect to Wi-Fi to install updates"_Str);
                    } },
                    { .passive_hover = true });

    auto details_seen = compose::state(false);
    auto details = button("Offline files"_Str, ClickAction { [details_seen] {
                              (void)details_seen.set(true);
                          } },
                          { .variant = ButtonVariant::FilledTonal });
    auto rich = tooltip_box(
        rstd::move(details),
        TooltipContent { [theme, details_seen] [[vui::compose]] (const TooltipScope &scope) -> Element {
            auto action = button("Got it"_Str, ClickAction { [dismiss = scope.dismiss, details_seen] {
                                     (void)details_seen.set(true);
                                     dismiss();
                                 } },
                                 { .variant = ButtonVariant::Text });
            return rich_tooltip(
                { .content = label("Downloads are available offline and count toward your storage limit."_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
                  .title = Some(
                      label("Storage details"_str, theme, TypographyRole::TitleSmall, theme.colors.on_surface_variant)),
                  .action = Some(rstd::move(action)) });
        } },
        { .placement = TooltipPlacement::Below, .interactive = true });
    auto rich_row =
        compose::Row {
            rstd::move(rich),
            center_in_row(label(compose::read(details_seen.value()).value() ? "Details reviewed"_str : "Storage"_str,
                                theme,
                                TypographyRole::BodyMedium,
                                theme.colors.on_surface_variant))
        }
            .gap(12);

    auto above = positioned_tooltip("Above"_str, TooltipPlacement::Above, feedback);
    auto below = positioned_tooltip("Below"_str, TooltipPlacement::Below, feedback);
    auto end = positioned_tooltip("End"_str, TooltipPlacement::End, feedback);
    auto controls = native(width >= 390 ? LayoutKind::Row : LayoutKind::Column,
                           elements({ rstd::move(above), rstd::move(below), rstd::move(end) }))
                        .gap(8);
    auto placement =
        compose::Column { rstd::move(controls), label(compose::read(feedback.value()).value(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) }
            .gap(8);
    return compose::Column { sample("Plain"_str, rstd::move(plain_row), theme, width),
                             sample("Rich"_str, rstd::move(rich_row), theme, width),
                             sample("Disabled action"_str, rstd::move(disabled), theme, width),
                             sample("Placement"_str, rstd::move(placement), theme, width) }
        .gap(18);
}
} // namespace showcase
