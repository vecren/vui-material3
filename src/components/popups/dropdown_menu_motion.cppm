module vui.material3:components.popups.dropdown_menu_motion;
import :styles.theme;

using namespace rstd::prelude;

namespace vui::material3 {
[[vui::compose]]
auto animate_dropdown_menu(bool expanded, compose::Element menu, Vec<compose::Element> overlays,
                           compose::PopupOptions options, compose::Action<void(PopupCloseReason)> on_dismiss_request,
                           source_location source) -> compose::Element;
}
