export module vui.material3.showcase:pages.popups.snackbar_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
using Completion = Action<void(SnackbarResult)>;

auto feedback(State<ref<str>> last_result, ref<str> dismissed, ref<str> performed = "Action performed"_str)
    -> Option<Completion> {
    return Some(Completion { [last_result, dismissed, performed](SnackbarResult result) {
        (void)last_result.set(result == SnackbarResult::ActionPerformed ? performed : dismissed);
    } });
}
[[vui::compose]]
auto latest_messages(const Theme &theme, Scalar width) -> Element {
    const auto saved =
        remember<SnackbarHostState>([] {
            return SnackbarHostState { SnackbarPresentation::ReplaceTransient };
        });
    const auto host = *require(saved.get());
    const auto pinned = compose::state(false);
    const auto attempt = compose::state(Serial(0));
    const auto result = compose::state("No message completed"_str);
    auto pause = button(
        "Pause sync"_Str,
        ClickAction { [host, pinned, result] {
            host.show(
                { .message = "Sync paused"_Str,
                  .action_label = Some("Resume sync"_Str),
                  .with_dismiss_action = true,
                  .duration = Some(SnackbarDuration::Indefinite),
                  .action_content = Some(SnackbarActionContent { [](Element, SnackbarId, Action<void()> complete) {
                      return button("Resume sync"_Str, rstd::move(complete), { .variant = ButtonVariant::FilledTonal });
                  } }) },
                Some(Completion { [pinned, result](SnackbarResult completion) {
                    (void)pinned.set(false);
                    (void)result.set(completion == SnackbarResult::ActionPerformed ? "Sync resumed"_str
                                                                                   : "Pause notice dismissed"_str);
                } }));
            (void)pinned.set(true);
        } },
        { .enabled = !compose::read(pinned.value()).value() });
    auto retry = button("Queue retry"_Str, ClickAction { [host, attempt, result] {
                            Serial next {};
                            if (!attempt.update([&next](Serial number) {
                                    return next = number + 1;
                                }))
                                return;
                            host.show({ .message = rstd::format("Retry {} queued", next),
                                        .with_dismiss_action = true,
                                        .timeout_ns = Some(Serial(2'500'000'000)) },
                                      feedback(result, "Retry notice dismissed"_str));
                        } },
                        { .variant = ButtonVariant::Outlined });
    auto controls =
        flow_row(elements({ rstd::move(pause), rstd::move(retry) }), { .column_spacing = 10, .row_spacing = 8 });
    auto stage =
        compose::Stack {
            snackbar_host(host).style(
                NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::End).hit_self(false).build())
        }
            .style(NodeStyleBuilder {}
                       .width(width - 32)
                       .height(88)
                       .radius(12)
                       .background(theme.colors.surface_container_low)
                       .hit_self(false)
                       .build());
    return panel(
        compose::Column {
            label("Latest message"_str, theme, TypographyRole::TitleMedium),
            rstd::move(controls),
            rstd::move(stage),
            label(compose::read(result.value()).value(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
        }
            .gap(12),
        theme,
        width,
        16);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto snackbar_page(const Theme &theme, Scalar width, SnackbarHostState host) -> Element {
    auto last_result = compose::state("No message completed"_str);
    auto show = button("Show message"_Str, ClickAction { [host, last_result] {
                           host.show({ .message = "Changes saved"_Str }, feedback(last_result, "Message dismissed"_str));
                       } });
    auto archive = button("Archive item"_Str, ClickAction { [host, last_result] {
                              host.show({ .message = "Item moved to the archive"_Str,
                                          .action_label = Some("Undo"_Str),
                                          .with_dismiss_action = true },
                                        feedback(last_result, "Item archived"_str, "Item restored"_str));
                          } },
                          { .variant = ButtonVariant::FilledTonal });
    auto queue = button("Queue messages"_Str, ClickAction { [host, last_result] {
                            host.show({ .message = "First message"_Str, .with_dismiss_action = true },
                                      feedback(last_result, "First message dismissed"_str));
                            host.show({ .message = "Two downloads are ready for offline use in your library"_Str,
                                        .action_label = Some("Open"_Str),
                                        .with_dismiss_action = true,
                                        .action_on_new_line = true,
                                        .duration = Some(SnackbarDuration::Long) },
                                      feedback(last_result, "Second message dismissed"_str, "Library opened"_str));
                            host.show({ .message = "Third message"_Str, .with_dismiss_action = true },
                                      feedback(last_result, "Third message dismissed"_str));
                        } },
                        { .variant = ButtonVariant::Outlined });
    auto controls = native(width >= 470 ? LayoutKind::Row : LayoutKind::Column,
                           elements({ rstd::move(show), rstd::move(archive), rstd::move(queue) }))
                        .gap(10);
    auto status = label(compose::read(last_result.value()).value(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant);
    return compose::Column { panel(compose::Column { rstd::move(controls), rstd::move(status) }.gap(16), theme, width, 16),
                             latest_messages(theme, width) }
        .gap(16);
}
} // namespace showcase
