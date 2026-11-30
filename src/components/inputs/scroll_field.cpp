module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.scroll_field;
import :components.inputs.scroll_field_presentation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace vui::material3 {
namespace {
using ScrollFieldPage = long long;
constexpr Serial wheel_idle_ns = 100'000'000, frame_ns = 8'333'333;
constexpr Scalar fling_velocity = 400;
constexpr ScrollFieldPage max_slots_each_side = 1024;
constexpr PanOptions vertical_pan{.axis = PanAxis::Vertical};

auto nearest(Scalar page) -> ScrollFieldPage { return ScrollFieldPage(f64(page + .5).floor().to_primitive()); }

auto logical_option(ScrollFieldPage page, Index count) -> Index {
    const auto slot = page % ScrollFieldPage(count);
    return Index(slot < 0 ? slot + count : slot);
}

auto add_time(Serial time, Serial delay) -> Serial { return time + min(delay, ~Serial{} - time); }

auto bounded_delta(Scalar delta) -> Scalar { return min(Scalar(1'000'000), max(Scalar(-1'000'000), delta)); }

auto state_error(state::StateError error) -> UiError {
    if (error == state::StateError::Capacity)
        return UiError::Limit;
    if (error == state::StateError::WrongThread || error == state::StateError::Reentrant)
        return UiError::Routing;
    return UiError::InvalidValue;
}

auto default_label(Index index) -> String { return rstd::format("{:02}", index); }
}

struct ScrollFieldData {
    Index count;
    Rc<Scalar> position;
    ScrollFieldPage center, target;
    ScrollFieldStatus status;
    state::Graph graph;
    Option<state::Cell<ScrollFieldStatus>> status_signal;
    Option<state::Cell<ScrollFieldPage>> center_signal;
    Serial identity{new_session()}, time{};
    Option<Serial> wheel_deadline;
    SpringTransition spring;
    SpringSpec motion;
    UiSession *session{};
    UiId node;
    MotionId driver;
    bool dragging{};

    ScrollFieldData(Index item_count, Index initial)
        : count(item_count), position(make_rc<Scalar>(Scalar(initial))), center(initial), target(initial),
          status{initial, initial, false}, spring(Scalar(initial), .001, .02) {}

    auto publish(Scalar offset, bool moving) -> Result<empty, UiError> {
        const auto page = nearest(offset);
        const ScrollFieldStatus next{logical_option(page, count), logical_option(target, count), moving};
        const bool changed = offset != *position;
        if (changed && session)
            rstd_try(session->document().invalidate_layout(node));
        if (status == next && center == page) {
            *position.get() = offset;
            return Ok(empty{});
        }

        auto update = rstd_try(state::begin_update(graph.view()), Err(state_error(_e)));
        if (status != next)
            rstd_try(update.set(*status_signal, ScrollFieldStatus(next)), Err(state_error(_e)));
        if (center != page)
            rstd_try(update.set(*center_signal, ScrollFieldPage(page)), Err(state_error(_e)));
        const auto before = rstd::exchange(status, next);
        const auto previous_center = rstd::exchange(center, page);
        const auto previous_offset = rstd::exchange(*position.get(), offset);
        auto committed = update.commit();
        if (committed.is_err()) {
            status = before;
            center = previous_center;
            *position.get() = previous_offset;
            return Err(state_error(committed.unwrap_err()));
        }
        return Ok(empty{});
    }

    auto clock() const -> Serial {
        return session ? max(time, session->document().animation_sample_time().unwrap_or(time)) : time;
    }

    auto wake() -> Result<empty, UiError> {
        if (session)
            rstd_try(session->motion().request(driver), Err(UiError::Routing));
        return Ok(empty{});
    }

    auto select(ScrollFieldPage page, bool animated) -> Result<empty, UiError> {
        time = clock();
        dragging = false;
        wheel_deadline = None();
        target = page;
        if (!animated || !session) {
            spring.snap(Scalar(page), time);
            return publish(Scalar(page), false);
        }
        spring.retarget(Scalar(page), time, motion);
        const bool moving = spring.running(time);
        rstd_try(publish(spring.sample(time).value, moving));
        if (moving)
            return wake();
        return Ok(empty{});
    }

    auto select_logical(Index index, bool animated) -> Result<empty, UiError> {
        const auto current = nearest(*position);
        const auto in_cycle = min(index, count - 1);
        return select(current - logical_option(current, count) + in_cycle, animated);
    }

    auto follow(Scalar page) -> Result<empty, UiError> {
        time = clock();
        target = nearest(page);
        spring.snap(page, time);
        return publish(page, true);
    }

    auto wheel(Scalar pages, bool last) -> Result<empty, UiError> {
        rstd_try(follow(*position + bounded_delta(pages)));
        if (last)
            return select(target, true);
        wheel_deadline = Some(add_time(time, wheel_idle_ns));
        return wake();
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        if (dragging)
            return Ok(MotionStatus::Idle);
        if (wheel_deadline) {
            if (time < *wheel_deadline) {
                rstd_try(context.request_tick(*wheel_deadline));
                return Ok(MotionStatus::Running);
            }
            wheel_deadline = None();
            spring.retarget(Scalar(target), time, motion);
        }
        const bool moving = spring.running(time);
        rstd_try(publish(spring.sample(time).value, moving), Err(MotionError::Unavailable));
        if (!moving)
            return Ok(MotionStatus::Idle);
        rstd_try(context.request_tick(add_time(time, frame_ns)));
        return Ok(MotionStatus::Running);
    }
};

struct ScrollFieldAccess {
    static auto share(const ScrollFieldState &field) -> Rc<ScrollFieldData> { return field.data_.clone(); }
};

ScrollFieldState::ScrollFieldState(Rc<ScrollFieldData> data) : data_(rstd::move(data)) {}
ScrollFieldState::ScrollFieldState(const ScrollFieldState &) = default;
ScrollFieldState::ScrollFieldState(ScrollFieldState &&) noexcept = default;
auto ScrollFieldState::operator=(const ScrollFieldState &) -> ScrollFieldState & = default;
auto ScrollFieldState::operator=(ScrollFieldState &&) noexcept -> ScrollFieldState & = default;
ScrollFieldState::~ScrollFieldState() = default;

auto ScrollFieldState::create(Index count, Index initial) -> Result<ScrollFieldState, UiError> {
    if (count == 0)
        return Err(UiError::InvalidValue);
    auto data = make_rc<ScrollFieldData>(count, min(initial, count - 1));
    data.get()->status_signal = Some(rstd_try(data.get()->graph.cell(data->status), Err(state_error(_e))));
    data.get()->center_signal = Some(rstd_try(data.get()->graph.cell(data->center), Err(state_error(_e))));
    return Ok(ScrollFieldState(rstd::move(data)));
}

auto ScrollFieldState::item_count() const -> Index { return data_->count; }
auto ScrollFieldState::status() const -> ScrollFieldStatus { return data_->status; }
auto ScrollFieldState::status_value() const -> state::Value<ScrollFieldStatus> { return data_->status_signal->value(); }
auto ScrollFieldState::scroll_to_option(Index index) const -> Result<empty, UiError> {
    return data_.clone().get()->select_logical(index, false);
}
auto ScrollFieldState::animate_scroll_to_option(Index index) const -> Result<empty, UiError> {
    return data_.clone().get()->select_logical(index, true);
}

namespace {
struct ScrollFieldContact {
    PointerKey key;
    Point origin, last;
    bool captured{}, first_delta{}, moved{};
};
}

struct ScrollFieldInteraction {
    Rc<ScrollFieldData> data;
    Scalar pitch;
    bool enabled;
    PanRecognizer pan{vertical_pan};
    VelocityTracker velocity{};
    Option<ScrollFieldContact> contact;

    auto interactive() const -> bool { return enabled && data->count > 1; }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (!interactive())
            return InputDecision::reject();
        if (input.type == EventType::PointerDown) {
            if (contact || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary))
                return InputDecision::reject();
        } else if (!contact || contact->key != context.pointer()) {
            return InputDecision::reject();
        }
        return pan.observe(context, packet);
    }

    void cancel(InputContext &context, CancelReason reason) { pan.cancel(context, reason); }

    auto local_vector(Point delta) const -> Point {
        if (auto snapshot = data->session->input().snapshot()) {
            auto transform = snapshot->local_to_surface(data->node);
            if (transform.is_ok()) {
                if (auto inverse = transform->inverse()) {
                    const auto tip = inverse->map(delta), origin = inverse->map({});
                    return {tip.x - origin.x, tip.y - origin.y};
                }
            }
        }
        return delta;
    }

    void drag(const InputEvent &event) {
        if (!data->dragging)
            return;
        const auto at = event.position;
        const auto delta = contact->first_delta ? pan.over_slop(contact->key, at)
                                                : Point{at.x - contact->last.x, at.y - contact->last.y};
        contact->last = at;
        contact->first_delta = false;
        (void)data.get()->follow(*data->position - bounded_delta(local_vector(delta).y / pitch));
    }

    void reset() {
        if (!contact)
            return;
        velocity.remove(contact->key);
        contact = None();
        if (data->dragging)
            (void)data.get()->select(nearest(*data->position), true);
    }

    void wheel(EventContext &context, const InputEvent &input) {
        const auto delta = context.scroll_remaining().y;
        if (!finite(delta) || data->dragging)
            return;
        if (delta == 0) {
            if (data->wheel_deadline && input.scroll_phase == ScrollPhase::End)
                (void)data.get()->select(data->target, true);
            return;
        }
        if (input.scroll_unit == ScrollUnit::Lines || input.scroll_discrete) {
            const auto distance =
                f64(input.scroll_unit == ScrollUnit::Lines ? delta : delta / pitch).abs().to_primitive();
            const auto step = max(ScrollFieldPage(1), nearest(bounded_delta(distance))) * (delta > 0 ? 1 : -1);
            if (data.get()->select(data->target + step, true).is_err())
                return;
        } else if (data.get()->wheel(delta / pitch, input.scroll_phase == ScrollPhase::End).is_err()) {
            return;
        }
        context.consume_scroll({0, delta});
        if (context.scroll_remaining() == Point{})
            context.prevent_default();
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        if (!interactive() || event.target != event.current)
            return;
        const auto &input = event.input;
        if (input.type == EventType::Wheel) {
            wheel(context, input);
            return;
        }
        if (input.type == EventType::KeyDown || input.type == EventType::SemanticAction) {
            const bool keyboard = input.type == EventType::KeyDown;
            const auto action = keyboard                                              ? input.key == vui::Key::Down ? 1
                                                                                        : input.key == vui::Key::Up ? -1
                                                                                                                    : 0
                                : input.semantic_action == SemanticsAction::Increment ? 1
                                : input.semantic_action == SemanticsAction::Decrement ? -1
                                                                                      : 0;
            if (action && !context.default_prevented() && data.get()->select(data->target + action, true).is_ok()) {
                context.prevent_default();
                context.stop_propagation();
            }
            return;
        }
        const PointerKey key{input.device, input.pointer};
        const bool primary = input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary;
        if (input.type == EventType::PointerDown && !contact && primary && !context.default_prevented()) {
            contact = Some(ScrollFieldContact{key, input.position, input.position});
            velocity.add(input);
            return;
        }
        if (!contact || contact->key != key)
            return;
        switch (input.type) {
        case EventType::CaptureGained:
            contact->captured = contact->first_delta = true;
            data.get()->dragging = true;
            data.get()->wheel_deadline = None();
            (void)data.get()->follow(*data->position);
            return;
        case EventType::PointerMove:
            velocity.add(input);
            if (!contact->captured) {
                const auto x = input.position.x - contact->origin.x, y = input.position.y - contact->origin.y;
                contact->moved |= x * x + y * y >= vertical_pan.threshold * vertical_pan.threshold;
                return;
            }
            drag(input);
            break;
        case EventType::PointerUp:
            if (!primary)
                return;
            if (contact->captured && data->dragging) {
                if (!contact->first_delta)
                    drag(input);
                velocity.add(input);
                const auto speed = -local_vector(velocity.velocity(key).unwrap_or(Point{})).y;
                const auto offset = *data->position;
                const auto page = speed >= fling_velocity    ? ScrollFieldPage(f64(offset).floor().to_primitive()) + 1
                                  : speed <= -fling_velocity ? ScrollFieldPage(f64(offset).ceil().to_primitive()) - 1
                                                             : nearest(offset);
                (void)data.get()->select(page, true);
            } else if (!contact->captured && !contact->moved && context.hit_within() && !context.default_prevented()) {
                if (auto snapshot = data->session->input().snapshot()) {
                    if (const auto *node = snapshot->get(event.current)) {
                        const auto offset = (event.local.y - node->layout_bounds.height / 2) / pitch;
                        (void)data.get()->select(nearest(*data->position + offset), true);
                    }
                }
            }
            reset();
            break;
        case EventType::PointerCancel:
        case EventType::CaptureLost:
            reset();
            return;
        default:
            return;
        }
        context.prevent_default();
        context.stop_propagation();
    }
};
}

namespace rstd {
using vui::material3::ScrollFieldInteraction;

template <> struct Impl<vui::InputParticipant, ScrollFieldInteraction> : ImplBase<ScrollFieldInteraction> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};

template <> struct Impl<vui::Behavior, ScrollFieldInteraction> : ImplBase<ScrollFieldInteraction> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};

template <> struct Impl<vui::MotionDriver, ScrollFieldInteraction> : ImplBase<ScrollFieldInteraction> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().data.get()->sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct RunScrollField {
    using State = ScrollFieldInteraction;
    Rc<ScrollFieldData> data;
    Scalar pitch;
    SpringSpec motion;
    bool enabled;

    auto create() const -> State { return {data.clone(), pitch, enabled}; }

    auto update(State &state, BehaviorContext &) const -> ComposeResult<empty> {
        if (!enabled || pitch != state.pitch)
            state.reset();
        state.pitch = pitch;
        state.enabled = enabled;
        state.data.get()->motion = motion;
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        if (data->session)
            return Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue)));
        auto participant = rstd_try(context.session().input().arena().bind(context.target(), receiver.clone()), [&] {
            auto error = ComposeError(ComposeStage::Input);
            error.input = Some(_e);
            return Err(rstd::move(error));
        }());
        auto driver = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                               Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        auto &field = *state.data.get();
        field.session = &context.session();
        field.node = context.target();
        field.driver = driver.id;
        field.motion = motion;
        // A hoisted value can move to another session with a different clock.
        field.time = 0;
        field.spring = SpringTransition(*field.position, .001, .02);
        return Ok(EffectLease([data = state.data.clone(), participant = rstd::move(participant.binding),
                               motion = rstd::move(driver.binding)]() mutable {
            participant.disconnect();
            motion.disconnect();
            data.get()->session = nullptr;
            (void)data.get()->select(data->target, false);
        }));
    }
};
}

auto scroll_field(ScrollFieldState state, String label, ScrollFieldOptions options, ScrollFieldSlots slots,
                  source_location source) -> Element {
    require(finite(options.width) && options.width > 0 && finite(options.height) && options.height > 0 &&
                finite(options.item_height) && options.item_height > 0 &&
                options.height / options.item_height <= 2 * Scalar(max_slots_each_side - 2),
            "invalid scroll field dimensions"_str, source);
    const auto theme = require(current_theme(), source);
    const auto colors = options.colors.unwrap_or(scroll_field_colors(theme));
    const auto shape = options.shape.unwrap_or(theme.shapes.large);
    const auto data = ScrollFieldAccess::share(state);
    const auto center = compose::read(data->center_signal->value()).value();
    const auto status = compose::read(state.status_value()).value();
    const auto radius = ScrollFieldPage(f64(options.height / (2 * options.item_height)).ceil().to_primitive()) + 2;
    const auto first = center - radius;
    Vec<Element> items;
    for (auto page = first; page <= center + radius; ++page) {
        const auto index = logical_option(page, state.item_count());
        const auto scope = scroll_field_item_scope(index, page == center, options.enabled, theme, colors);
        auto key = compose::Key{Serial(page)};
        auto item = slots.item ? slots.item->compose(key, scope, source)
                               : scroll_field_default_item(default_label(index), scope, theme, colors, source);
        items.push(rstd::move(item).key(rstd::move(key)));
    }

    auto wheel = scroll_field_presentation(rstd::move(items), first, data->position.clone(), options, colors, shape,
                                           theme.colors.secondary, source);
    auto semantics = SemanticsProperties{.role = SemanticsRole::Slider,
                                         .label = rstd::move(label),
                                         .value = slots.describe ? (*slots.describe)(status.target_option)
                                                                 : rstd::format("{}", status.target_option),
                                         .merge_descendants = true};
    if (state.item_count() > 1)
        semantics.progress =
            Some(SemanticsProgress{0, Scalar(state.item_count() - 1), Some(Scalar(status.target_option))});
    if (options.enabled) {
        semantics.actions = semantics_action_mask(SemanticsAction::Focus);
        if (state.item_count() > 1)
            semantics.actions |=
                semantics_action_mask(SemanticsAction::Increment) | semantics_action_mask(SemanticsAction::Decrement);
    }
    return with_semantics(rstd::move(wheel).behavior(compose::Key{Serial(data->identity)},
                                                     RunScrollField{data.clone(), options.item_height,
                                                                    theme.motion.fast_spatial, options.enabled}),
                          rstd::move(semantics));
}
}
