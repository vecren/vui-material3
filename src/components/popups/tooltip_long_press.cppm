module vui.material3:components.popups.tooltip_long_press;
import vui.compose;

namespace vui::material3 {
enum class TooltipHold { Started,
                         Released,
                         Cancelled };

auto bind_tooltip_long_press(UiSession &session, UiId anchor, NodeStateKey position, compose::Action<void(TooltipHold)> changed)
    -> compose::ComposeResult<compose::EffectLease>;
}
