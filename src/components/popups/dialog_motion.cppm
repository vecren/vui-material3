module vui.material3:components.popups.dialog_motion;
import :styles.theme;

using namespace rstd::prelude;

namespace vui::material3 {
[[vui::compose]]
auto animate_dialog(bool open, bool scale_panel, compose::Element panel, Vec<compose::Element> overlays,
                    compose::Action<compose::ComposeResult<empty>(PopupCloseReason)> dismiss,
                    compose::PopupOptions options, source_location source) -> compose::Element;
}
