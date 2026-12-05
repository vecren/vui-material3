module vui.material3:components.navigation.navigation_drawer_swipe;
import :components.navigation.navigation_drawer;

using namespace rstd::prelude;

namespace vui::material3 {
struct DrawerSwipeReadiness {
    bool ready{};
};

auto drawer_swipe(compose::Element element, Option<compose::NodeRef> viewport, Scalar edge_width, bool right_to_left,
                  ClickAction request, rstd::rc::Rc<DrawerSwipeReadiness> readiness = {}) -> compose::Element;
}
