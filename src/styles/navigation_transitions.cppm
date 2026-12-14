export module vui.material3:styles.navigation_transitions;
import vui.compose;

export namespace vui::material3 {
auto fade_through_navigation_transition() -> compose::TimedTransition;
auto horizontal_shared_axis_forward_transition() -> compose::TimedTransition;
auto horizontal_shared_axis_backward_transition() -> compose::TimedTransition;
} // namespace vui::material3
