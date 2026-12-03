module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.indicators.progress_indicator;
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
    const auto frequency = turn / max(wavelength, width / max_wave_cycles);
    const Centerline curve{{0, middle}, amplitude, frequency, phase};
    if (begin == end) {
        canvas.fill(Shape::circle(curve.at(begin).center, radius), color);
        return Ok(empty{});
    }
    return stroke(canvas, curve, {begin, end}, radius, color, inner);
}

auto line_progress(Scalar time, Scalar delay, Scalar duration) -> Scalar {
    return MotionTokens::EasingEmphasizedAccelerateCubicBezier.sample(unit((time - delay) / duration));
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
        bool animate;
        Scalar from_amplitude, to_amplitude;
        Serial amplitude_age{};
        Option<Serial> sampled;
        UiId node;
        MotionId motion;
        bool visible{};
        Vec<Point> stroke_inner{};
        Option<Gradient> buffered_track{};

        auto moving() const -> bool {
            return visible && animate && (!pose.progress || pose.amplitude > 0 || to_amplitude > 0);
        }

        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            if (!moving())
                return Ok(MotionStatus::Idle);
            const auto now = context.now_ns();
            const auto previous = sampled.unwrap_or(now);
            sampled = Some(Serial(max(now, previous)));
            if (now > previous) {
                const auto delta = now - previous;
                pose.elapsed = (pose.elapsed + delta % clock_period) % clock_period;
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
    };

    ProgressStyle style;
    Option<Scalar> progress;
    Option<ProgressBuffer> buffer;
    bool animate;

    auto create() const -> State {
        const auto amp = target_amplitude(style, progress);
        const Serial elapsed = (!animate && !progress && !style.circular) ? 625'000'000 : 0;
        return {{style, progress, buffer, amp, elapsed}, animate, amp, amp};
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto motion_inputs_changed =
            state.pose.style != style || state.pose.progress != progress || state.animate != animate;
        if (!motion_inputs_changed && state.pose.buffer == buffer)
            return Ok(empty{});
        state.pose.buffer = buffer;
        if (motion_inputs_changed) {
            const auto was_moving = state.moving();
            state.pose.style = style;
            state.pose.progress = progress;
            state.animate = animate;
            const auto amplitude = target_amplitude(style, progress);
            if (amplitude != state.to_amplitude) {
                state.from_amplitude = state.pose.amplitude;
                state.to_amplitude = amplitude;
                state.amplitude_age = 0;
                if (!animate)
                    state.pose.amplitude = amplitude;
            }
            const auto moving = state.moving();
            if (!moving || !was_moving)
                state.sampled = None();
            if (moving != was_moving && state.motion.value)
                rstd_try(context.session().motion().request(state.motion),
                         Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        }
        rstd_try(context.document().invalidate_paint(context.target()),
                 Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto &runtime = context.session().motion();
        auto registration =
            rstd_try(runtime.bind(receiver.clone()), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        const auto target = context.target();
        auto visibility =
            rstd_try(context.document().on_geometry_changed(
                         target, target,
                         [receiver = rstd::move(receiver), &runtime](const Option<RelativeGeometry> &geometry) {
                             const auto visible = geometry && geometry->visible && geometry->bounds.width > 0 &&
                                                  geometry->bounds.height > 0;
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
        return Ok(
            EffectLease([binding = rstd::move(registration.binding), visibility = rstd::move(visibility)]() mutable {
                visibility.disconnect();
                binding.disconnect();
            }));
    }
};

auto indicator(ProgressIndicatorOptions options, bool circular, bool wavy, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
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

    const ProgressStyle style{thickness, gap,        stop,     amplitude, wavelength,           color,
                              track,     stop_color, circular, wavy,      options.right_to_left};
    const auto buffer = !circular && options.progress ? normalized_buffer(options.buffer) : Option<ProgressBuffer>{};
    auto element = native(LayoutKind::Leaf, {}, source)
                       .style(NodeStyleBuilder{}.width(extent).height(height).hit_test_visible(false).build())
                       .behavior(compose::Key{"material3-progress"_str},
                                 IndicatorPaint{style, options.progress, buffer, options.animate});
    return with_semantics(rstd::move(element), {.role = SemanticsRole::ProgressBar,
                                                .label = String::make(options.label),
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
