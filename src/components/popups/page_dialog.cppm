export module vui.material3:components.popups.page_dialog;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class PageDialogPresentation { Centered,
                                    FillContent };

struct [[pmacro::derive("rstd::Clone")]] PageDialogOptions {
    PageDialogPresentation presentation { PageDialogPresentation::Centered };
    bool modal { true };
    EscapePolicy escape { EscapePolicy::RequestClose };
    OutsidePressPolicy outside_press { OutsidePressPolicy::RequestClose };
    Option<NodeRef> initial_focus;
    // Placement within the popup host. The scrim still covers the host.
    Insets window_insets;
    // Padding inside the body; it does not inset the app bar.
    Insets content_insets;
    // Centered sizing only. Unset dimensions wrap content within the host and these limits.
    Option<Scalar> width, height, max_width, max_height;
    Option<Color> scrim, container_color;
    Option<ShapeSpec> shape;
    bool right_to_left {};
    Option<String> label;
    // Keep the call composed when setting open to false to play the exit animation.
    bool open { true };
};

struct [[pmacro::derive("rstd::Clone")]] PageDialogSlots {
    Element content;
    Option<Element> app_bar;
};

// Mount in a window_popup_host overlay for a window-wide scrim and modal input scope.
[[vui::compose]]
auto page_dialog(PageDialogSlots slots, Action<void(PopupCloseReason)> on_dismiss_request,
                 const PageDialogOptions &options = {}, source_location source = source_location::current()) -> Element;
}
