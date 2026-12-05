module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.carousel.carousel;
import :components.carousel.strategy;
import vui.controls;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::make_rc;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
struct CarouselRequest {
    Index item;
    bool animated {};
};
struct CarouselWindow {
    Index first {}, count {};
    friend auto operator==(const CarouselWindow &, const CarouselWindow &) -> bool = default;
};
struct CarouselRuntime;

auto effective_snap(const CarouselOptions &options) -> CarouselSnap {
    if (options.snap != CarouselSnap::Default)
        return options.snap;
    return options.variant == CarouselVariant::Uncontained ? CarouselSnap::None : CarouselSnap::SingleAdvance;
}

auto parent_of(UiDocument &document, UiId node) -> Result<UiId, UiError> {
    auto relation = rstd_try(document.parent_relation(node));
    return relation ? Result<UiId, UiError>(Ok(relation->parent)) : Result<UiId, UiError>(Err(UiError::InvalidId));
}
}

struct CarouselData {
    Serial identity { new_session() };
    state::Graph graph;
    state::Cell<CarouselStatus> status_signal;
    CarouselStatus status;
    Option<CarouselRequest> request;
    Weak<CarouselRuntime> owner;

    explicit CarouselData(Index item)
        : status_signal(graph.cell(CarouselStatus {}).unwrap()), request(Some(CarouselRequest { item })) {}

    auto publish(CarouselStatus next) -> Result<empty, UiError> {
        if (status == next)
            return Ok(empty {});
        const auto previous = rstd::exchange(status, next);
        if (status_signal.set(CarouselStatus(next)).is_err()) {
            status = previous;
            return Err(UiError::InvalidValue);
        }
        return Ok(empty {});
    }
};

namespace {
struct CarouselRuntime {
    Rc<CarouselData> state;
    CarouselOptions options;
    Index count {};
    CarouselGeometry geometry;
    Scalar physical_offset {}, displayed_offset {}, cross_size {};
    Option<CarouselGeometry> measured;
    Option<Index> requested_selection;
    Option<ScrollAnimation> active_jump;
    Option<Index> reanchor;
    Option<State<CarouselWindow>> window;
    CarouselWindow committed_window;
    Option<Binding> observed, semantic_action, key_action;
    UiDocument *document {};
    UiId node, viewport, scroll;
    bool refresh_queued {}, geometry_dirty { true };

    explicit CarouselRuntime(Rc<CarouselData> data) : state(rstd::move(data)) {}

    auto vertical() const -> bool { return options.orientation == CarouselOrientation::Vertical; }
    auto reversed() const -> bool { return !vertical() && options.right_to_left; }
    auto main(Size value) const -> Scalar { return vertical() ? value.height : value.width; }
    auto main(Point value) const -> Scalar { return vertical() ? value.y : value.x; }
    auto cross(Size value) const -> Scalar { return vertical() ? value.width : value.height; }
    auto size(Scalar along, Scalar across) const -> Size {
        return vertical() ? Size { across, along } : Size { along, across };
    }
    auto point(Scalar along) const -> Point { return vertical() ? Point { 0, along } : Point { along, 0 }; }
    auto rect(Scalar along, Scalar extent) const -> Rect {
        return vertical() ? Rect { 0, along, cross_size, extent } : Rect { along, 0, extent, cross_size };
    }
    auto logical(Scalar position) const -> Scalar { return reversed() ? geometry.maximum - position : position; }
    auto physical(Scalar position) const -> Scalar { return logical(position); }

    auto display_item(Index index) const -> CarouselItemGeometry {
        auto item = geometry.item(index, displayed_offset);
        if (reversed())
            item.start = geometry.viewport - item.start - item.extent;
        return item;
    }

    auto info(Index index) const -> Option<CarouselItemInfo> {
        if (index >= count)
            return None();
        const auto item = display_item(index);
        const auto start = max(Scalar(0), item.start);
        const auto end = min(geometry.viewport, item.start + item.extent);
        if (end <= start)
            return None();
        return Some(CarouselItemInfo { rect(start, end - start), item.extent, geometry.item_extent });
    }

    auto configure(const CarouselOptions &next, Index next_count, State<CarouselWindow> observation)
        -> Result<empty, UiError> {
        window = Some(rstd::move(observation));
        if (count == next_count && options == next)
            return Ok(empty {});
        geometry_dirty = true;
        options = next;
        count = next_count;
        if (document)
            return document->invalidate_layout(node);
        return Ok(empty {});
    }

    auto measure_geometry(Scalar viewport_size, bool intrinsic) -> CarouselGeometry {
        if (intrinsic)
            return carousel_geometry(options, viewport_size, count);
        if (!measured || measured->viewport != viewport_size || geometry_dirty) {
            measured = Some(carousel_geometry(options, viewport_size, count));
            geometry_dirty = false;
            reanchor = Some(Index(state->status.current_item));
            if (document)
                (void)document->invalidate_viewport_observation(viewport);
        }
        return *measured;
    }

    auto sync_position(ViewportMetrics metrics) -> Result<empty, UiError> {
        const auto next_offset = main(metrics.offset);
        const auto next_position = min(geometry.maximum, max(Scalar(0), logical(next_offset)));
        const auto next_cross = cross(metrics.viewport);
        if (physical_offset != next_offset || displayed_offset != next_position || cross_size != next_cross) {
            physical_offset = next_offset;
            displayed_offset = next_position;
            cross_size = next_cross;
            rstd_try(document->invalidate_placement(node));
        }

        auto current = count ? geometry.nearest(next_position) : Index(0);
        if (active_jump && active_jump->status() != ScrollAnimationStatus::Running)
            active_jump = None();
        if (requested_selection && *requested_selection < count) {
            const auto target = geometry.snap(*requested_selection);
            if (f64(target - next_position).abs().to_primitive() < .001)
                current = *requested_selection;
            else if (!active_jump)
                requested_selection = None();
        }
        rstd_try(state.get()->publish({ current, count, next_position > .001, next_position + .001 < geometry.maximum }));
        if (!window)
            return Ok(empty {});
        const auto first = count && geometry.item_extent > 0 ? geometry.first_candidate(next_position) : Index(0);
        const auto last = count && geometry.item_extent > 0 ? geometry.last_candidate(next_position) : Index(0);
        const CarouselWindow next { first, count && geometry.item_extent > 0 ? last - first + 1 : Index(0) };
        if (next.count > 4096)
            return Err(UiError::Limit);
        if (committed_window != next) {
            rstd_try(window->set(next), Err(UiError::Routing));
            committed_window = next;
        }
        return Ok(empty {});
    }

    auto refresh() -> Result<empty, UiError> {
        auto metrics = rstd_try(ScrollView::metrics(*document, scroll));
        bool needs_layout {};
        if (reanchor && measured) {
            geometry = *measured;
            needs_layout = true;
            if (geometry.item_extent <= 0 && !state->request)
                state.get()->request = Some(CarouselRequest { *reanchor });
            if (geometry.item_extent <= 0)
                reanchor = None();
        }
        if (!count) {
            reanchor = None();
            requested_selection = None();
        } else if (geometry.item_extent > 0) {
            auto request = state->request ? state->request
                           : reanchor     ? Some(CarouselRequest { *reanchor })
                                          : None<CarouselRequest>();
            if (request) {
                const auto index = min(request->item, count - 1);
                const auto target = point(physical(geometry.snap(index)));
                requested_selection = Some(Index(index));
                const bool animate = request->animated && !reanchor && metrics.offset != target;
                if (animate) {
                    const auto distance = main(target) - main(metrics.offset);
                    const auto lead = max(geometry.viewport, geometry.item_extent + geometry.spacing);
                    if (f64(distance).abs().to_primitive() > 3 * lead) {
                        const auto signed_lead = f64(lead).copysign(f64(distance)).to_primitive();
                        rstd_try(ScrollView::set_offset(*document, scroll, point(main(target) - signed_lead)));
                    }
                    active_jump = Some(rstd_try(ScrollView::animate_offset(*document, scroll, target, 250'000'000)));
                    metrics = rstd_try(ScrollView::metrics(*document, scroll));
                } else {
                    active_jump = None();
                    rstd_try(ScrollView::set_offset(*document, scroll, target));
                    metrics.offset = target;
                }
                state.get()->request = None();
                reanchor = None();
            }
        }
        if (needs_layout)
            rstd_try(document->invalidate_placement(node));
        return sync_position(metrics);
    }

    auto schedule(const Rc<CarouselRuntime> &owner) -> Result<empty, UiError> {
        if (!document || refresh_queued)
            return Ok(empty {});
        rstd_try(document->defer([weak = owner.downgrade()](UiDocument &) -> Result<empty, UiError> {
            auto live = weak.upgrade();
            if (!live || !(*live)->document)
                return Ok(empty {});
            auto &runtime = *live->get();
            runtime.refresh_queued = false;
            auto updated = runtime.refresh();
            if (updated.is_err() && updated.unwrap_err() == UiError::LayoutPending)
                return runtime.document->invalidate_viewport_observation(runtime.viewport);
            return updated;
        }));
        refresh_queued = true;
        return Ok(empty {});
    }

    auto snap(const ScrollSnapRequest &request) const -> Option<Point> {
        if (!count || geometry.item_extent <= 0)
            return None();
        const auto position = logical(main(request.proposed));
        auto index = geometry.nearest(position);
        if (effective_snap(options) == CarouselSnap::SingleAdvance) {
            const auto velocity = main(request.velocity) * (reversed() ? -1 : 1);
            const auto projected = position + velocity * .12;
            if (index + 1 < count && geometry.nearest(projected) > index)
                ++index;
            else if (index && geometry.nearest(projected) < index)
                --index;
        }
        return Some(point(physical(geometry.snap(index))));
    }

    auto interactive_target(const InputEvent &event) const -> Option<Index> {
        const auto current = state->request                       ? min(state->request->item, count - 1)
                             : active_jump && requested_selection ? *requested_selection
                                                                  : state->status.current_item;
        if (event.type == EventType::SemanticAction) {
            if (event.semantic_action == SemanticsAction::ScrollToPosition && event.semantic_position) {
                const auto position = *event.semantic_position;
                const auto axis = vertical() ? position.row : position.column;
                const auto across = vertical() ? position.column : position.row;
                return !across && axis < count ? Some(Index(axis)) : None<Index>();
            }
            if (event.semantic_action == SemanticsAction::ScrollForward && state->status.can_scroll_forward)
                return Some(min(current + 1, count - 1));
            if (event.semantic_action == SemanticsAction::ScrollBackward && state->status.can_scroll_backward)
                return Some(current ? current - 1 : Index(0));
            return None();
        }
        if (event.modifiers.control || event.modifiers.alt || event.modifiers.meta)
            return None();
        if (event.key == Key::Home)
            return Some(Index(0));
        if (event.key == Key::End)
            return Some(count - 1);
        const auto leading = vertical() ? Key::Up : reversed() ? Key::Right
                                                               : Key::Left;
        const auto trailing = vertical() ? Key::Down : reversed() ? Key::Left
                                                                  : Key::Right;
        if (event.key == leading && state->status.can_scroll_backward)
            return Some(current ? current - 1 : Index(0));
        if (event.key == trailing && state->status.can_scroll_forward)
            return Some(min(current + 1, count - 1));
        return None();
    }

    void interact(const Rc<CarouselRuntime> &owner, EventContext &context, const RoutedEvent &event) {
        if (!options.user_scroll_enabled || !count || event.target != event.current || context.default_prevented())
            return;
        if (auto target = interactive_target(event.input); target) {
            state.get()->request = Some(CarouselRequest { *target, true });
            if (schedule(owner).is_ok())
                context.prevent_default();
        }
    }

    auto attach(const Rc<CarouselRuntime> &owner, UiSession &session, UiId content) -> Result<empty, UiError> {
        if (state->owner.upgrade())
            return Err(UiError::PropertyOwned);
        auto &ui = session.document();
        const auto view = rstd_try(parent_of(ui, content));
        const auto root = rstd_try(parent_of(ui, view));
        const auto weak = owner.downgrade();
        auto metrics = rstd_try(ScrollView::on_metrics_changed(ui, root, [weak](ViewportMetrics) {
            if (auto live = weak.upgrade(); live)
                (void)live->get()->schedule(*live);
        }));
        auto bind = [&](EventType type) -> Result<Binding, UiError> {
            auto binding = ui.bindings().make();
            rstd_try(session.input().on(
                         root,
                         type,
                         binding.guard(),
                         [weak](EventContext &context, const RoutedEvent &event) {
                             if (auto live = weak.upgrade(); live)
                                 live->get()->interact(*live, context, event);
                         },
                         RoutePhase::Target),
                     Err(UiError::Routing));
            return Ok(rstd::move(binding));
        };
        auto semantics = rstd_try(bind(EventType::SemanticAction));
        auto keyboard = rstd_try(bind(EventType::KeyDown));
        rstd_try(ScrollView::set_snap_layout(
            ui,
            root,
            Some(Box<ScrollSnapLayout>::make([weak](const ScrollSnapRequest &request) -> Option<Point> {
                auto live = weak.upgrade();
                return live ? (*live)->snap(request) : None<Point>();
            }))));
        rstd_try(ui.set_viewport_requires_bounds(view, true));
        observed = Some(rstd::move(metrics));
        semantic_action = Some(rstd::move(semantics));
        key_action = Some(rstd::move(keyboard));
        node = content;
        viewport = view;
        scroll = root;
        document = &ui;
        state.get()->owner = weak;
        return Ok(empty {});
    }

    void detach() {
        observed = None();
        semantic_action = None();
        key_action = None();
        document = nullptr;
        refresh_queued = false;
        if (!state->request)
            state.get()->request = Some(CarouselRequest { state->status.current_item });
        state.get()->owner = {};
    }
};

struct CarouselMaskLayout {
    Rc<CarouselRuntime> runtime;
    ShapeSpec shape;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto &value = *runtime;
        const auto full = value.measured ? value.measured->item_extent : value.geometry.item_extent;
        const auto width = limits.max_width.unwrap_or(limits.min_width);
        const auto height = limits.max_height.unwrap_or(limits.min_height);
        const auto natural = value.size(full, value.cross(Size { width, height }));
        rstd_try(context.measure_child(
            usize(),
            { Some(Scalar(natural.width)), Some(Scalar(natural.height)), natural.width, natural.height }));
        return Ok(Size { width, height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto full = rstd_try(context.desired_child(usize()));
        const auto start = (runtime->main(size) - runtime->main(full)) / 2;
        const auto slot =
            runtime->vertical() ? Rect { 0, start, full.width, full.height } : Rect { start, 0, full.width, full.height };
        rstd_try(context.arrange_child(usize(), slot));
        return context.set_clip({ true, shape.resolve({ 0, 0, size.width, size.height }, runtime->reversed()) });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct CarouselBody {
    Rc<CarouselRuntime> runtime;
    Index first;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        auto parent = context.parent_viewport_constraints().unwrap_or(limits);
        const auto horizontal = !runtime->vertical();
        const auto view = horizontal ? parent.max_width.unwrap_or(max(parent.min_width, Scalar(360)))
                                     : parent.max_height.unwrap_or(runtime->options.height);
        const auto across = horizontal ? limits.max_height.unwrap_or(runtime->options.height)
                                       : limits.max_width.unwrap_or(max(limits.min_width, Scalar(360)));
        const auto intrinsic = context.measuring_intrinsics();
        const auto geometry = runtime.get()->measure_geometry(view, intrinsic);
        const auto desired = runtime->size(view + geometry.maximum, across);
        if (!desired.valid())
            return Err(UiError::InvalidValue);
        if (!intrinsic) {
            const auto item = runtime->size(geometry.item_extent, across);
            for (usize i {}; i < context.child_count(); ++i)
                rstd_try(context.measure_child(i, { Some(Scalar(item.width)), Some(Scalar(item.height)) }));
        }
        return Ok(desired);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto &geometry = runtime->geometry;
        for (usize i {}; i < context.child_count(); ++i) {
            const auto index = first + Index(i.to_primitive());
            const auto item = index < runtime->count && geometry.item_extent > 0 ? runtime->display_item(index)
                                                                                 : CarouselItemGeometry {};
            const auto start = item.start + runtime->physical_offset;
            const auto across = runtime->cross(size);
            const auto bounds =
                runtime->vertical() ? Rect { 0, start, across, item.extent } : Rect { start, 0, item.extent, across };
            rstd_try(context.arrange_child(i, bounds));
        }
        return Ok(empty {});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        context.on_mount([runtime = runtime.clone(),
                          target = context.target()](CommittedContext &context) mutable -> ComposeResult<EffectLease> {
            const auto node = rstd_try(context.resolve(target));
            rstd_try(runtime.get()->attach(runtime, context.session(), node),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            return Ok(EffectLease([runtime]() mutable {
                runtime.get()->detach();
            }));
        });
        return Ok(node);
    }
};

auto request_item(Rc<CarouselData> data, Index index, bool animated) -> Result<empty, UiError> {
    auto request = Some(CarouselRequest { index, animated });
    if (auto owner = data->owner.upgrade(); owner) {
        const auto before = rstd::exchange(data.get()->request, request);
        if (auto scheduled = owner->get()->schedule(*owner); scheduled.is_err()) {
            data.get()->request = before;
            return scheduled;
        }
        return Ok(empty {});
    }
    if (data->status.item_count) {
        auto next = data->status;
        next.current_item = min(index, next.item_count - 1);
        next.can_scroll_backward = next.current_item > 0;
        next.can_scroll_forward = next.current_item + 1 < next.item_count;
        rstd_try(data.get()->publish(next));
    }
    data.get()->request = request;
    return Ok(empty {});
}
}

struct CarouselAccess {
    static auto share(const CarouselState &state) -> Rc<CarouselData> { return state.data_.clone(); }
};

CarouselState::CarouselState(Index initial_item) : data_(make_rc<CarouselData>(initial_item)) {}
CarouselState::CarouselState(const CarouselState &) = default;
CarouselState::CarouselState(CarouselState &&) noexcept = default;
auto CarouselState::operator=(const CarouselState &) -> CarouselState & = default;
auto CarouselState::operator=(CarouselState &&) noexcept -> CarouselState & = default;
CarouselState::~CarouselState() = default;
auto CarouselState::status() const -> CarouselStatus { return data_->status; }
auto CarouselState::status_value() const -> state::Value<CarouselStatus> { return data_->status_signal.value(); }
auto CarouselState::item_info(Index index) const -> Option<CarouselItemInfo> {
    auto owner = data_->owner.upgrade();
    return owner ? (*owner)->info(index) : None<CarouselItemInfo>();
}
auto CarouselState::scroll_to_item(Index index) const -> Result<empty, UiError> {
    return request_item(data_.clone(), index, false);
}
auto CarouselState::animate_scroll_to_item(Index index) const -> Result<empty, UiError> {
    return request_item(data_.clone(), index, true);
}

auto carousel(CarouselState state, Index item_count, CarouselItem item, CarouselOptions options,
              Option<CarouselItemKey> key, source_location source) -> Element {
    const auto nonnegative = [](Scalar value) {
        return finite(value) && value >= 0;
    };
    require(finite(options.height) && options.height > 0 && nonnegative(options.preferred_item_size) &&
                nonnegative(options.item_spacing) && nonnegative(options.before_padding) &&
                nonnegative(options.after_padding) && finite(options.min_small_item_size) &&
                options.min_small_item_size > 0 && finite(options.max_small_item_size) &&
                options.max_small_item_size >= options.min_small_item_size,
            "invalid carousel dimensions"_str,
            source);
    const auto data = CarouselAccess::share(state);
    auto remembered = compose::remember<Rc<CarouselRuntime>>(EffectKeys { compose::Key { Serial(data->identity) } },
                                                             [data] {
                                                                 return make_rc<CarouselRuntime>(data);
                                                             });
    auto runtime = require(remembered.get(), source)->clone();
    auto window_state = compose::state(CarouselWindow {});
    const auto window = compose::read(window_state.value()).value();
    const auto theme = require(current_theme(), source);
    const auto shape = options.shape.unwrap_or(theme.shapes.extra_large);
    const auto vertical = options.orientation == CarouselOrientation::Vertical;
    Vec<Element> children;
    const auto end = min(window.first + window.count, item_count);
    for (auto index = window.first; index < end; ++index) {
        auto identity = key ? (*key)(index) : compose::Key { Serial(index) };
        auto content = item.compose(compose::Key(identity), index, source);
        Vec<Element> contents;
        contents.push(rstd::move(content));
        auto mask = element(CarouselMaskLayout { runtime.clone(), shape }, rstd::move(contents), source)
                        .key(rstd::move(identity))
                        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
        children.push(rstd::move(mask));
    }
    compose::on_commit(
        [runtime, options, item_count, window_state](CommittedContext &) mutable -> ComposeResult<empty> {
            rstd_try(runtime.get()->configure(options, item_count, window_state),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            return Ok(empty {});
        });

    auto body = element(CarouselBody { runtime, window.first }, rstd::move(children), source);
    const auto snap = effective_snap(options);
    ScrollStyle scroll { .axes = { !vertical, vertical },
                         .motion = { .enabled = true,
                                     .inertia = true,
                                     .deceleration_rate = snap == CarouselSnap::SingleAdvance ? 0 : .135,
                                     .snap = { .alignment = snap == CarouselSnap::None ? ScrollSnapAlignment::None
                                                                                       : ScrollSnapAlignment::Start } },
                         .user_scroll_enabled = options.user_scroll_enabled,
                         .reverse_semantics = !vertical && options.right_to_left };
    auto element = scroll_view(rstd::move(body), scroll, source)
                       .style(NodeStyleBuilder {}.height(options.height).horizontal(Alignment::Stretch).build());
    auto actions = 0u;
    if (options.user_scroll_enabled && item_count)
        actions = semantics_action_mask(SemanticsAction::Focus) |
                  semantics_action_mask(SemanticsAction::ScrollForward) |
                  semantics_action_mask(SemanticsAction::ScrollBackward) |
                  semantics_action_mask(SemanticsAction::ScrollToPosition);
    auto collection = SemanticsCollection { .rows = Some(vertical ? item_count : Index(1)),
                                            .columns = Some(vertical ? Index(1) : item_count),
                                            .horizontal = !vertical };
    if (options.user_scroll_enabled && item_count)
        element = focusable(rstd::move(element), Focusability::SystemDefined);
    return with_semantics(rstd::move(element),
                          { .role = SemanticsRole::ScrollArea, .actions = actions, .collection = Some(collection) })
        .key(compose::Key { Serial(data->identity) });
}
}
