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
    auto anchor = button({
        .label = String::make(title),
        .on_click = [feedback, title] {
            (void)feedback.set(title);
        },
        .variant = ButtonVariant::Outlined,
    });
    return tooltip_box({
        .anchor = rstd::move(anchor),
        .options = { .placement = placement },
        .content = [title](const TooltipScope &) -> Element {
            return plain_tooltip({ .label = String::make(title) });
        },
    });
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto tooltip_page(const Theme &theme, Scalar width) -> Element {
    auto favorite = compose::state(false);
    auto feedback = compose::state("Choose a placement"_str);
    const auto saved = favorite.get();
    const auto favorite_label = saved ? "Remove from favorites"_str : "Add to favorites"_str;
    auto favorite_button =
        icon_button({
            .label = String::make(favorite_label),
            .on_click = [favorite, saved] {
                (void)favorite.set(!saved);
            },
            .content = [saved](const ButtonContentScope &scope) {
                return symbol(symbols::favorite(), scope.icon_size, scope.color, saved ? 1 : 0).unwrap();
            },
        });
    auto plain = tooltip_box({
                                 .anchor = rstd::move(favorite_button),
                                 .content = [favorite_label](const TooltipScope &) -> Element {
                                     return plain_tooltip({ .label = String::make(favorite_label) });
                                 },
                             })
                     .modifier(Modifier {}.background(theme.colors.surface_container_high, 12).padding(8));
    auto plain_row =
        compose::Row {
            rstd::move(plain),
            center_in_row(
                label("Hover, focus, or touch and hold"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant))
        }
            .gap(8);
    auto unavailable =
        button({
            .label = "Install update"_Str,
            .on_click = [] {},
            .enabled = false,
            .variant = ButtonVariant::Outlined,
        });
    auto disabled =
        tooltip_box({
            .anchor = rstd::move(unavailable),
            .options = { .passive_hover = true },
            .content = [](const TooltipScope &) -> Element {
                return plain_tooltip({ .label = "Connect to Wi-Fi to install updates"_Str });
            },
        });

    auto details_seen = compose::state(false);
    auto details = button({
        .label = "Offline files"_Str,
        .on_click = [details_seen] {
            (void)details_seen.set(true);
        },
        .variant = ButtonVariant::FilledTonal,
    });
    auto rich = tooltip_box({
        .anchor = rstd::move(details),
        .options = { .placement = TooltipPlacement::Below, .interactive = true },
        .content = [theme, details_seen](const TooltipScope &scope) -> Element {
            return rich_tooltip({
                .title =
                    [theme] {
                        return label("Storage details"_str, theme, TypographyRole::TitleSmall, theme.colors.on_surface_variant);
                    },
                .action =
                    [dismiss = scope.dismiss, details_seen] {
                        return button({
                            .label = "Got it"_Str,
                            .on_click =
                                [dismiss, details_seen] {
                                    (void)details_seen.set(true);
                                    dismiss();
                                },
                            .variant = ButtonVariant::Text,
                        });
                    },
                .content =
                    [theme] {
                        return label("Downloads are available offline and count toward your storage limit."_str,
                                     theme,
                                     TypographyRole::BodyMedium,
                                     theme.colors.on_surface_variant);
                    },
            });
        },
    });
    auto rich_row =
        compose::Row {
            rstd::move(rich),
            center_in_row(label(details_seen.get() ? "Details reviewed"_str : "Storage"_str,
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
        compose::Column { rstd::move(controls), label(feedback.get(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) }
            .gap(8);
    return compose::Column { sample("Plain"_str, rstd::move(plain_row), theme, width),
                             sample("Rich"_str, rstd::move(rich_row), theme, width),
                             sample("Disabled action"_str, rstd::move(disabled), theme, width),
                             sample("Placement"_str, rstd::move(placement), theme, width) }
        .gap(18);
}
} // namespace showcase
