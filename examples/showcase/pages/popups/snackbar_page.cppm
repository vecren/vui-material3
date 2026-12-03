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
    return Some(Completion{[last_result, dismissed, performed](SnackbarResult result) {
        (void)last_result.set(result == SnackbarResult::ActionPerformed ? performed : dismissed);
    }});
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto snackbar_page(const Theme &theme, Scalar width, SnackbarHostState host) -> Element {
    auto last_result = compose::state("No message completed"_str);
    auto show = button("Show message"_Str, ClickAction{[host, last_result] {
                           host.show({.message = "Changes saved"_Str}, feedback(last_result, "Message dismissed"_str));
                       }});
    auto archive = button("Archive item"_Str, ClickAction{[host, last_result] {
                              host.show({.message = "Item moved to the archive"_Str,
                                         .action_label = Some("Undo"_Str),
                                         .with_dismiss_action = true},
                                        feedback(last_result, "Item archived"_str, "Item restored"_str));
                          }},
                          {.variant = ButtonVariant::FilledTonal});
    auto queue = button("Queue messages"_Str, ClickAction{[host, last_result] {
                            host.show({.message = "First message"_Str, .with_dismiss_action = true},
                                      feedback(last_result, "First message dismissed"_str));
                            host.show({.message = "Two downloads are ready for offline use in your library"_Str,
                                       .action_label = Some("Open"_Str),
                                       .with_dismiss_action = true,
                                       .action_on_new_line = true,
                                       .duration = Some(SnackbarDuration::Long)},
                                      feedback(last_result, "Second message dismissed"_str, "Library opened"_str));
                            host.show({.message = "Third message"_Str, .with_dismiss_action = true},
                                      feedback(last_result, "Third message dismissed"_str));
                        }},
                        {.variant = ButtonVariant::Outlined});
    auto controls = native(width >= 470 ? LayoutKind::Row : LayoutKind::Column,
                           elements({rstd::move(show), rstd::move(archive), rstd::move(queue)}))
                        .gap(10);
    auto status = label(compose::read(last_result.value()).value(), theme, TypographyRole::BodyMedium,
                        theme.colors.on_surface_variant);
    return panel(compose::Column{rstd::move(controls), rstd::move(status)}.gap(16), theme, width, 16);
}
} // namespace showcase
