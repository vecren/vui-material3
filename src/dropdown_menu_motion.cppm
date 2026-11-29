module vui.material3:dropdown_menu_motion;
import :theme;

namespace vui::material3 {
[[vui::compose]]
auto animate_dropdown_menu(bool expanded, compose::Element menu, compose::PopupOptions options,
                           compose::Action<void(PopupCloseReason)> on_dismiss_request) -> compose::ComposeResult<compose::Element>;
}
