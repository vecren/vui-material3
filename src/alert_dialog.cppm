export module vui.material3:alert_dialog;
import :theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct DialogOptions {
    EscapePolicy escape{EscapePolicy::RequestClose};
    OutsidePressPolicy outside_press{OutsidePressPolicy::RequestClose};
    Option<NodeRef> initial_focus;
    Option<Scalar> width;
    Option<Color> scrim;
    bool right_to_left{};
    Option<ShapeSpec> shape;
    Option<Color> container_color, icon_color, title_color, text_color;
    Scalar tonal_elevation{};
};

struct DialogContentStyle {
    Color color;
    TextFormat text;
    Scalar icon_size;
};
using DialogSlot = Action<Element(const DialogContentStyle &)>;

struct AlertDialogSlots {
    Element confirm;
    Option<Element> dismiss;
    Option<DialogSlot> icon, title, text;
};

auto basic_alert_dialog(Element content, Action<void(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto alert_dialog(AlertDialogSlots slots, Action<void(PopupCloseReason)> on_dismiss_request,
                  const DialogOptions &options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
} // namespace vui::material3
