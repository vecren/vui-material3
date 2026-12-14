module vui.material3;
import :styles.navigation_transitions;

using namespace rstd::prelude;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace compose;

constexpr Serial fade_out_duration = 90'000'000, fade_in_duration = 210'000'000;
constexpr Serial axis_fade_delay = 50'000'000, axis_fade_duration = 90'000'000;
constexpr Scalar initial_scale = .8, target_scale = 1.05, scale_threshold = .002;
constexpr Scalar slide_fraction = .2, slide_threshold = 1;

auto remaining(Serial elapsed) -> Scalar {
    static const auto spring = SpringSpec { 400, 1 }.make({ 1 }, 0);
    return spring.sample(elapsed).value;
}

// The critically damped spring starts at rest, so its remaining distance decreases monotonically.
auto spring_duration(Scalar distance, Scalar threshold) -> Serial {
    if (distance <= threshold)
        return 0;
    Serial low {}, high = 1'000'000;
    while (remaining(high) * distance > threshold)
        high *= 2;
    while (high - low > 1) {
        const auto mid = (low + high) / 2;
        if (remaining(mid) * distance > threshold)
            low = mid;
        else
            high = mid;
    }
    return high;
}

auto elapsed_ns(const TransitionSample &sample, Serial duration) -> Serial {
    return Serial(max(Scalar(0), min(Scalar(1), sample.progress)) * Scalar(duration) + .5);
}

auto linear(Serial elapsed, Serial delay, Serial duration) -> Scalar {
    return elapsed <= delay ? 0 : min(Scalar(1), Scalar(elapsed - delay) / Scalar(duration));
}

auto scale_about_center(Size size, Scalar scale) -> Transform {
    return { .a = scale, .d = scale, .tx = size.width * (1 - scale) / 2, .ty = size.height * (1 - scale) / 2 };
}

auto axis_duration(Size incoming, Size outgoing) -> Serial {
    return max(axis_fade_delay + axis_fade_duration,
               spring_duration(max(incoming.width, outgoing.width) * slide_fraction, slide_threshold));
}

auto horizontal_shared_axis(bool back) -> TimedTransition {
    const auto sample = [back](const TransitionSample &frame) -> TransitionFrame {
        const auto duration = frame.duration_ns ? frame.duration_ns : axis_duration(frame.incoming_size, frame.outgoing_size);
        const auto elapsed = elapsed_ns(frame, duration);
        const auto alpha = linear(elapsed, axis_fade_delay, axis_fade_duration);
        const auto rest = elapsed >= duration ? 0 : remaining(elapsed);
        const auto slide = [&](Scalar width, bool entering) -> Transform {
            const auto distance = width * slide_fraction;
            const auto offset = rest * distance;
            const auto left = offset <= slide_threshold ? 0 : offset;
            return { .tx = (back ? -1 : 1) * (entering ? left : left - distance) };
        };
        return { { slide(frame.incoming_size.width, true), alpha },
                 { slide(frame.outgoing_size.width, false), 1 - alpha } };
    };
    return { { sample, back ? LayerOrder::OutgoingAbove : LayerOrder::IncomingAbove }, 0, axis_duration };
}
} // namespace

auto fade_through_navigation_transition() -> compose::TimedTransition {
    static const auto duration = max(fade_out_duration + fade_in_duration,
                                     spring_duration(max(1 - initial_scale, target_scale - 1), scale_threshold));
    const auto sample = [](const TransitionSample &frame) -> TransitionFrame {
        const auto elapsed = elapsed_ns(frame, frame.duration_ns ? frame.duration_ns : duration);
        const auto rest = remaining(elapsed);
        const auto scale = [&](Scalar from, Scalar to) {
            const auto delta = (to - from) * rest;
            return f64(delta).abs().to_primitive() <= scale_threshold ? to : to - delta;
        };
        return { { scale_about_center(frame.incoming_size, scale(initial_scale, 1)),
                   linear(elapsed, fade_out_duration, fade_in_duration) },
                 { scale_about_center(frame.outgoing_size, scale(1, target_scale)),
                   1 - linear(elapsed, 0, fade_out_duration) } };
    };
    return { { sample }, duration };
}

auto horizontal_shared_axis_forward_transition() -> compose::TimedTransition { return horizontal_shared_axis(false); }
auto horizontal_shared_axis_backward_transition() -> compose::TimedTransition { return horizontal_shared_axis(true); }
} // namespace vui::material3
