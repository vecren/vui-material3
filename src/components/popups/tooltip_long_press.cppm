module vui.material3:components.popups.tooltip_long_press;
import vui.compose;

namespace vui::material3 {
auto bind_tooltip_long_press(UiSession &session, UiId anchor, NodeStateKey position, compose::Action<void(bool)> changed)
    -> compose::ComposeResult<compose::EffectLease>;
}
