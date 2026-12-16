module vui.material3:components.popups.sheet_motion;
import :components.popups.sheet_modal;

using namespace rstd::prelude;
using rstd::rc::Rc;
using vui::compose::Action;
using vui::compose::Element;

namespace vui::material3 {
struct SheetMotionFrame {
    Scalar value {};
    SpringTransition spring;
    bool dragging {};
    Serial time {};
    UiSession *session {};
    UiId stage, scrim;
    MotionId driver;
    Option<Scalar> back_from;
    Scalar back_to {};

    struct ScrimFade {
        Scalar from, target;
        Serial since {};
        auto running(Serial now) const -> bool;
        auto sample(Serial now) const -> Scalar;
        auto retarget(Scalar opacity, Serial now) -> bool;
    };
    Option<ScrimFade> scrim_fade;

    auto scrim_opacity() const -> Scalar;
    auto publish(Scalar amount) -> Result<empty, UiError>;
    auto drag_to(Scalar amount, Option<Scalar> scrim_target = {}) -> Result<empty, UiError>;
    auto end_drag() -> Result<empty, UiError>;
};

struct SheetTransition {
    Rc<SheetMotionFrame> frame;
    compose::State<bool> retained;
    bool visible;
    Scalar target;
    MotionRole motion;

    auto clone() const -> SheetTransition { return { frame.clone(), retained, visible, target, motion }; }
    auto stage_style(bool modal) const -> NodeStyle;
};

[[vui::compose]]
auto sheet_transition(Scalar target, bool enter_from_hidden, compose::ContentFor<const SheetTransition &> render,
                      source_location source, MotionRole hide_motion = MotionRole::FastEffects) -> Element;
auto with_sheet_motion(Element stage, const SheetTransition &transition, MotionScheme scheme,
                       bool independent_scrim = false) -> Element;

[[vui::compose]]
auto modal_sheet_overlay(Element stage, const SheetTransition &transition, Action<void(PopupCloseReason)> dismiss,
                         const SheetModalOptions &options, source_location source, bool independent_scrim = false,
                         Option<Action<Scalar()>> back_target = {})
    -> Element;
}
