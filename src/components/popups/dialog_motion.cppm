module vui.material3:components.popups.dialog_motion;
import :styles.theme;

using namespace rstd::prelude;

namespace vui::material3 {
struct DialogPresentation {
    compose::State<bool> retained;
    compose::NodeRef visual;
    bool open;

    auto style() const -> NodeStyle { return { .opacity = 0, .hit_test_visible = open, .enabled = open }; }
};

[[vui::compose]]
auto remember_dialog_presentation(bool open) -> Option<DialogPresentation>;

[[vui::compose]]
auto animate_dialog(DialogPresentation presentation, bool scale_panel, compose::Element panel, Vec<compose::Element> overlays,
                    compose::Action<compose::ComposeResult<empty>(PopupCloseReason)> dismiss,
                    compose::PopupOptions options, source_location source) -> compose::Element;
}
