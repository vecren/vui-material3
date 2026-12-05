export module vui.material3:styles.motion;
import vui;

export namespace vui::material3 {
enum class MotionEasing {
    Linear,
    Standard,
    StandardAccelerate,
    StandardDecelerate,
    Emphasized,
    EmphasizedAccelerate,
    EmphasizedDecelerate,
    Legacy,
    LegacyAccelerate,
    LegacyDecelerate,
};

auto motion_easing(MotionEasing easing, Scalar progress) -> Scalar;

enum class MotionTransition { Fade,
                              FadeThrough,
                              SharedAxisX,
                              SharedAxisY,
                              SharedAxisZ };

struct MotionTransitionSample {
    Point offset;
    Scalar opacity { 1 }, scale { 1 };
};

struct MotionTransitionSpec {
    MotionTransition kind { MotionTransition::Fade };
    bool forward { true }, right_to_left {};
    Scalar slide_distance { 30 };

    auto duration(bool appearing) const -> Serial;
    auto sample(bool appearing, Serial elapsed) const -> MotionTransitionSample;
    auto at_progress(bool appearing, Scalar progress) const -> MotionTransitionSample;
};
} // namespace vui::material3
