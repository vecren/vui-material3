module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.indicators.loading_indicator;
import :l10n.messages;
import :styles.shapes;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;
using rstd::sync::Arc;

namespace vui::material3 {
namespace {
using namespace tokens::LoadingIndicatorTokens;

constexpr Scalar pi = 3.14159265358979323846;
constexpr Serial morph_interval = 650'000'000;
constexpr Serial rotation_period = 4'666'000'000;
constexpr Spring morph_spring { { 0, 0 }, 1, 200, 16.97056274847714, 1 };

auto geometry_error(PolygonError error) -> ComposeError {
    return ComposeError(ComposeStage::Prepare,
                        Some(error == PolygonError::Limit ? UiError::Limit : UiError::InvalidValue));
}

auto rotation(Scalar angle) -> Transform {
    const auto cosine = f64(angle).cos().to_primitive(), sine = f64(angle).sin().to_primitive();
    return { cosine, sine, -sine, cosine };
}

auto spring_duration() -> Serial {
    // AndroidX estimates the end from the envelope of its underdamped spring.
    static const auto duration =
        Serial(f64(1 / (.1 * .8)).ln().to_primitive() / (morph_spring.damping / 2) * 1'000) * 1'000'000;
    return duration;
}

auto retained_polygons(slice<RoundedPolygon> polygons) -> Vec<RoundedPolygon> {
    Vec<RoundedPolygon> result;
    for (const auto &polygon : polygons)
        result.push(RoundedPolygon(polygon));
    return result;
}

struct LoadingSequence {
    Vec<RoundedPolygon> source;
    Vec<Morph> morphs;
    Scalar scale;
    bool circular;
    LoadingIndicatorFit fit;

    auto matches(slice<RoundedPolygon> polygons, bool closed, LoadingIndicatorFit requested_fit) const -> bool {
        if (closed != circular || requested_fit != fit || polygons.len() != source.len())
            return false;
        for (usize i {}; i < polygons.len(); ++i)
            if (!polygons[i].same_instance(source[i]))
                return false;
        return true;
    }
};

using Sequence = Arc<LoadingSequence>;

auto build_sequence(slice<RoundedPolygon> polygons, bool circular, bool custom, LoadingIndicatorFit fit)
    -> ComposeResult<Sequence> {
    Vec<RoundedPolygon> fitted;
    Scalar radius {};
    const auto radial = fit == LoadingIndicatorFit::Radial;
    for (const auto &polygon : polygons) {
        auto normalized = rstd_try(radial ? polygon.radially_normalized() : polygon.normalized(),
                                   Err(geometry_error(_e)));
        const auto center = normalized.center();
        if (!radial)
            radius = max(radius, normalized.rotation_radius());
        auto centered = rstd_try(normalized.transformed({ 1, 0, 0, 1, -center.x, -center.y }), Err(geometry_error(_e)));
        fitted.push(rstd::move(centered));
    }
    if (!radial && (!finite(radius) || radius <= 0))
        return Err(geometry_error(PolygonError::InvalidValue));

    Vec<Morph> morphs;
    const auto count = circular ? fitted.len() : fitted.len() - usize(1);
    for (usize i {}; i < count; ++i) {
        auto morph = rstd_try(Morph::create(fitted[i], fitted[(i + usize(1)) % fitted.len()]), Err(geometry_error(_e)));
        morphs.push(rstd::move(morph));
    }
    const auto scale = radial ? Scalar(1) : min(Scalar(1), .5 / radius);
    return Ok(Sequence::make(LoadingSequence {
        custom ? retained_polygons(polygons) : Vec<RoundedPolygon> {},
        rstd::move(morphs),
        scale,
        circular,
        fit,
    }));
}

template <LoadingIndicatorFit fit>
auto default_sequence(bool circular) -> Sequence {
    using enum MaterialShape;
    if (circular) {
        static const auto sequence = [] {
            const RoundedPolygon polygons[] {
                material_shape(SoftBurst),
                material_shape(Cookie9Sided),
                material_shape(Pentagon),
                material_shape(Pill),
                material_shape(Sunny),
                material_shape(Cookie4Sided),
                material_shape(Oval),
            };
            return build_sequence(slice<RoundedPolygon>::from_array(polygons), true, false, fit).unwrap();
        }();
        return sequence.clone();
    }
    static const auto sequence = [] {
        const RoundedPolygon polygons[] {
            material_shape(Circle).transformed(rotation(pi / 10)).unwrap(),
            material_shape(SoftBurst),
        };
        return build_sequence(slice<RoundedPolygon>::from_array(polygons), false, false, fit).unwrap();
    }();
    return sequence.clone();
}

auto prepare_sequence(slice<RoundedPolygon> polygons, bool circular, LoadingIndicatorFit fit) -> ComposeResult<Sequence> {
    if (polygons.is_empty())
        return Ok(fit == LoadingIndicatorFit::Radial ? default_sequence<LoadingIndicatorFit::Radial>(circular)
                                                     : default_sequence<LoadingIndicatorFit::Conservative>(circular));
    return build_sequence(polygons, circular, true, fit);
}

struct LoadingAppearance {
    Color color, container;
    ShapeSpec shape;
    Option<Scalar> progress;
    Scalar active_ratio;
    bool animate, contained;

    auto running() const -> bool { return !progress && animate; }
};

struct LoadingFrame {
    usize index;
    Scalar progress, angle;
};

auto determinate_frame(Scalar progress, usize count) -> LoadingFrame {
    if (progress == 1)
        return { count - usize(1), 1, -pi };
    const auto scaled = progress * Scalar(count.to_primitive());
    const auto index = min(usize(static_cast<Serial>(scaled)), count - usize(1));
    return { index, scaled - Scalar(index.to_primitive()), -progress * pi };
}

auto indeterminate_frame(Serial elapsed, usize count) -> LoadingFrame {
    const auto segment = elapsed / morph_interval;
    const auto local = elapsed % morph_interval;
    const auto progress = local >= spring_duration() ? 1 : morph_spring.sample(local).value;
    const auto quarter = Scalar(segment % 4) + 1 + progress;
    const auto turn = Scalar(elapsed % rotation_period) / rotation_period;
    return { usize(segment % count.to_primitive()), progress, quarter * (pi / 2) + turn * (2 * pi) };
}

struct LoadingPaint {
    struct Node {
        LoadingAppearance appearance;
        Sequence sequence;
        UiDocument *document {};
        UiId target;
        MotionId motion;
        bool visible {};
        Option<Serial> sampled;
        Serial elapsed {};

        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            if (!appearance.running() || !visible)
                return Ok(MotionStatus::Idle);
            const auto now = context.now_ns();
            const auto previous = sampled.unwrap_or(now);
            sampled = Some(Serial(max(now, previous)));
            if (now > previous) {
                elapsed += now - previous;
                rstd_try(document->invalidate_paint(target), Err(MotionError::Unavailable));
            }
            constexpr Serial refresh = 8'333'333;
            rstd_try(context.request_tick(now + min(refresh, ~Serial {} - now)));
            return Ok(MotionStatus::Running);
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            rstd_try(context.draw_content());
            auto &paint = context.paint();
            const auto size = paint.size();
            const auto extent = min(size.width, size.height) * appearance.active_ratio * sequence->scale;
            if (extent <= 0)
                return Ok(empty {});

            const auto count = sequence->morphs.len();
            const auto frame = appearance.progress ? determinate_frame(*appearance.progress, count)
                                                   : indeterminate_frame(elapsed, count);
            auto path = rstd_try(sequence->morphs[frame.index].path(frame.progress),
                                 Err(_e == PathError::Limit ? UiError::Limit : UiError::InvalidValue));
            const auto turn = rotation(frame.angle);
            auto &canvas = paint.canvas();
            canvas.save();
            if (appearance.contained) {
                const auto outline = appearance.shape.resolve({ 0, 0, size.width, size.height });
                canvas.fill(outline, appearance.container);
                canvas.clip(outline);
            }
            canvas.transform(
                { turn.a * extent, turn.b * extent, turn.c * extent, turn.d * extent, size.width / 2, size.height / 2 });
            canvas.fill_path(path, appearance.color);
            canvas.restore();
            return Ok(empty {});
        }

        auto attach(BehaviorContext &context, Weak<Node> receiver) -> ComposeResult<EffectLease> {
            auto &runtime = context.session().motion();
            auto registered =
                rstd_try(runtime.bind(receiver.clone()), Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            const auto target_id = context.target();
            auto visibility =
                rstd_try(context.document().on_geometry_changed(
                             target_id,
                             target_id,
                             [receiver = rstd::move(receiver), &runtime](const Option<RelativeGeometry> &geometry) {
                                 const auto next = geometry && geometry->visible && geometry->bounds.width > 0 &&
                                                   geometry->bounds.height > 0;
                                 if (auto live = receiver.upgrade(); live && live->get()->visible != next) {
                                     auto &state = *live->get();
                                     state.visible = next;
                                     state.sampled = None();
                                     if (next && state.appearance.running())
                                         (void)runtime.request(state.motion);
                                 }
                             }),
                         Err(ComposeError(ComposeStage::Effect, Some(_e))));
            document = &context.document();
            target = target_id;
            motion = registered.id;
            return Ok(EffectLease([motion = rstd::move(registered.binding), visibility = rstd::move(visibility)]() mutable {
                visibility.disconnect();
                motion.disconnect();
            }));
        }
    };

    LoadingAppearance appearance;
    LoadingIndicatorFit fit;
    Vec<RoundedPolygon> polygons;
    mutable Option<Sequence> prepared;

    auto create() const -> ComposeResult<Node> {
        auto sequence = rstd_try(prepare_sequence(polygons.as_slice(), !appearance.progress, fit));
        return Ok(Node { appearance, rstd::move(sequence) });
    }

    auto validate(const Node &state) const -> ComposeResult<empty> {
        if (!state.sequence->matches(polygons.as_slice(), !appearance.progress, fit) && !prepared) {
            auto sequence = rstd_try(prepare_sequence(polygons.as_slice(), !appearance.progress, fit));
            prepared = Some(rstd::move(sequence));
        }
        return Ok(empty {});
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        const bool replaced = !state.sequence->matches(polygons.as_slice(), !appearance.progress, fit);
        const bool running = appearance.running();
        if (state.motion.value && state.visible && running && (replaced || !state.appearance.running()))
            rstd_try(context.session().motion().request(state.motion),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        if (replaced) {
            state.sequence = prepared->clone();
            state.elapsed = 0;
        }
        if (replaced || !running)
            state.sampled = None();
        state.appearance = appearance;
        return Ok(ModifierChange::Draw);
    }
};

auto loading_indicator_impl(LoadingIndicatorOptions options, bool contained, source_location source) -> Element {
    auto theme = vui::compose::require(current_theme());
    const auto size = options.size.unwrap_or(ContainerWidth);
    const auto color =
        options.color.unwrap_or(theme.colors.get(contained ? ContainedActiveColor : ActiveIndicatorColor));
    const auto container =
        contained ? options.container_color.unwrap_or(theme.colors.get(ContainedContainerColor)) : Color { 0, 0, 0, 0 };
    const auto shape = options.container_shape.unwrap_or(theme.shapes.get(ContainerShape));
    if (!finite(size) || size <= 0 || !color.valid() || !container.valid() ||
        (options.active_size && (!finite(*options.active_size) || *options.active_size <= 0 ||
                                 *options.active_size > size)) ||
        (contained && !shape.resolve({ 0, 0, size, size }).valid()) || options.polygons.len() == usize(1))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    constexpr Scalar token_ratio = ActiveSize / min(ContainerWidth, ContainerHeight);
    const auto active_ratio = options.active_size ? *options.active_size / size : token_ratio;

    if (options.progress) {
        const auto value = *options.progress;
        options.progress = Some(f64(value).is_nan() ? Scalar(0) : min(Scalar(1), max(Scalar(0), value)));
    }
    auto semantics = SemanticsProperties {
        .role = SemanticsRole::ProgressBar,
        .label = options.label.unwrap_or_else(l10n::loading_indicator_label),
        .progress = Some(SemanticsProgress { .value = options.progress }),
    };
    auto indicator = native(LayoutKind::Leaf, {}, source)
                         .style(NodeStyleBuilder {}.width(size).height(size).hit_test_visible(false).build())
                         .behavior(compose::Key { "material3-loading-indicator"_str },
                                   LoadingPaint { { color, container, shape, options.progress, active_ratio, options.animate, contained },
                                                  options.fit,
                                                  retained_polygons(options.polygons.as_slice()) });
    return with_semantics(rstd::move(indicator), rstd::move(semantics));
}
}

auto loading_indicator(LoadingIndicatorOptions options, source_location source) -> Element {
    return loading_indicator_impl(rstd::move(options), false, source);
}

auto contained_loading_indicator(LoadingIndicatorOptions options, source_location source) -> Element {
    return loading_indicator_impl(rstd::move(options), true, source);
}
}
