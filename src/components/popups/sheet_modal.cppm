export module vui.material3:components.popups.sheet_modal;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] SheetModalOptions {
    Option<NodeRef> initial_focus;
    Option<Color> scrim;
    EscapePolicy escape { EscapePolicy::RequestClose };
    OutsidePressPolicy outside_press { OutsidePressPolicy::RequestClose };
    // Window-space content owned by this sheet's modal input scope, outside the moving pane.
    Option<compose::Content> overlay_content;
    bool predictive_back { true };
};
}
