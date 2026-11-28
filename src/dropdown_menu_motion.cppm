module vui.material3:dropdown_menu_motion;
import :theme;

using rstd::prelude::source_location;

namespace vui::material3 {
auto animate_dropdown_menu(bool expanded, compose::Element menu, compose::PopupOptions options,
                           compose::Action<void(PopupCloseReason)> on_dismiss_request,
                           source_location source) -> compose::Element;
}
