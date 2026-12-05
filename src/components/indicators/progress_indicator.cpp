module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.indicators.progress_indicator;
import :l10n.messages;
import :styles.theme;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using namespace tokens;

constexpr Scalar turn = 6.2831853071795864769;
constexpr Scalar tangent_control = .5522847498307934;
constexpr Serial linear_period = 1'750'000'000;
constexpr Serial disjoint_period = 1'800'000'000;
constexpr Serial disjoint_static_phase = 1'350'000'000;
constexpr Serial ring_period = 6'000'000'000;
constexpr Serial wave_period = 1'000'000'000;
constexpr Serial clock_period = 42'000'000'000;
constexpr unsigned max_wave_cycles = 64;
constexpr unsigned max_curve_steps = 512;

auto unit(Scalar value) -> Scalar { return max(0., min(value, 1.)); }
auto normalized_buffer(Option<ProgressBuffer> buffer) -> Option<ProgressBuffer> {
    if (!buffer || !finite(buffer->begin) || !finite(buffer->end) || !buffer->color.valid() || buffer->color.a == 0)
        return None();
    buffer->begin = unit(buffer->begin);
    buffer->end = unit(buffer->end);
    return buffer->begin < buffer->end ? buffer : Option<ProgressBuffer>{};
}

auto shifted(Point point, Point direction, Scalar amount) -> Point {
    return {point.x + direction.x * amount, point.y + direction.y * amount};
}

struct ProgressStyle {
    Scalar thickness, gap, stop, amplitude, wavelength;
    Color color, track, stop_color;
    bool circular, wavy, mirror;
    LinearProgressMotion linear_motion;
    friend auto operator==(const ProgressStyle &, const ProgressStyle &) -> bool = default;
};

struct ProgressPose {
    ProgressStyle style;
    Option<Scalar> progress;
    Option<ProgressBuffer> buffer;
    Scalar amplitude{};
    Serial elapsed{};
};

struct Segment {
    Scalar begin, end;
    auto nonempty() const -> bool { return end > begin; }
};

struct CurvePoint {
    Point center, tangent;
    auto normal() const -> Point { return {-tangent.y, tangent.x}; }
};

struct Centerline {
    Point origin;
    Scalar amplitude, frequency, phase;
    Scalar ring_radius{}, rotation{};

    auto at(Scalar position) const -> CurvePoint {
        const auto wave = frequency * position - phase;
        if (ring_radius == 0) {
            // Each half-wave follows the quadratic used by the Compose linear indicator.
            const auto phase = wave / (turn / 2);
            const auto half = f64(phase).floor();
            const auto t = phase - half.to_primitive();
            const auto direction = half % f64(2) == f64(0) ? 1. : -1.;
            const auto offset = direction * amplitude * 4 * t * (1 - t);
            const auto slope = direction * amplitude * 4 * (1 - 2 * t) * frequency / (turn / 2);
            const auto length = f64(1 + slope * slope).sqrt().to_primitive();
            return {{origin.x + position, origin.y + offset}, {1 / length, slope / length}};
        }
        const auto angle = rotation + position / ring_radius;
        const Point radial{f64(angle).cos().to_primitive(), f64(angle).sin().to_primitive()};
        const Point clockwise{-radial.y, radial.x};
        const auto radius = ring_radius - amplitude + amplitude * f64(wave).cos().to_primitive();
        const auto dr = -amplitude * frequency * f64(wave).sin().to_primitive();
        const auto along = radius / ring_radius;
        const auto length = f64(dr * dr + along * along).sqrt().to_primitive();
        return {shifted(origin, radial, radius),
                {(clockwise.x * along + radial.x * dr) / length, (clockwise.y * along + radial.y * dr) / length}};
    }
};

void cap(Vec<PathCommand> &commands, CurvePoint endpoint, Scalar radius, bool front) {
    auto normal = endpoint.normal();
    auto tangent = endpoint.tangent;
    if (!front) {
        normal = {-normal.x, -normal.y};
        tangent = {-tangent.x, -tangent.y};
    }
    const auto from = shifted(endpoint.center, normal, radius);
    const auto outer = shifted(endpoint.center, tangent, radius);
    const auto to = shifted(endpoint.center, normal, -radius);
    const auto control = tangent_control * radius;
    commands.push({PathVerb::Cubic, outer, shifted(from, tangent, control), shifted(outer, normal, control)});
    commands.push({PathVerb::Cubic, to, shifted(outer, normal, -control), shifted(to, tangent, control)});
}

auto stroke(Canvas &canvas, const Centerline &curve, Segment segment, Scalar radius, Color color, Vec<Point> &inner,
            bool closed = false) -> Result<empty, UiError> {
    if (!segment.nonempty() || radius <= 0 || color.a == 0)
        return Ok(empty{});
    const auto length = segment.end - segment.begin;
    const auto samples_per_unit = max(1. / 2.5, curve.frequency * (24. / turn));
    const auto samples = f64(length * samples_per_unit).ceil().to_primitive();
    const auto steps = static_cast<unsigned>(max(1., min(Scalar(max_curve_steps), samples)));
    const auto first = curve.at(segment.begin);
    const auto last = closed ? first : curve.at(segment.end);
    auto commands = Vec<PathCommand>::with_capacity(usize(2 * steps + 8));
    inner.clear();
    commands.push({PathVerb::Move, shifted(first.center, first.normal(), radius)});
    for (unsigned i = 1; i < steps; ++i) {
        const auto point = curve.at(segment.begin + length * i / steps);
        commands.push({PathVerb::Line, shifted(point.center, point.normal(), radius)});
        inner.push(shifted(point.center, point.normal(), -radius));
    }
    if (closed) {
        commands.push({PathVerb::Close});
        commands.push({PathVerb::Move, shifted(last.center, last.normal(), -radius)});
    } else {
        commands.push({PathVerb::Line, shifted(last.center, last.normal(), radius)});
        cap(commands, last, radius, true);
    }
    for (auto i = inner.len(); i != usize(); --i)
        commands.push({PathVerb::Line, inner[i - usize(1)]});
    if (!closed) {
        commands.push({PathVerb::Line, shifted(first.center, first.normal(), -radius)});
        cap(commands, first, radius, false);
    }
    commands.push({PathVerb::Close});
    auto path = rstd_try(Path::create(commands.as_slice()),
                         Err(_e == PathError::Limit ? UiError::Limit : UiError::InvalidValue));
    canvas.fill_path(rstd::move(path), color);
    return Ok(empty{});
}

auto linear_cap_center(Scalar x, Scalar width, Scalar radius) -> Scalar { return max(radius, min(x, width - radius)); }

auto flat_line_shape(Segment segment, Scalar radius, Scalar width, Scalar middle) -> Shape {
    if (width < 2 * radius)
        return Shape::rectangle({segment.begin, middle - radius, segment.end - segment.begin, 2 * radius});
    const auto start = linear_cap_center(segment.begin, width, radius);
    const auto end = linear_cap_center(segment.end, width, radius);
    return Shape::capsule({start - radius, middle - radius, end - start + 2 * radius, 2 * radius});
}

void flat_line(Canvas &canvas, Segment segment, Scalar radius, Color color, Scalar width, Scalar middle) {
    if (segment.nonempty() && color.a != 0)
        canvas.fill(flat_line_shape(segment, radius, width, middle), color);
}

auto linear_wave_visible(Segment segment, Scalar radius) -> bool { return segment.nonempty() && segment.end >= radius; }

auto wave_line(Canvas &canvas, Segment segment, Scalar radius, Color color, Scalar width, Scalar middle,
               Scalar amplitude, Scalar wavelength, Scalar phase, Vec<Point> &inner) -> Result<empty, UiError> {
    if (amplitude <= 0) {
        flat_line(canvas, segment, radius, color, width, middle);
        return Ok(empty{});
    }
    if (!linear_wave_visible(segment, radius))
        return Ok(empty{});
    const auto begin = linear_cap_center(segment.begin, width, radius);
    const auto end = linear_cap_center(segment.end, width, radius);
    wavelength = max(wavelength, width / max_wave_cycles);
    const auto frequency = turn / wavelength;
    const Centerline curve{{0, middle}, amplitude, frequency, phase};
    if (begin == end) {
        canvas.fill(Shape::circle(curve.at(begin).center, radius), color);
        return Ok(empty{});
    }
    const auto phase_at_start = begin / wavelength - phase / turn;
    const LinearWaveStroke wave{{begin, middle}, end - begin,
                                radius,          amplitude,
                                wavelength,      phase_at_start - f64(phase_at_start).floor().to_primitive()};
    if (wave.valid()) {
        canvas.stroke_linear_wave(wave, color);
        return Ok(empty{});
    }
    return stroke(canvas, curve, {begin, end}, radius, color, inner);
}

auto line_progress(Scalar time, Scalar delay, Scalar duration) -> Scalar {
    return MotionTokens::EasingEmphasizedAccelerateCubicBezier.sample(unit((time - delay) / duration));
}

void draw_disjoint(Canvas &canvas, const ProgressStyle &style, Scalar width, Scalar middle, Scalar radius,
                   Serial elapsed) {
    const auto ms = Scalar(elapsed % disjoint_period) / 1'000'000;
    const auto sample = [ms](Scalar delay, Scalar duration, CubicBezier easing) {
        return easing.sample(unit((ms - delay) / duration));
    };
    Segment segments[]{
        {sample(1267, 533, {.2, 0, .8, 1}), sample(1000, 567, {.4, 0, 1, 1})},
        {sample(333, 850, {0, 0, .65, 1}), sample(0, 750, {.1, 0, .45, 1})},
    };
    if (segments[0].begin > segments[1].begin)
        rstd::swap(segments[0], segments[1]);
    const auto ramp = [](Scalar edge) { return unit(edge / .01); };
    const auto fill = [&](Scalar a, Scalar b, Color color) {
        if (b <= a || !color.a)
            return;
        if (b - a < 2 * radius)
            canvas.fill(Shape::circle({(a + b) / 2, middle}, (b - a) / 2), color);
        else
            canvas.fill(Shape::capsule({a, middle - radius, b - a, 2 * radius}), color);
    };
    Scalar previous{};
    for (const auto segment : segments) {
        const auto a = segment.begin, b = segment.end;
        const auto gap_after = previous > 0 ? style.gap * ramp(1 - previous) : 0.;
        fill(previous * width + gap_after, a * width - style.gap * ramp(a), style.track);
        previous = max(previous, b);
        if (b > a)
            fill(a * width + style.gap * ramp(a), b * width - style.gap * ramp(1 - b), style.color);
    }
    const auto gap_after = previous > 0 ? style.gap * ramp(1 - previous) : 0.;
    fill(previous * width + gap_after, width, style.track);
}

auto fill_buffered_track(Canvas &canvas, Shape track, Color color, const ProgressBuffer &buffer, Scalar width,
                         Scalar active_limit, Option<Gradient> &cached) -> Result<empty, UiError> {
    const auto begin = max(buffer.begin, unit(active_limit / width));
    if (buffer.end <= max(begin, track.bounds.x / width)) {
        if (color.a != 0)
            canvas.fill(track, color);
        return Ok(empty{});
    }
    const auto keep = 1 - buffer.color.a;
    const Color tinted{buffer.color.r + color.r * keep, buffer.color.g + color.g * keep,
                       buffer.color.b + color.b * keep, buffer.color.a + color.a * keep};
    const auto stops = cached ? cached->stops() : slice<GradientStop>{};
    if (!cached || cached->end().x != width || stops[usize(0)].offset != begin ||
        stops[usize(2)].offset != buffer.end || stops[usize(0)].color != color || stops[usize(1)].color != tinted) {
        // The hard stops color one capsule without introducing inner caps or overlapping edges.
        const GradientStop edges[]{{begin, color}, {begin, tinted}, {buffer.end, tinted}, {buffer.end, color}};
        cached =
            Some(rstd_try(Gradient::linear({0, 0}, {width, 0}, slice<GradientStop>::from_raw_parts(edges, usize(4)))));
    }
    canvas.fill(track, GradientPaint(Gradient(*cached)));
    return Ok(empty{});
}

auto draw_linear(Canvas &canvas, Size size, const ProgressPose &pose, Vec<Point> &inner,
                 Option<Gradient> &buffered_track) -> Result<empty, UiError> {
    const auto &style = pose.style;
    const auto width = size.width, middle = size.height / 2;
    const auto stroke_radius = min(style.thickness / 2, middle);
    const auto radius = style.wavy ? min(stroke_radius, width / 2) : stroke_radius;
    if (width <= 0 || radius <= 0)
        return Ok(empty{});
    const auto amplitude = min(pose.amplitude, middle - radius);
    const auto phase = turn * Scalar(pose.elapsed % wave_period) / wave_period;
    const bool round_cap = width >= 2 * radius;
    const auto spacing = style.gap + (round_cap ? 2 * radius : 0);
    const auto active = [&](Segment segment) {
        return wave_line(canvas, segment, radius, style.color, width, middle, amplitude, style.wavelength, phase,
                         inner);
    };
    if (style.mirror) {
        canvas.save();
        canvas.transform({-1, 0, 0, 1, width, 0});
    }
    if (pose.progress) {
        const auto end = *pose.progress * width;
        const Segment progress{0, end};
        const Segment track{end + min(end, spacing), width};
        auto result = Result<empty, UiError>(Ok(empty{}));
        if (pose.buffer && track.nonempty()) {
            auto active_limit = end;
            const auto visible = amplitude > 0 ? linear_wave_visible(progress, radius) : progress.nonempty();
            if (round_cap && visible && style.color.a != 0) {
                const auto center = linear_cap_center(end, width, radius);
                // A nondegenerate wavy cap can reach as far as its cubic control hull.
                const auto outset = amplitude > 0 && center > radius
                                        ? radius * f64(1.).hypot(f64(tangent_control)).to_primitive()
                                        : radius;
                active_limit = max(end, center + outset);
            }
            result = fill_buffered_track(canvas, flat_line_shape(track, radius, width, middle), style.track,
                                         *pose.buffer, width, active_limit, buffered_track);
        } else {
            flat_line(canvas, track, radius, style.track, width, middle);
        }
        if (result.is_ok())
            result = active(progress);
        auto stop = min(style.stop, min(width, radius * 2));
        const auto offset =
            style.wavy ? (stop == 2 * radius ? 0 : radius / 2) : min(6., min(radius, width / 2) - stop / 2);
        auto stop_start = width - offset - stop;
        if (style.wavy && end + radius > stop_start) {
            stop -= end + radius - stop_start;
            stop_start = end + radius;
        }
        if (result.is_ok() && stop > 0)
            canvas.fill(Shape::circle({stop_start + stop / 2, middle}, stop / 2), style.stop_color);
        if (style.mirror)
            canvas.restore();
        return result;
    }
    if (style.linear_motion.indeterminate == LinearIndeterminateMotion::Disjoint) {
        draw_disjoint(canvas, style, width, middle, radius, pose.elapsed);
        if (style.mirror)
            canvas.restore();
        return Ok(empty{});
    }
    const auto ms = Scalar(pose.elapsed % linear_period) / 1'000'000;
    Segment segments[]{
        {width * line_progress(ms, 900, 850), width * line_progress(ms, 650, 850)},
        {width * line_progress(ms, 250, 1000), width * line_progress(ms, 0, 1000)},
    };
    if (segments[0].nonempty() && segments[1].nonempty() && segments[0].end >= segments[1].begin) {
        segments[0].end = max(segments[0].end, segments[1].end);
        segments[1] = {};
    }
    Scalar next_track{};
    auto result = Result<empty, UiError>(Ok(empty{}));
    for (auto segment : segments) {
        if (!segment.nonempty())
            continue;
        flat_line(canvas, {next_track, segment.begin - spacing}, radius, style.track, width, middle);
        result = active(segment);
        if (result.is_err())
            break;
        next_track = segment.end + spacing;
    }
    if (result.is_ok())
        flat_line(canvas, {next_track, width}, radius, style.track, width, middle);
    if (style.mirror)
        canvas.restore();
    return result;
}

auto draw_circular(Canvas &canvas, Size size, const ProgressPose &pose, Vec<Point> &inner) -> Result<empty, UiError> {
    const auto &style = pose.style;
    const auto diameter = min(size.width, size.height);
    const auto stroke_radius = min(style.thickness / 2, diameter / 4);
    if (stroke_radius <= 0)
        return Ok(empty{});
    const Point center{size.width / 2, size.height / 2};
    const auto radius = diameter / 2 - stroke_radius;
    const auto perimeter = radius * turn;
    Scalar rotation = -turn / 4;
    Scalar progress{};
    if (pose.progress) {
        progress = *pose.progress;
    } else {
        const auto ms = Scalar(pose.elapsed % ring_period) / 1'000'000;
        const auto rotation_step = f64(ms / 1500).floor().to_primitive();
        const auto rotation_ramp = unit((ms - rotation_step * 1500) / 300);
        const auto accelerate = rotation_step == 0
                                    ? MotionTokens::EasingEmphasizedDecelerateCubicBezier.sample(rotation_ramp)
                                    : rotation_ramp;
        rotation = turn * (ms / 2000 + (rotation_step + accelerate) / 4);
        progress = ms < 3000 ? .1 + .77 * ms / 3000
                             : .87 - .77 * MotionTokens::EasingStandardCubicBezier.sample((ms - 3000) / 3000);
    }
    const auto amplitude = min(pose.amplitude, radius / 4);
    const auto cycles = min(Scalar(max_wave_cycles), max(5., f64(perimeter / style.wavelength).round().to_primitive()));
    const auto phase = turn * Scalar(pose.elapsed % wave_period) / wave_period;
    const auto ring = Shape::circle(center, diameter / 2);
    if (progress == 0 || (progress == 1 && amplitude == 0)) {
        canvas.border(ring, 2 * stroke_radius, progress == 0 ? style.track : style.color);
        return Ok(empty{});
    }
    const auto length = progress * perimeter;
    const auto gap = min(length, style.gap + 2 * stroke_radius);
    const Centerline track{center, 0, 0, 0, radius, rotation};
    const Centerline active{center, amplitude, amplitude > 0 ? turn * cycles / perimeter : 0, phase, radius, rotation};
    rstd_try(stroke(canvas, track, {length + gap, perimeter - gap}, stroke_radius, style.track, inner));
    return stroke(canvas, active, {0, length}, stroke_radius, style.color, inner, progress == 1);
}

auto target_amplitude(const ProgressStyle &style, Option<Scalar> progress) -> Scalar {
    return progress && (*progress <= .1 || *progress >= .95) ? 0 : style.amplitude;
}

struct IndicatorPaint {
    struct State {
        ProgressPose pose;
        Option<Scalar> target_progress;
        Scalar progress_from{};
        Serial progress_age{};
        bool animate;
        Scalar from_amplitude, to_amplitude;
        Serial amplitude_age{};
        Option<Serial> sampled;
        UiId node;
        MotionId motion;
        bool visible{};
        Vec<Point> stroke_inner{};
        Option<Gradient> buffered_track{};
        state::Value<ProgressValue> live;
        StateBinding<ProgressValue> binding;
        Weak<State> receiver;
        Option<ProgressValue> live_sample;
        Color buffer_color;
        String label;

        auto disjoint() const -> bool {
            return pose.style.linear_motion.indeterminate == LinearIndeterminateMotion::Disjoint;
        }

        auto tweening() const -> bool {
            return pose.style.linear_motion.determinate && target_progress && pose.progress != target_progress;
        }

        auto moving() const -> bool {
            return visible && animate && (!target_progress || tweening() || pose.amplitude > 0 || to_amplitude > 0);
        }

        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            if (!moving())
                return Ok(MotionStatus::Idle);
            const auto now = context.now_ns();
            const auto previous = sampled.unwrap_or(now);
            sampled = Some(Serial(max(now, previous)));
            if (now > previous) {
                const auto delta = now - previous;
                const auto period = disjoint() && !target_progress ? disjoint_period : clock_period;
                pose.elapsed = (pose.elapsed % period + delta % period) % period;
                if (tweening()) {
                    const auto &spec = *pose.style.linear_motion.determinate;
                    progress_age += min(delta, spec.duration_ns - progress_age);
                    const auto fraction = motion_easing(spec.easing, Scalar(progress_age) / spec.duration_ns);
                    pose.progress = Some(progress_age == spec.duration_ns
                                             ? *target_progress
                                             : unit(progress_from + (*target_progress - progress_from) * fraction));
                }
                constexpr Serial duration = 500'000'000;
                if (pose.amplitude != to_amplitude) {
                    amplitude_age += min(delta, duration - amplitude_age);
                    const auto easing = to_amplitude > from_amplitude
                                            ? MotionTokens::EasingStandardCubicBezier
                                            : MotionTokens::EasingEmphasizedAccelerateCubicBezier;
                    const auto fraction = easing.sample(Scalar(amplitude_age) / duration);
                    pose.amplitude = amplitude_age == duration
                                         ? to_amplitude
                                         : from_amplitude + (to_amplitude - from_amplitude) * fraction;
                }
                rstd_try(context.invalidate_paint(node));
            }
            if (!moving())
                return Ok(MotionStatus::Idle);
            rstd_try(context.request_frame());
            return Ok(MotionStatus::Running);
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            rstd_try(context.draw_content());
            auto &paint = context.paint();
            return pose.style.circular ? draw_circular(paint.canvas(), paint.size(), pose, stroke_inner)
                                       : draw_linear(paint.canvas(), paint.size(), pose, stroke_inner, buffered_track);
        }

        auto describe(UiSession &session) -> Result<empty, UiError> {
            if (live.id() == state::NodeId{})
                return Ok(empty{});
            return session.semantics().set_default(node,
                                                   {.role = SemanticsRole::ProgressBar,
                                                    .label = label.clone(),
                                                    .progress = Some(SemanticsProgress{.value = target_progress})});
        }

        auto configure(UiSession &session, ProgressStyle style, Option<Scalar> progress, Option<ProgressBuffer> buffer,
                       bool next_animate, bool snap = false) -> Result<empty, UiError> {
            const auto progress_changed = target_progress != progress;
            const auto motion_inputs_changed = pose.style != style || progress_changed || animate != next_animate;
            if (!motion_inputs_changed && pose.buffer == buffer && !snap)
                return Ok(empty{});
            pose.buffer = buffer;
            if (motion_inputs_changed || snap) {
                const auto was_moving = moving();
                const auto was_disjoint = disjoint();
                const auto was_animated = animate;
                const auto determinate_changed =
                    pose.style.linear_motion.determinate != style.linear_motion.determinate;
                pose.style = style;
                animate = next_animate;
                target_progress = progress;
                if (progress_changed || determinate_changed || animate != was_animated || snap) {
                    if (progress && animate && style.linear_motion.determinate && !snap) {
                        progress_from = pose.progress.unwrap_or(0.);
                        pose.progress = Some(progress_from);
                        progress_age = 0;
                    } else
                        pose.progress = progress;
                }
                if (disjoint() && !progress) {
                    if (!animate)
                        pose.elapsed = disjoint_static_phase;
                    else if (progress_changed || !was_disjoint)
                        pose.elapsed = 0;
                }
                const auto amplitude = target_amplitude(style, progress);
                if (amplitude != to_amplitude) {
                    from_amplitude = pose.amplitude;
                    to_amplitude = amplitude;
                    amplitude_age = 0;
                    if (!animate)
                        pose.amplitude = amplitude;
                }
                const auto now_moving = moving();
                if (!now_moving || !was_moving)
                    sampled = None();
                if (now_moving != was_moving && motion.value && session.motion().request(motion).is_err())
                    return Err(UiError::InvalidValue);
            }
            if (progress_changed)
                rstd_try(describe(session));
            return session.document().invalidate_paint(node);
        }

        auto configure_live(UiSession &session, ProgressStyle style, bool next_animate, bool snap = false)
            -> Result<empty, UiError> {
            const auto &value = *live_sample;
            const auto progress = f64(value.progress).is_nan() ? 0. : unit(value.progress);
            Option<ProgressBuffer> buffer;
            if (!style.circular && value.buffer)
                buffer = normalized_buffer(Some(ProgressBuffer{value.buffer->begin, value.buffer->end, buffer_color}));
            return configure(session, style, Some(Scalar(progress)), buffer, next_animate, snap);
        }

        auto watch(UiSession &session) -> Result<empty, UiError>;
    };

    ProgressStyle style;
    Option<Scalar> progress;
    Option<ProgressBuffer> buffer;
    bool animate;
    state::Value<ProgressValue> live;
    Color buffer_color;
    String label;

    auto create() const -> State {
        const auto amp = target_amplitude(style, progress);
        const bool disjoint = style.linear_motion.indeterminate == LinearIndeterminateMotion::Disjoint;
        const Serial elapsed =
            (!animate && !progress && !style.circular) ? (disjoint ? disjoint_static_phase : 625'000'000) : 0;
        return {.pose = {style, progress, buffer, amp, elapsed},
                .target_progress = progress,
                .animate = animate,
                .from_amplitude = amp,
                .to_amplitude = amp,
                .live = live,
                .buffer_color = buffer_color,
                .label = label.clone()};
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        auto &session = context.session();
        state.node = context.target();
        const bool source_changed = state.live.id() != live.id();
        const bool label_changed = state.label.as_str() != label.as_str();
        state.buffer_color = buffer_color;
        if (label_changed)
            state.label = label.clone();
        if (source_changed) {
            state.live = live;
            state.live_sample = None();
        }
        auto configured = state.live_sample ? state.configure_live(session, style, animate)
                                            : state.configure(session, style, progress, buffer, animate,
                                                              source_changed && bool(style.linear_motion.determinate));
        rstd_try(configured, Err(ComposeError(ComposeStage::Effect, Some(_e))));
        if (source_changed && state.receiver.upgrade())
            rstd_try(state.watch(session), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        else if (label_changed)
            rstd_try(state.describe(session), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease>;
};
} // namespace
} // namespace vui::material3

namespace rstd {
using IndicatorState = vui::material3::IndicatorPaint::State;

template <> struct Impl<vui::MotionDriver, IndicatorState> : ImplBase<IndicatorState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming timing) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context, timing);
    }
};

template <> struct Impl<vui::DrawModifier, IndicatorState> : ImplBase<IndicatorState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace vui::material3 {
namespace {
auto IndicatorPaint::attach(State &state, BehaviorContext &context, Weak<State> receiver) const
    -> ComposeResult<EffectLease> {
    auto &runtime = context.session().motion();
    auto registration =
        rstd_try(runtime.bind(receiver.clone()), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    const auto target = context.target();
    auto visibility = rstd_try(context.document().on_geometry_changed(
                                   target, target,
                                   [receiver = receiver.clone(), &runtime](const Option<RelativeGeometry> &geometry) {
                                       const auto visible = geometry && geometry->visible &&
                                                            geometry->bounds.width > 0 && geometry->bounds.height > 0;
                                       if (auto live = receiver.upgrade(); live && live->get()->visible != visible) {
                                           auto &state = *live->get();
                                           const auto was_moving = state.moving();
                                           state.visible = visible;
                                           state.sampled = None();
                                           if (state.moving() != was_moving)
                                               (void)runtime.request(state.motion);
                                       }
                                   }),
                               Err(ComposeError(ComposeStage::Effect, Some(_e))));
    state.motion = registration.id;
    state.node = target;
    state.receiver = receiver.clone();
    rstd_try(state.watch(context.session()), Err(ComposeError(ComposeStage::Effect, Some(_e))));
    return Ok(EffectLease([binding = rstd::move(registration.binding), visibility = rstd::move(visibility),
                           receiver = rstd::move(receiver)]() mutable {
        if (auto live = receiver.upgrade()) {
            live->get()->binding.disconnect();
            live->get()->receiver = {};
            live->get()->motion = {};
        }
        visibility.disconnect();
        binding.disconnect();
    }));
}

auto IndicatorPaint::State::watch(UiSession &session) -> Result<empty, UiError> {
    binding.disconnect();
    if (live.id() == state::NodeId{})
        return Ok(empty{});
    auto observed = session.state_bindings().watch(
        live,
        [weak = receiver.clone(), &session](StateUpdateContext &,
                                            const ProgressValue &value) -> Result<empty, UiError> {
            auto current = weak.upgrade();
            if (!current)
                return Ok(empty{});
            auto &state = *current->get();
            const auto first = !state.live_sample;
            state.live_sample = Some(ProgressValue(value));
            return state.configure_live(session, state.pose.style, state.animate,
                                        first && bool(state.pose.style.linear_motion.determinate));
        });
    if (observed.is_err())
        return Err(UiError::InvalidValue);
    binding = observed.unwrap();
    return describe(session);
}

auto indicator(ProgressIndicatorOptions options, bool circular, bool wavy, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const bool live = options.live_value.id() != state::NodeId{};
    if (live && !options.progress)
        options.progress = Some(Scalar(0));
    if (options.progress)
        options.progress = Some(f64(*options.progress).is_nan() ? 0. : unit(*options.progress));

    const auto &colors = theme.colors;
    namespace Linear = LinearProgressIndicatorTokens;
    namespace Circular = CircularProgressIndicatorTokens;
    const auto extent = options.extent.unwrap_or(circular ? (wavy ? Circular::LargeSize : Circular::Size) : 240.);
    const auto thickness = options.thickness.unwrap_or(circular ? Circular::TrackThickness : Linear::TrackThickness);
    const auto gap = options.gap.unwrap_or(circular ? Circular::TrackActiveSpace : Linear::TrackActiveSpace);
    const auto stop = options.stop_size.unwrap_or(Linear::StopSize);
    const auto amplitude =
        wavy ? options.amplitude.unwrap_or(circular ? Circular::ActiveWaveAmplitude : Linear::ActiveWaveAmplitude) : 0.;
    const auto wavelength = options.wavelength.unwrap_or(
        circular ? Circular::ActiveWaveWavelength
                 : (options.progress ? Linear::ActiveWaveWavelength : Linear::IndeterminateActiveWaveWavelength));
    const auto default_color = colors.get(ProgressIndicatorTokens::ActiveIndicatorColor);
    const auto default_track =
        !options.progress && circular && !wavy ? Color{0, 0, 0, 0} : colors.get(ProgressIndicatorTokens::TrackColor);
    const auto color = options.color.unwrap_or(default_color);
    const auto track = options.track_color.unwrap_or(default_track);
    const auto stop_color = options.color.unwrap_or(colors.get(ProgressIndicatorTokens::StopColor));
    const auto height = circular ? extent : thickness + 2 * amplitude;
    if (!finite(extent) || extent <= 0 || !finite(thickness) || thickness <= 0 || !finite(height) || !finite(gap) ||
        gap < 0 || !finite(stop) || stop < 0 || !finite(amplitude) || amplitude < 0 || !finite(wavelength) ||
        wavelength <= 0 || !color.valid() || !track.valid() || !stop_color.valid())
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto linear_motion = !circular && !wavy ? options.linear_motion : LinearProgressMotion{};
    if (unsigned(linear_motion.indeterminate) > unsigned(LinearIndeterminateMotion::Disjoint) ||
        (linear_motion.determinate &&
         (linear_motion.determinate->duration_ns == 0 ||
          unsigned(linear_motion.determinate->easing) > unsigned(MotionEasing::LegacyDecelerate))))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const ProgressStyle style{
        thickness,    gap, stop, amplitude, wavelength, color, track, stop_color, circular, wavy, options.right_to_left,
        linear_motion};
    const auto buffer = !circular && options.progress ? normalized_buffer(options.buffer) : Option<ProgressBuffer>{};
    auto label = options.label.is_empty() ? l10n::progress_indicator_label() : rstd::move(options.label);
    auto element = native(LayoutKind::Leaf, {}, source)
                       .style(NodeStyleBuilder{}.width(extent).height(height).hit_test_visible(false).build())
                       .behavior(compose::Key{"material3-progress"_str},
                                 IndicatorPaint{style, options.progress, buffer, options.animate, options.live_value,
                                                theme.colors.primary_container, label.clone()});
    if (live)
        return element;
    return with_semantics(rstd::move(element), {.role = SemanticsRole::ProgressBar,
                                                .label = rstd::move(label),
                                                .progress = Some(SemanticsProgress{.value = options.progress})});
}
}

auto linear_progress_indicator(ProgressIndicatorOptions options, source_location source) -> Element {
    return indicator(rstd::move(options), false, false, source);
}
auto circular_progress_indicator(ProgressIndicatorOptions options, source_location source) -> Element {
    return indicator(rstd::move(options), true, false, source);
}
auto linear_wavy_progress_indicator(ProgressIndicatorOptions options, source_location source) -> Element {
    return indicator(rstd::move(options), false, true, source);
}
auto circular_wavy_progress_indicator(ProgressIndicatorOptions options, source_location source) -> Element {
    return indicator(rstd::move(options), true, true, source);
}
}
