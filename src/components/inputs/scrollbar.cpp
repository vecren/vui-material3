module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.scrollbar;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Color transparent{0, 0, 0, 0};
constexpr CubicBezier fade_easing{.4, 0, .2, 1};

auto alpha(Color color, float amount) -> Color { return color.modulate({amount, amount, amount, amount}); }

auto valid_style(const ScrollbarStyle &style) -> bool {
    return style.thumb.valid() && style.hovered_thumb.valid() && style.pressed_thumb.valid() &&
           style.dragged_thumb.valid() && style.track.valid() && finite(style.thickness) && style.thickness >= 0 &&
           finite(style.minimum_thumb_length) && style.minimum_thumb_length >= 0 &&
           finite(style.maximum_thumb_fraction) && style.maximum_thumb_fraction >= 0 &&
           style.maximum_thumb_fraction <= 1 && finite(style.main_axis_inset) && style.main_axis_inset >= 0 &&
           finite(style.cross_axis_inset) && style.cross_axis_inset >= 0 && finite(style.idle_thickness) &&
           style.idle_thickness >= 0 &&
           (!style.thumb_cross_padding ||
            (finite(*style.thumb_cross_padding) && *style.thumb_cross_padding >= 0 &&
             *style.thumb_cross_padding <= style.thickness / 2));
}

struct ScrollbarOverlayLayout {
    Scalar thickness, main_inset, cross_inset;
    bool vertical, right_to_left;

    auto track(Size size) const -> Rect {
        const auto along = vertical ? size.height : size.width;
        const auto across = vertical ? size.width : size.height;
        const auto main = min(main_inset, along / 2);
        const auto cross = min(cross_inset, across);
        const auto width = min(thickness, across - cross);
        const auto length = along - 2 * main;
        const auto edge = across - cross - width;
        return vertical ? Rect{right_to_left ? cross : edge, main, width, length} : Rect{main, edge, length, width};
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto size = rstd_try(context.measure_child(usize(), constraints));
        const auto rail = track(size);
        rstd_try(context.measure_child(usize(1),
                                       {Some(Scalar(rail.width)), Some(Scalar(rail.height)), rail.width, rail.height}));
        return Ok(size);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.place_child(usize(), {{0, 0, size.width, size.height}, size, {}}));
        const auto rail = track(size);
        return context.place_child(usize(1), {rail, {rail.width, rail.height}, {}});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct ScrollbarAppearance {
    Color track, thumb;
    Scalar thickness;
    bool hit, vertical, align_start, centered;

    auto bounds(Size size) const -> Rect {
        if (vertical) {
            const auto width = min(thickness, size.width);
            const auto space = size.width - width;
            return {centered ? space / 2 : align_start ? 0 : space, 0, width, size.height};
        }
        const auto height = min(thickness, size.height);
        const auto space = size.height - height;
        return {0, centered ? space / 2 : space, size.width, height};
    }

    auto operator==(const ScrollbarAppearance &) const -> bool = default;
};

auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }
auto effect_error(InputError error) -> ComposeError {
    auto result = ComposeError(ComposeStage::Effect);
    result.input = Some(error);
    return result;
}
} // namespace

struct ScrollbarPresentation {
    ScrollbarStyle style;
    bool interactive{}, vertical{}, right_to_left{}, fade{};
    UiSession *session{};
    UiId overlay, rail, thumb, scroll;
    Binding lifetime, geometry_observer, metrics_observer, status_observer, availability, wheel;
    Binding rail_paint, thumb_paint;
    MotionRegistration motion;
    Weak<ScrollbarPresentation> receiver;
    Option<RelativeGeometry> geometry;
    Option<ViewportMetrics> metrics;
    Option<Point> cursor;
    ScrollbarStatus status;
    Option<ScrollbarAppearance> published;
    Option<Serial> fade_start;
    Scalar opacity{};
    bool pending{};

    auto axis(Point value) const -> Scalar { return vertical ? value.y : value.x; }
    auto axis(Size value) const -> Scalar { return vertical ? value.height : value.width; }
    auto available() const -> bool {
        return geometry && geometry->visible && geometry->bounds.width > 0 && geometry->bounds.height > 0 &&
               axis(Size{geometry->bounds.width, geometry->bounds.height}) >= style.minimum_thumb_length && metrics &&
               axis(metrics->viewport) > 0 && axis(metrics->maximum) > 0;
    }
    auto hovered() const -> bool {
        if (!interactive || !cursor || !geometry)
            return false;
        const auto local = geometry->local_to_reference.inverse();
        return local && Rect{0, 0, geometry->bounds.width, geometry->bounds.height}.contains(local->map(*cursor));
    }
    auto held() const -> bool { return interactive && (hovered() || status.pressed); }
    auto appearance() const -> ScrollbarAppearance {
        const auto visible = available();
        const auto amount = visible ? (fade ? float(opacity) : 1.f) : 0.f;
        const auto color = !interactive           ? style.thumb
                           : status.drag_moved    ? style.dragged_thumb
                           : status.thumb_pressed ? style.pressed_thumb
                           : status.thumb_hovered ? style.hovered_thumb
                                                  : style.thumb;
        const auto maximum = style.thickness - 2 * (style.thumb_cross_padding ? *style.thumb_cross_padding : 0);
        const auto thickness = interactive && !held() ? min(style.idle_thickness, maximum) : maximum;
        return {alpha(style.track, amount), alpha(color, amount), thickness, interactive && amount > 0, vertical,
                vertical && right_to_left, style.thumb_cross_padding.is_some()};
    }

    auto paint(PaintContext &context) -> Result<empty, UiError> {
        const auto track = context.id() == rail;
        if (published) {
            const auto color = track ? published->track : published->thumb;
            const auto bounds = published->bounds(context.size());
            if (color.a > 0 && bounds.width > 0 && bounds.height > 0) {
                const auto shape = track ? Shape::rectangle(bounds) : Shape::capsule(bounds);
                context.canvas().fill(shape, color);
            }
        }
        if (track)
            context.children();
        return Ok(empty{});
    }

    auto publish(UiDocument &document) -> Result<empty, UiError> {
        pending = false;
        auto next = appearance();
        if (published == Some(next))
            return Ok(empty{});
        if (!published || published->hit != next.hit)
            rstd_try(document.set_interaction(rail, next.hit, true, false));
        const auto bounds_changed = !published || published->thickness != next.thickness ||
                                    published->vertical != next.vertical || published->align_start != next.align_start ||
                                    published->centered != next.centered;
        if (next.track.a > 0 || (published && published->track.a > 0)) {
            if (bounds_changed || published->track != next.track)
                rstd_try(document.invalidate_paint(rail));
        }
        if (bounds_changed || published->thumb != next.thumb)
            rstd_try(document.invalidate_paint(thumb));
        published = Some(next);
        return Ok(empty{});
    }

    auto queue_publish() -> Result<empty, UiError> {
        if (pending || published == Some(appearance()))
            return Ok(empty{});
        auto queued = rstd_try(session->document().defer(
            overlay, lifetime.guard(), receiver.clone(),
            [](ScrollbarPresentation &state, UiDocument &document) { return state.publish(document); }));
        (void)queued;
        pending = true;
        return Ok(empty{});
    }

    void show() {
        opacity = 1;
        fade_start = None();
        if (fade && !held())
            (void)session->motion().request(motion.id);
    }
    void refresh(bool was_available, bool was_held, bool scrolled = false) {
        if (!available()) {
            opacity = 0;
            fade_start = None();
        } else if (scrolled || (held() && (!was_held || !was_available))) {
            show();
        } else if (was_held && !held() && fade && opacity > 0) {
            fade_start = None();
            (void)session->motion().request(motion.id);
        }
        (void)queue_publish();
    }

    void observe_cursor(Option<Point> value) {
        const auto was_held = held();
        cursor = value;
        if (was_held != held())
            refresh(available(), was_held);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!fade || !available() || held() || opacity == 0)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!fade_start)
            fade_start = Some(Serial(now + min(style.fade_delay_ns, ~Serial{} - now)));
        if (now < *fade_start) {
            rstd_try(context.request_tick(*fade_start));
            return Ok(MotionStatus::Running);
        }
        const auto elapsed = now - *fade_start;
        if (elapsed >= style.fade_duration_ns) {
            opacity = 0;
            rstd_try(queue_publish(), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        opacity = 1 - fade_easing.sample(Scalar(elapsed) / Scalar(style.fade_duration_ns));
        rstd_try(queue_publish(), Err(MotionError::Unavailable));
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(now + min(min(interval, style.fade_duration_ns - elapsed), ~Serial{} - now)));
        return Ok(MotionStatus::Running);
    }

    void detach() {
        thumb_paint.disconnect();
        rail_paint.disconnect();
        wheel.disconnect();
        availability.disconnect();
        status_observer.disconnect();
        metrics_observer.disconnect();
        geometry_observer.disconnect();
        motion.binding.disconnect();
        lifetime.disconnect();
        session = nullptr;
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::Paint, vui::material3::ScrollbarPresentation> : ImplBase<vui::material3::ScrollbarPresentation> {
    auto paint(vui::PaintContext &context) -> Result<empty, vui::UiError> { return self().paint(context); }
};
template <>
struct Impl<vui::MotionDriver, vui::material3::ScrollbarPresentation>
    : ImplBase<vui::material3::ScrollbarPresentation> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
namespace {
struct PresentScrollbar {
    using State = ScrollbarPresentation;
    ScrollbarStyle style;
    bool interactive, vertical, right_to_left, fade;
    NodeRef rail, scroll;

    auto create() const -> State { return {}; }

    auto configure(State &state, UiDocument &document) const -> ComposeResult<empty> {
        const auto track = rstd_try(rail.id());
        const auto target = rstd_try(scroll.id());
        const auto was_available = state.available();
        const auto was_held = state.held();
        const auto style_changed = state.style != style || state.interactive != interactive ||
                                   state.vertical != vertical || state.right_to_left != right_to_left ||
                                   state.fade != fade;
        state.style = style;
        state.interactive = interactive;
        state.vertical = vertical;
        state.right_to_left = right_to_left;
        state.fade = fade;

        const auto track_changed = state.rail != track;
        if (track_changed) {
            state.rail = track;
            state.thumb = rstd_try(Scrollbar::handle(document, track), Err(effect_error(_e)));
            state.rail_paint = rstd_try(document.bind_paint(track, state.receiver.clone()), Err(effect_error(_e)));
            state.thumb_paint =
                rstd_try(document.bind_paint(state.thumb, state.receiver.clone()), Err(effect_error(_e)));
            state.wheel = rstd_try(state.session->input().pass_wheel_through(track), Err(effect_error(_e)));
            state.geometry = None();
            state.status = rstd_try(Scrollbar::status(document, track), Err(effect_error(_e)));
            state.published = None();
            state.geometry_observer =
                rstd_try(document.on_geometry_changed(track, state.overlay,
                                                      [weak = state.receiver](const auto &geometry) {
                                                          if (auto live = weak.upgrade()) {
                                                              auto &state = *live->get();
                                                              const auto was_available = state.available();
                                                              const auto was_held = state.held();
                                                              state.geometry = geometry;
                                                              state.refresh(was_available, was_held);
                                                          }
                                                      }),
                         Err(effect_error(_e)));
            state.status_observer =
                rstd_try(Scrollbar::on_status_changed(document, track,
                                                      [weak = state.receiver](ScrollbarStatus status) {
                                                          if (auto live = weak.upgrade()) {
                                                              auto &state = *live->get();
                                                              const auto was_held = state.held();
                                                              state.status = status;
                                                              state.refresh(state.available(), was_held);
                                                          }
                                                      }),
                         Err(_e.ui ? effect_error(*_e.ui) : effect_error(_e.input.unwrap_or(InputError::Unavailable))));
        }

        if (track_changed || state.scroll != target || !state.metrics_observer.alive()) {
            if (!rstd_try(document.is_descendant(state.overlay, target), Err(effect_error(_e))))
                return Err(effect_error(UiError::InvalidId));
            rstd_try(Scrollbar::bind_scroll_view(document, track, target), Err(effect_error(_e)));
            state.scroll = target;
            const auto current = ScrollView::metrics(document, target);
            state.metrics = current.is_ok() ? Some(ViewportMetrics(*current)) : None<ViewportMetrics>();
            state.opacity = 0;
            state.fade_start = None();
            state.metrics_observer = rstd_try(
                ScrollView::on_metrics_changed(document, target,
                                               [weak = state.receiver](ViewportMetrics metrics) {
                                                   if (auto live = weak.upgrade()) {
                                                       auto &state = *live->get();
                                                       const auto was_available = state.available();
                                                       const auto was_held = state.held();
                                                       const auto scrolled =
                                                           state.metrics && state.axis(state.metrics->offset) !=
                                                                                state.axis(metrics.offset);
                                                       state.metrics = Some(metrics);
                                                       state.refresh(was_available, was_held, scrolled);
                                                   }
                                               }),
                Err(effect_error(_e)));
        }

        if (style_changed && state.fade && state.opacity > 0 && !state.held())
            state.show();
        state.refresh(was_available, was_held);
        return Ok(empty{});
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        return state.session ? configure(state, context.document()) : ComposeResult<empty>(Ok(empty{}));
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto &session = context.session();
        auto &document = context.document();
        auto &input = session.input();
        state.session = &session;
        state.overlay = context.target();
        state.receiver = receiver.clone();
        state.lifetime = document.bindings().make();
        auto lease = EffectLease([weak = receiver.clone()] {
            if (auto live = weak.upgrade())
                live->get()->detach();
        });
        state.motion = rstd_try(session.motion().bind(receiver.clone()), Err(effect_error(UiError::Limit)));
        const auto move = [weak = receiver.clone(), &input](EventContext &, const RoutedEvent &event) {
            if (event.input.pointer_kind == PointerKind::Touch)
                return;
            if (auto live = weak.upgrade();
                live && live->get()->interactive &&
                (!input.captured(event.input.pointer, event.input.device) || live->get()->status.pressed))
                live->get()->observe_cursor(Some(Point(event.local)));
        };
        const auto guard = state.lifetime.guard();
        rstd_try(input.on(state.overlay, EventType::PointerMove, guard, move, RoutePhase::Capture),
                 Err(effect_error(_e)));
        rstd_try(input.on(state.overlay, EventType::PointerEnter, guard, move), Err(effect_error(_e)));
        rstd_try(input.on(state.overlay, EventType::PointerLeave, guard,
                          [weak = receiver.clone()](auto &, const auto &event) {
                              if (event.input.pointer_kind != PointerKind::Touch)
                                  if (auto live = weak.upgrade())
                                      live->get()->observe_cursor(None());
                          }),
                 Err(effect_error(_e)));
        state.availability =
            rstd_try(input.on_pointer_availability_changed(state.overlay,
                                                           [weak = receiver.clone()](bool available) {
                                                               if (auto live = weak.upgrade(); live && !available)
                                                                   live->get()->observe_cursor(None());
                                                           }),
                     Err(effect_error(_e)));
        rstd_try(configure(state, document));
        return Ok(rstd::move(lease));
    }
};

auto scrollbar_overlay(Element viewport, NodeRef scroll, const ScrollbarOptions &options, ScrollbarStyle style,
                       bool interactive, source_location source) -> Element {
    if (!valid_style(style) || unsigned(options.axis) > unsigned(ScrollbarAxis::Vertical))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto vertical = options.axis == ScrollbarAxis::Vertical;
    const auto reverse = options.reverse_direction != (!vertical && options.right_to_left);
    auto overlay_style = NodeStyle{.layout = viewport.data().style.layout, .hit_self = false};
    overlay_style.layout.gap = overlay_style.layout.padding = 0;
    NodeRef rail;
    const auto thumb_style = NodeStyleBuilder{}.hit_self(false).build();
    const auto track_style = NodeStyleBuilder{}.hit_test_visible(false).build();
    auto track = compose::scrollbar(native(LayoutKind::Leaf).style(thumb_style),
                                    {.axis = options.axis,
                                     .minimum_handle = style.minimum_thumb_length,
                                     .reverse_scroll = reverse,
                                     .maximum_handle_fraction = style.maximum_thumb_fraction,
                                     .track_press = ScrollbarTrackPress::Jump,
                                     .focus_on_press = false})
                     .style(track_style)
                     .reference(rail);
    return element(ScrollbarOverlayLayout{style.thickness, style.main_axis_inset, style.cross_axis_inset, vertical,
                                          options.right_to_left},
                   elements({rstd::move(viewport), rstd::move(track)}), source)
        .style(overlay_style)
        .behavior(compose::Key{"material3.scrollbar"_str},
                  PresentScrollbar{style, interactive, vertical, options.right_to_left, options.fade, rail, scroll});
}
} // namespace

auto non_interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle {
    const auto thumb = alpha(theme.colors.get(ColorRole::Outline), .7f);
    return {thumb, thumb, thumb, thumb};
}

auto interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle {
    const auto outline = theme.colors.get(ColorRole::Outline);
    return {alpha(outline, .7f),
            alpha(outline, .8f),
            alpha(outline, .95f),
            alpha(outline, .95f),
            transparent,
            8,
            24,
            .9,
            2,
            2};
}

auto non_interactive_scrollbar(Element viewport, NodeRef scroll, ScrollbarOptions options, source_location source)
    -> Element {
    const auto style = options.style ? *options.style : non_interactive_scrollbar_style(require(current_theme()));
    return scrollbar_overlay(rstd::move(viewport), rstd::move(scroll), options, style, false, source);
}

auto interactive_scrollbar(Element viewport, NodeRef scroll, ScrollbarOptions options, source_location source)
    -> Element {
    const auto style = options.style ? *options.style : interactive_scrollbar_style(require(current_theme()));
    return scrollbar_overlay(rstd::move(viewport), rstd::move(scroll), options, style, true, source);
}
} // namespace vui::material3
