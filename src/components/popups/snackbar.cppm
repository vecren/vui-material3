export module vui.material3:components.popups.snackbar;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
using SnackbarId = Serial;
enum class SnackbarDuration { Short,
                              Long,
                              Indefinite };
enum class SnackbarResult { Dismissed,
                            ActionPerformed };
enum class SnackbarWidth { Fill,
                           FitContent };
using SnackbarActionContent = ContentFor<Element, SnackbarId, Action<void()>>;

struct [[pmacro::derive("rstd::Clone")]] SnackbarRequest {
    String message;
    Option<String> action_label;
    bool with_dismiss_action {}, action_on_new_line {};
    Option<SnackbarDuration> duration;
    // When present, resolves the message in the displayed Snackbar's composition instead of using message.
    compose::OptionalAction<String(const compose::LocaleContext &)> message_content;
    // Overrides the nominal duration before the host applies its accessibility timeout policy.
    Option<Serial> timeout_ns;
    // Receives a working default button, the current ID, and its completion action for custom content.
    compose::OptionalContentFor<Element, SnackbarId, Action<void()>> action_content;
    compose::OptionalAction<String(const compose::LocaleContext &)> action_label_content;

    auto has_action() const -> bool { return action_label.is_some() || action_label_content.is_some(); }
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarData {
    SnackbarId id;
    SnackbarRequest request;
    Action<void()> perform_action, dismiss;
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarOptions {
    bool action_on_new_line {}, right_to_left {};
    Option<Color> container_color, content_color, action_color, dismiss_color;
    Option<ShapeSpec> shape;
    SnackbarWidth width { SnackbarWidth::Fill };
    Scalar minimum_width {}, maximum_width { 600 };
    Option<TextFormatValue> message_format;
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarArgs {
    SnackbarOptions options;
    compose::OptionalContent action;
    compose::OptionalContent dismiss;
    compose::Content content;
};

[[vui::compose]]
auto snackbar(SnackbarArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] SnackbarMessageArgs {
    SnackbarData data;
    SnackbarOptions options;
};

[[vui::compose]]
auto snackbar_message(SnackbarMessageArgs args) -> Element;
}
