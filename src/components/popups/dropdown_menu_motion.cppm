module vui.material3:components.popups.dropdown_menu_motion;
import :styles.theme;

namespace vui::material3 {
[[vui::compose]]
auto animate_dropdown_menu(bool expanded, compose::Element menu, compose::PopupOptions options,
                           compose::Action<void(PopupCloseReason)> on_dismiss_request)
    -> compose::ComposeResult<compose::Element>;
}
