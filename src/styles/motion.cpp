module vui.material3;
import :styles.motion;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;

namespace vui::material3 {
namespace {
using namespace tokens::MotionTokens;

constexpr Serial ns_per_ms = 1'000'000;
constexpr Scalar fade_through_handoff = .35;
constexpr CubicBezier emphasized_accelerate { .3, 0, .8, .2 };
constexpr CubicBezier emphasized_decelerate { .1, .7, .1, 1 };
constexpr CubicBezierSegment emphasized_segments[] = {
    { { 0, 0 }, { .05, 0 }, { .133333, .06 }, { .166666, .4 } },
    { { .166666, .4 }, { .208333, .82 }, { .25, 1 }, { 1, 1 } },
};

auto unit(Scalar value) -> Scalar { return f64(1).min(f64(0).max(f64(value))).to_primitive(); }

auto mix(Scalar from, Scalar to, Scalar progress) -> Scalar { return from + (to - from) * progress; }
} // namespace

auto motion_easing(MotionEasing easing, Scalar progress) -> Scalar {
    progress = unit(progress);
    switch (easing) {
    case MotionEasing::Standard:
        return EasingStandardCubicBezier.sample(progress);
    case MotionEasing::StandardAccelerate:
        return EasingStandardAccelerateCubicBezier.sample(progress);
    case MotionEasing::StandardDecelerate:
        return EasingStandardDecelerateCubicBezier.sample(progress);
    case MotionEasing::Emphasized:
        return CubicBezierPath { slice<CubicBezierSegment>::from_array(emphasized_segments) }.sample(progress);
    case MotionEasing::EmphasizedAccelerate:
        return emphasized_accelerate.sample(progress);
    case MotionEasing::EmphasizedDecelerate:
        return emphasized_decelerate.sample(progress);
    case MotionEasing::Legacy:
        return EasingLegacyCubicBezier.sample(progress);
    case MotionEasing::LegacyAccelerate:
        return EasingLegacyAccelerateCubicBezier.sample(progress);
    case MotionEasing::LegacyDecelerate:
        return EasingLegacyDecelerateCubicBezier.sample(progress);
    case MotionEasing::Linear:
        return progress;
    }
    return progress;
}

auto MotionTransitionSpec::duration(bool appearing) const -> Serial {
    if (kind == MotionTransition::Fade)
        return Serial(appearing ? DurationMedium4 : DurationShort3) * ns_per_ms;
    return Serial(DurationLong1) * ns_per_ms;
}

auto MotionTransitionSpec::sample(bool appearing, Serial elapsed) const -> MotionTransitionSample {
    return at_progress(appearing, Scalar(elapsed) / Scalar(duration(appearing)));
}

auto MotionTransitionSpec::at_progress(bool appearing, Scalar progress) const -> MotionTransitionSample {
    if (kind == MotionTransition::Fade) {
        const auto easing = appearing ? MotionEasing::EmphasizedDecelerate : MotionEasing::EmphasizedAccelerate;
        const auto t = motion_easing(easing, progress);
        return { .opacity = appearing ? unit(t / .3) : 1 - t, .scale = appearing ? mix(.8, 1, t) : 1 };
    }

    const auto t = motion_easing(MotionEasing::Emphasized, progress);
    MotionTransitionSample value;
    value.opacity =
        appearing ? unit((t - fade_through_handoff) / (1 - fade_through_handoff)) : 1 - unit(t / fade_through_handoff);
    const auto distance = f64(0).max(f64(slide_distance)).to_primitive() * (appearing ? 1 - t : -t);
    switch (kind) {
    case MotionTransition::Fade:
        break;
    case MotionTransition::FadeThrough:
        if (appearing)
            value.scale = mix(.92, 1, t);
        break;
    case MotionTransition::SharedAxisX:
        value.offset.x = forward != right_to_left ? distance : -distance;
        break;
    case MotionTransition::SharedAxisY:
        value.offset.y = forward ? distance : -distance;
        break;
    case MotionTransition::SharedAxisZ:
        value.scale = appearing ? mix(forward ? .8 : 1.1, 1, t) : mix(1, forward ? 1.1 : .8, t);
        break;
    }
    return value;
}
} // namespace vui::material3
