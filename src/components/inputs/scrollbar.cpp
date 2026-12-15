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
constexpr Color transparent { 0, 0, 0, 0 };
constexpr CubicBezier fade_easing { .4, 0, .2, 1 };

auto alpha(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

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
        return vertical ? Rect { right_to_left ? cross : edge, main, width, length } : Rect { main, edge, length, width };
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto size = rstd_try(context.measure_child(usize(), constraints));
        const auto rail = track(size);
        rstd_try(context.measure_child(usize(1),
                                       { Some(Scalar(rail.width)), Some(Scalar(rail.height)), rail.width, rail.height }));
        return Ok(size);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.place_child(usize(), { { 0, 0, size.width, size.height }, size, {} }));
        const auto rail = track(size);
        return context.place_child(usize(1), { rail, { rail.width, rail.height }, {} });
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
            return { centered ? space / 2 : align_start ? 0
                                                        : space,
                     0,
                     width,
                     size.height };
        }
        const auto height = min(thickness, size.height);
        const auto space = size.height - height;
        return { 0, centered ? space / 2 : space, size.width, height };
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

struct ScrollbarConfiguration {
    ScrollbarStyle style;
    bool interactive, vertical, right_to_left, fade;
    NodeRef rail, scroll;
};

struct ScrollbarPresentation {
    ScrollbarConfiguration configuration;
    UiSession *session {};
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
    Scalar opacity {};
    bool pending {};

    auto configure(UiDocument &document, const ScrollbarConfiguration &next) -> ComposeResult<empty>;
    auto attach(BehaviorContext &context, Weak<ScrollbarPresentation> self) -> ComposeResult<EffectLease>;

    auto axis(Point value) const -> Scalar { return configuration.vertical ? value.y : value.x; }
    auto axis(Size value) const -> Scalar { return configuration.vertical ? value.height : value.width; }
    auto available() const -> bool {
        return geometry && geometry->visible && geometry->bounds.width > 0 && geometry->bounds.height > 0 &&
               axis(Size { geometry->bounds.width, geometry->bounds.height }) >= configuration.style.minimum_thumb_length && metrics &&
               axis(metrics->viewport) > 0 && axis(metrics->maximum) > 0;
    }
    auto hovered() const -> bool {
        if (!configuration.interactive || !cursor || !geometry)
            return false;
        const auto local = geometry->local_to_reference.inverse();
        return local && Rect { 0, 0, geometry->bounds.width, geometry->bounds.height }.contains(local->map(*cursor));
    }
    auto held() const -> bool { return configuration.interactive && (hovered() || status.pressed); }
    auto appearance() const -> ScrollbarAppearance {
        const auto &style = configuration.style;
        const auto visible = available();
        const auto amount = visible ? (configuration.fade ? float(opacity) : 1.f) : 0.f;
        const auto color = !configuration.interactive ? style.thumb
                           : status.drag_moved        ? style.dragged_thumb
                           : status.thumb_pressed     ? style.pressed_thumb
                           : status.thumb_hovered     ? style.hovered_thumb
                                                      : style.thumb;
        const auto maximum = style.thickness - 2 * (style.thumb_cross_padding ? *style.thumb_cross_padding : 0);
        const auto thickness = configuration.interactive && !held() ? min(style.idle_thickness, maximum) : maximum;
        return { alpha(style.track, amount),
                 alpha(color, amount),
                 thickness,
                 configuration.interactive && amount > 0,
                 configuration.vertical,
                 configuration.vertical && configuration.right_to_left,
                 style.thumb_cross_padding.is_some() };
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
        return Ok(empty {});
    }

    auto publish(UiDocument &document) -> Result<empty, UiError> {
        auto next = appearance();
        if (published == Some(next))
            return Ok(empty {});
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
        return Ok(empty {});
    }

    auto queue_publish() -> Result<empty, UiError> {
        if (pending || published == Some(appearance()))
            return Ok(empty {});
        auto &document = session->document();
        const auto mount = rstd_try(document.mount_state(overlay));
        // A fade can queue paint just before composition removes the scrollbar in the same frame.
        rstd_try(document.defer([guard = lifetime.guard(), weak = receiver, generation = mount.generation](
                                    UiDocument &ui) -> Result<empty, UiError> {
            if (!guard.alive())
                return Ok(empty {});
            auto live = weak.upgrade();
            if (!live)
                return Ok(empty {});
            auto &state = *live->get();
            state.pending = false;
            const auto current = ui.mount_state(state.overlay);
            if (current.is_err() || current->generation != generation)
                return Ok(empty {});
            return state.publish(ui);
        }));
        pending = true;
        return Ok(empty {});
    }

    void show() {
        opacity = 1;
        fade_start = None();
        if (configuration.fade && !held())
            (void)session->motion().request(motion.id);
    }
    void refresh(bool was_available, bool was_held, bool scrolled = false) {
        if (!available()) {
            opacity = 0;
            fade_start = None();
        } else if (scrolled || (held() && (!was_held || !was_available))) {
            show();
        } else if (was_held && !held() && configuration.fade && opacity > 0) {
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
        if (!configuration.fade || !available() || held() || opacity == 0)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!fade_start)
            fade_start = Some(Serial(now + min(configuration.style.fade_delay_ns, ~Serial {} - now)));
        if (now < *fade_start) {
            rstd_try(context.request_tick(*fade_start));
            return Ok(MotionStatus::Running);
        }
        const auto elapsed = now - *fade_start;
        if (elapsed >= configuration.style.fade_duration_ns) {
            opacity = 0;
            rstd_try(queue_publish(), Err(MotionError::Unavailable));
            return Ok(MotionStatus::Idle);
        }
        opacity = 1 - fade_easing.sample(Scalar(elapsed) / Scalar(configuration.style.fade_duration_ns));
        rstd_try(queue_publish(), Err(MotionError::Unavailable));
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(now + min(min(interval, configuration.style.fade_duration_ns - elapsed), ~Serial {} - now)));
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
        pending = false;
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

auto ScrollbarPresentation::configure(UiDocument &document, const ScrollbarConfiguration &next) -> ComposeResult<empty> {
    const auto track = rstd_try(next.rail.id());
    const auto target = rstd_try(next.scroll.id());
    const auto was_available = available();
    const auto was_held = held();
    const auto style_changed = configuration.style != next.style || configuration.interactive != next.interactive ||
                               configuration.vertical != next.vertical || configuration.right_to_left != next.right_to_left ||
                               configuration.fade != next.fade;
    configuration = next;

    const auto track_changed = rail != track;
    if (track_changed) {
        rail = track;
        thumb = rstd_try(Scrollbar::handle(document, track), Err(effect_error(_e)));
        rail_paint = rstd_try(document.bind_paint(track, receiver.clone()), Err(effect_error(_e)));
        thumb_paint =
            rstd_try(document.bind_paint(thumb, receiver.clone()), Err(effect_error(_e)));
        wheel = rstd_try(session->input().pass_wheel_through(track), Err(effect_error(_e)));
        geometry = None();
        status = rstd_try(Scrollbar::status(document, track), Err(effect_error(_e)));
        published = None();
        geometry_observer =
            rstd_try(document.on_geometry_changed(track, overlay, [weak = receiver](const auto &geometry) {
                if (auto live = weak.upgrade()) {
                    auto &state = *live->get();
                    const auto was_available = state.available();
                    const auto was_held = state.held();
                    state.geometry = geometry;
                    state.refresh(was_available, was_held);
                }
            }),
                     Err(effect_error(_e)));
        status_observer =
            rstd_try(Scrollbar::on_status_changed(document, track, [weak = receiver](ScrollbarStatus status) {
                         if (auto live = weak.upgrade()) {
                             auto &state = *live->get();
                             const auto was_held = state.held();
                             state.status = status;
                             state.refresh(state.available(), was_held);
                         }
                     }),
                     Err(_e.ui ? effect_error(*_e.ui) : effect_error(_e.input.unwrap_or(InputError::Unavailable))));
    }

    if (track_changed || scroll != target || !metrics_observer.alive()) {
        if (!rstd_try(document.is_descendant(overlay, target), Err(effect_error(_e))))
            return Err(effect_error(UiError::InvalidId));
        rstd_try(Scrollbar::bind_scroll_view(document, track, target), Err(effect_error(_e)));
        scroll = target;
        const auto current = ScrollView::metrics(document, target);
        metrics = current.is_ok() ? Some(ViewportMetrics(*current)) : None<ViewportMetrics>();
        opacity = 0;
        fade_start = None();
        metrics_observer = rstd_try(
            ScrollView::on_metrics_changed(document, target, [weak = receiver](ViewportMetrics metrics) {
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

    if (style_changed && configuration.fade && opacity > 0 && !held())
        show();
    refresh(was_available, was_held);
    return Ok(empty {});
}

auto ScrollbarPresentation::attach(BehaviorContext &context, Weak<ScrollbarPresentation> self) -> ComposeResult<EffectLease> {
    auto &document = context.document();
    auto &input = context.session().input();
    session = &context.session();
    overlay = context.target();
    receiver = self.clone();
    lifetime = document.bindings().make();
    auto lease = EffectLease([weak = self.clone()] {
        if (auto live = weak.upgrade())
            live->get()->detach();
    });
    motion = rstd_try(session->motion().bind(self.clone()), Err(effect_error(UiError::Limit)));
    const auto move = [weak = self.clone(), &input](EventContext &, const RoutedEvent &event) {
        if (event.input.pointer_kind == PointerKind::Touch)
            return;
        if (auto live = weak.upgrade();
            live && live->get()->configuration.interactive &&
            (!input.captured(event.input.pointer, event.input.device) || live->get()->status.pressed))
            live->get()->observe_cursor(Some(Point(event.local)));
    };
    const auto guard = lifetime.guard();
    rstd_try(input.on(overlay, EventType::PointerMove, guard, move, RoutePhase::Capture),
             Err(effect_error(_e)));
    rstd_try(input.on(overlay, EventType::PointerEnter, guard, move), Err(effect_error(_e)));
    rstd_try(input.on(overlay, EventType::PointerLeave, guard, [weak = self.clone()](auto &, const auto &event) {
        if (event.input.pointer_kind != PointerKind::Touch)
            if (auto live = weak.upgrade())
                live->get()->observe_cursor(None());
    }),
             Err(effect_error(_e)));
    availability =
        rstd_try(input.on_pointer_availability_changed(overlay,
                                                       [weak = self.clone()](bool available) {
                                                           if (auto live = weak.upgrade(); live && !available)
                                                               live->get()->observe_cursor(None());
                                                       }),
                 Err(effect_error(_e)));
    rstd_try(configure(document, configuration));
    return Ok(rstd::move(lease));
}

namespace {
struct PresentScrollbar {
    using Node = ScrollbarPresentation;
    ScrollbarConfiguration configuration;

    auto create() const -> ComposeResult<Node> { return Ok(Node { configuration }); }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.session)
            rstd_try(state.configure(context.document(), configuration));
        else
            state.configuration = configuration;
        return Ok(empty {});
    }
};

auto scrollbar_overlay(Element viewport, NodeRef scroll, const ScrollbarOptions &options, ScrollbarStyle style,
                       bool interactive, source_location source) -> Element {
    if (!valid_style(style) || unsigned(options.axis) > unsigned(ScrollbarAxis::Vertical))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto vertical = options.axis == ScrollbarAxis::Vertical;
    const auto reverse = options.reverse_direction != (!vertical && options.right_to_left);
    auto overlay_style = NodeStyle { .layout = viewport.data().style.layout, .hit_self = false };
    overlay_style.layout.gap = overlay_style.layout.padding = 0;
    NodeRef rail;
    const auto thumb_style = NodeStyleBuilder {}.hit_self(false).build();
    const auto track_style = NodeStyleBuilder {}.hit_test_visible(false).build();
    auto track = compose::scrollbar(native(LayoutKind::Leaf).style(thumb_style),
                                    { .axis = options.axis,
                                      .minimum_handle = style.minimum_thumb_length,
                                      .reverse_scroll = reverse,
                                      .maximum_handle_fraction = style.maximum_thumb_fraction,
                                      .track_press = ScrollbarTrackPress::Jump,
                                      .focus_on_press = false })
                     .style(track_style)
                     .reference(rail);
    return element(ScrollbarOverlayLayout { style.thickness, style.main_axis_inset, style.cross_axis_inset, vertical, options.right_to_left },
                   elements({ rstd::move(viewport), rstd::move(track) }),
                   source)
        .style(overlay_style)
        .behavior(
            PresentScrollbar { { style, interactive, vertical, options.right_to_left, options.fade, rail, scroll } });
}
} // namespace

auto non_interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle {
    const auto thumb = alpha(theme.colors.get(ColorRole::Outline), .7f);
    return { thumb, thumb, thumb, thumb };
}

auto interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle {
    const auto outline = theme.colors.get(ColorRole::Outline);
    return { alpha(outline, .7f),
             alpha(outline, .8f),
             alpha(outline, .95f),
             alpha(outline, .95f),
             transparent,
             8,
             24,
             .9,
             2,
             2 };
}

auto non_interactive_scrollbar(ScrollbarArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &[viewport, scroll, options] = args;
    const auto style = options.style ? *options.style : non_interactive_scrollbar_style(current_theme());
    return scrollbar_overlay(rstd::move(viewport), rstd::move(scroll), options, style, false, source);
}

auto interactive_scrollbar(ScrollbarArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &[viewport, scroll, options] = args;
    const auto style = options.style ? *options.style : interactive_scrollbar_style(current_theme());
    return scrollbar_overlay(rstd::move(viewport), rstd::move(scroll), options, style, true, source);
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::interactive_scrollbar>;
