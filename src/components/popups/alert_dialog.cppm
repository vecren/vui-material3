module;
#include <rstd/enum.hpp>

export module vui.material3:components.popups.alert_dialog;
import :components.options;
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

struct [[pmacro::derive("rstd::Clone")]] AlertDialogSlots {
    Element confirm;
    Option<Element> dismiss;
    Option<DialogSlot> icon, title, text;
    // Mutually exclusive with text. The caller owns any scrolling.
    Option<DialogSlot> body;
    Option<Element> auxiliary_action;
    Vec<Element> overlays;
};

struct AlertDialogRequired {
    Element confirm;
    Action<void(PopupCloseReason)> on_dismiss_request;
};

class AlertDialogArg {
    RSTD_ENUM(AlertDialogArg,
              (Dismiss, (Element value;)), (Icon, (DialogSlot value;)), (Title, (DialogSlot value;)),
              (Text, (DialogSlot value;)), (Body, (DialogSlot value;)), (AuxiliaryAction, (Element value;)),
              (Overlays, (Vec<Element> value;)), (Width, (Scalar value;)), (InitialFocus, (NodeRef value;)),
              (FitWidth, (bool value;)), (RightToLeft, (bool value;)), (Open, (bool value;)))

    AlertDialogArg(option::RightToLeftArg option) : AlertDialogArg(RightToLeft(option.value)) {}
};

namespace alert_dialog_option {
inline constexpr detail::ValueKeyword<AlertDialogArg, Element> dismiss { AlertDialogArg::Dismiss<Element> };
inline constexpr detail::SlotKeyword<AlertDialogArg, const DialogContentStyle &> icon { AlertDialogArg::Icon<DialogSlot> };
inline constexpr detail::SlotKeyword<AlertDialogArg, const DialogContentStyle &> title { AlertDialogArg::Title<DialogSlot> };
inline constexpr detail::SlotKeyword<AlertDialogArg, const DialogContentStyle &> text { AlertDialogArg::Text<DialogSlot> };
inline constexpr detail::SlotKeyword<AlertDialogArg, const DialogContentStyle &> body { AlertDialogArg::Body<DialogSlot> };
inline constexpr detail::ValueKeyword<AlertDialogArg, Element> auxiliary_action { AlertDialogArg::AuxiliaryAction<Element> };
inline constexpr detail::ValueKeyword<AlertDialogArg, Vec<Element>> overlays { AlertDialogArg::Overlays<Vec<Element>> };
inline constexpr detail::ValueKeyword<AlertDialogArg, Scalar> width { AlertDialogArg::Width<Scalar> };
inline constexpr detail::ValueKeyword<AlertDialogArg, NodeRef> initial_focus { AlertDialogArg::InitialFocus<NodeRef> };
inline constexpr detail::ValueKeyword<AlertDialogArg, bool> fit_width { AlertDialogArg::FitWidth<bool> };
inline constexpr detail::ValueKeyword<AlertDialogArg, bool> open { AlertDialogArg::Open<bool> };
}

auto alert_dialog(AlertDialogRequired required, rstd::initializer_list<AlertDialogArg> arguments = {},
                  source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto basic_alert_dialog(Element content, Action<void(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto basic_alert_dialog(Element content, Action<ComposeResult<empty>(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto alert_dialog(AlertDialogSlots slots, Action<void(PopupCloseReason)> on_dismiss_request,
                  const DialogOptions &options = {}, source_location source = source_location::current()) -> Element;
} // namespace vui::material3
