export module vui.material3:components.popups.snackbar;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
using SnackbarId = Serial;
enum class SnackbarDuration { Short, Long, Indefinite };
enum class SnackbarResult { Dismissed, ActionPerformed };

struct [[pmacro::derive("rstd::Clone")]] SnackbarRequest {
    String message;
    Option<String> action_label;
    bool with_dismiss_action{}, action_on_new_line{};
    Option<SnackbarDuration> duration;
    // When present, resolves the message in the displayed Snackbar's composition instead of using message.
    Option<Action<String()>> message_content;
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarData {
    SnackbarId id;
    SnackbarRequest request;
    Action<void()> perform_action, dismiss;
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarSlots {
    Element content;
    Option<Element> action, dismiss;
};

struct SnackbarOptions {
    bool action_on_new_line{}, right_to_left{};
    Option<Color> container_color, content_color, action_color, dismiss_color;
    Option<ShapeSpec> shape;
};

[[vui::compose]]
auto snackbar(SnackbarSlots slots, SnackbarOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto snackbar(const SnackbarData &data, SnackbarOptions options = {},
              source_location source = source_location::current()) -> Element;
}
