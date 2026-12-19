export module vui.material3:components.popups.page_dialog;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class PageDialogPresentation { Centered,
                                    FillContent };

enum class DialogSizeMotion { None,
                              Height };

auto page_dialog_height_animation() -> compose::ContentSizeAnimation;
auto page_dialog_height_transform() -> compose::SizeTransform;

struct [[pmacro::derive("rstd::Clone")]] PageDialogOptions {
    PageDialogPresentation presentation { PageDialogPresentation::Centered };
    bool modal { true };
    PopupInputOptions input;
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
    // Only affects centered dialogs that wrap their content vertically.
    DialogSizeMotion size_motion { DialogSizeMotion::None };
};

// Leave the outer size_motion at None to synchronize the height with navigation.
auto page_dialog_navigation_options(const PageDialogOptions &dialog, Option<SpringSpec> predictive_pop = {})
    -> compose::NavDisplayOptions;

// Measure the app bar first so the scrollable body only gets the remaining height.
[[vui::compose]]
auto page_dialog_destination(Element app_bar, Element content, DialogSizeMotion size_motion = DialogSizeMotion::None) -> Element;

// Mount in a window_popup_host overlay for a window-wide scrim and modal input scope.
struct [[pmacro::derive("rstd::Clone")]] PageDialogArgs {
    Action<void(PopupCloseReason)> on_dismiss_request;
    PageDialogOptions options;
    compose::OptionalContent app_bar;
    compose::Content content;
};

[[vui::compose]]
auto page_dialog(PageDialogArgs args) -> Element;
}
