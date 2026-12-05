module vui.material3:components.navigation.navigation_drawer_swipe;
import :components.navigation.navigation_drawer;

using namespace rstd::prelude;

namespace vui::material3 {
struct DrawerDrag {
    compose::State<bool> preview;
    MotionId motion;
    Scalar width, travel {};
    bool ready {}, dragging {}, from_open {}, moved {}, previewing {};
    UiSession *session {};
    Option<Scalar> back_progress;

    auto progress() const -> Scalar;
};

auto drawer_swipe(compose::Element element, Option<compose::NodeRef> viewport, Scalar edge_width, bool right_to_left,
                  bool enabled, ClickAction request, rstd::rc::Rc<DrawerDrag> drag) -> compose::Element;
}
