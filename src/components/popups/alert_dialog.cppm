export module vui.material3:components.popups.alert_dialog;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct AlertDialogLayout {
    Insets padding { 24, 24, 24, 24 };
    Insets header_padding, body_padding, actions_padding;
    Scalar header_spacing { 16 }, body_spacing { 24 };
    bool center_title {};
};

struct [[pmacro::derive("rstd::Clone")]] DialogOptions {
    EscapePolicy escape { EscapePolicy::RequestClose };
    OutsidePressPolicy outside_press { OutsidePressPolicy::RequestClose };
    Option<NodeRef> initial_focus;
    Option<Scalar> width;
    Option<Color> scrim;
    bool right_to_left {};
    Option<ShapeSpec> shape;
    Option<Color> container_color, icon_color, title_color, text_color;
    Scalar tonal_elevation {};
    AlertDialogLayout layout;
    Scalar shadow_elevation {};
    // With no explicit width, measure the pane's preferred width before wrapping its contents.
    bool fit_width {};
    // Keep the call composed when setting open to false to play the exit animation.
    bool open { true };
};

struct DialogContentStyle {
    Color color;
    TextFormatValue text;
    Scalar icon_size;
};
using DialogSlot = compose::ContentFor<const DialogContentStyle &>;

struct [[pmacro::derive("rstd::Clone")]] BasicAlertDialogArgs {
    Action<ComposeResult<empty>(PopupCloseReason)> on_dismiss_request;
    DialogOptions options;
    compose::Content content;
};

[[vui::compose]]
auto basic_alert_dialog(BasicAlertDialogArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] AlertDialogArgs {
    Action<ComposeResult<empty>(PopupCloseReason)> on_dismiss_request;
    DialogOptions options;
    Vec<Element> overlays;
    compose::OptionalContentFor<const DialogContentStyle &> icon;
    compose::OptionalContentFor<const DialogContentStyle &> title;
    // Text scrolls automatically. Custom content handles its own scrolling.
    compose::OptionalContentFor<const DialogContentStyle &> text;
    compose::OptionalContentFor<const DialogContentStyle &> content;
    compose::OptionalContent auxiliary_action;
    compose::OptionalContent dismiss_button;
    compose::Content confirm_button;
};

[[vui::compose]]
auto alert_dialog(AlertDialogArgs args) -> Element;
} // namespace vui::material3

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::alert_dialog>;
