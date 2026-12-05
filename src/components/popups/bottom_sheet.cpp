module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.bottom_sheet;
import :components.popups.popup_surface;
import :components.popups.sheet_motion;
import vui.material3.tokens.components;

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
using namespace tokens::SheetBottomTokens;
using enum BottomSheetValue;
constexpr Scalar handle_hit_height = 48;
constexpr Scalar positional_threshold = 56, velocity_threshold = 125;
constexpr PanOptions sheet_pan{.axis = PanAxis::Vertical};

auto clamp(Scalar value, Scalar low, Scalar high) -> Scalar { return min(high, max(low, value)); }

auto normalize(BottomSheetValue value, const BottomSheetOptions &options, bool modal, source_location source)
    -> BottomSheetValue {
    require(value == Hidden || value == PartiallyExpanded || value == Expanded, "invalid bottom sheet value"_str,
            source);
    require(finite(options.max_width) && options.max_width > 0 && finite(options.peek_height) &&
                options.peek_height >= 0 && (!options.container_color || options.container_color->valid()) &&
                (!options.wide_side_margin || (finite(*options.wide_side_margin) && *options.wide_side_margin >= 0)) &&
                finite(options.top_margin) && options.top_margin >= 0,
            "invalid bottom sheet options"_str, source);
    return value == PartiallyExpanded && (!options.allow_partial || (!modal && options.peek_height == 0)) ? Expanded
                                                                                                          : value;
}

struct BottomAnchors {
    Scalar height{}, partial{};
    bool allow_partial{}, hide_on_drag{};
    Scalar overflow{}, scroll{};

    auto has_partial() const -> bool { return allow_partial && partial > 0 && partial < height; }

    auto visible_at(Scalar progress) const -> Scalar {
        return progress <= 1 ? partial * clamp(progress, 0, 1)
                             : partial + (height - partial) * clamp(progress - 1, 0, 1);
    }

    auto progress_at(Scalar visible) const -> Scalar {
        if (visible <= 0)
            return 0;
        if (visible >= height)
            return 2;
        if (visible <= partial)
            return visible / partial;
        return 1 + (visible - partial) / (height - partial);
    }

    auto drag_min() const -> Scalar { return hide_on_drag ? 0 : has_partial() ? partial : height; }

    auto past_dismiss_threshold(Scalar visible, Scalar speed) const -> bool {
        const auto down = height - visible;
        return down > .5 && speed <= 0 && down - speed * .1 >= height * .25;
    }

    auto tap_from(BottomSheetValue value) const -> BottomSheetValue {
        if (value != Expanded)
            return Expanded;
        if (has_partial())
            return PartiallyExpanded;
        return hide_on_drag ? Hidden : Expanded;
    }

    auto settle(Scalar visible, Scalar initial, Scalar speed) const -> BottomSheetValue {
        if (height <= 0 || visible <= 0)
            return hide_on_drag ? Hidden : Expanded;
        if (visible >= height)
            return Expanded;
        const bool has_peek = has_partial();
        const auto low = has_peek && visible >= partial ? partial : Scalar(0);
        const auto high = has_peek && visible < partial ? partial : height;
        const auto lower = low == 0 ? Hidden : PartiallyExpanded;
        const auto upper = high == height ? Expanded : PartiallyExpanded;
        if (f64(speed).abs().to_primitive() >= velocity_threshold) {
            if (speed > 0)
                return upper;
            if (visible == partial && has_peek && hide_on_drag)
                return Hidden;
            return lower;
        }
        if (visible == low)
            return lower;
        const auto threshold = min(positional_threshold, (high - low) / 2);
        if (initial > visible)
            return visible <= high - threshold ? lower : upper;
        return visible >= low + threshold ? upper : lower;
    }
};

template <class Layout> struct SheetElement {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

struct BottomStageLayout {
    Rc<SheetMotionFrame> frame;
    Rc<BottomAnchors> anchors;
    Scalar max_width, peek_height;
    Option<Scalar> wide_side_margin;
    Scalar top_margin;
    bool allow_partial, modal, has_body, scroll_content, hide_on_drag;

    auto sheet_width(Scalar available) const -> Scalar {
        if (wide_side_margin && (available - max_width) / 2 < *wide_side_margin)
            return available;
        return min(max_width, available);
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto pane_index = usize(has_body);
        Size body{}, pane{};
        if (has_body)
            body = rstd_try(context.measure_child(usize(), {limits.max_width, limits.max_height}));
        if (context.child_count() > pane_index) {
            const auto width = limits.max_width ? sheet_width(*limits.max_width) : max_width;
            const auto height = !scroll_content && limits.max_height
                                    ? Some(max(Scalar(0), *limits.max_height - top_margin))
                                    : None<Scalar>();
            const auto minimum = context.measuring_intrinsics() ? Scalar(0) : width;
            pane = rstd_try(context.measure_child(pane_index, {Some(Scalar(width)), height, minimum, 0}));
        }
        const auto width = max(limits.min_width, max(body.width, pane.width));
        const auto pane_height = pane.height > 0 ? pane.height + top_margin : Scalar(0);
        const auto height = max(limits.min_height,
                                max(body.height, min(pane_height, limits.max_height.unwrap_or(pane_height))));
        if (context.measuring_intrinsics())
            return Ok(Size{width, height});
        return Ok(Size{limits.max_width.unwrap_or(width), limits.max_height.unwrap_or(height)});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto pane_index = usize(has_body);
        if (has_body)
            rstd_try(context.arrange_child(usize(), {0, 0, size.width, size.height}));
        if (context.child_count() == pane_index) {
            *anchors.get() = {};
            return context.set_clip({});
        }
        const auto pane = rstd_try(context.desired_child(pane_index));
        const auto width = min(pane.width, size.width);
        const auto height = min(pane.height, max(Scalar(0), size.height - top_margin));
        const auto panel_height = scroll_content ? pane.height : height;
        const auto partial = allow_partial && !modal ? min(peek_height, height) : height / 2;
        const auto overflow = panel_height - height;
        *anchors.get() = {height, partial, allow_partial, hide_on_drag, overflow, min(anchors->scroll, overflow)};
        const auto visible = anchors->visible_at(frame->value);
        const auto scroll = height > 0 ? anchors->scroll * (visible / height) : Scalar(0);
        rstd_try(context.arrange_child(pane_index,
                                      {(size.width - width) / 2, size.height - visible - scroll, width, panel_height}));
        return context.set_clip({true, Shape::rectangle({0, 0, size.width, size.height})});
    }
};

struct BottomContentLayout {
    ShapeSpec shape;
    bool has_handle;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        Size handle{};
        if (has_handle)
            handle = rstd_try(context.measure_child(usize(), {limits.max_width, limits.max_height}));
        auto height = limits.max_height ? Some(max(Scalar(0), *limits.max_height - handle.height)) : None<Scalar>();
        const auto content = rstd_try(context.measure_child(usize(has_handle), {limits.max_width, height}));
        return Ok(Size{max(limits.min_width, max(content.width, handle.width)),
                       max(limits.min_height, handle.height + content.height)});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Scalar handle_height{};
        if (has_handle) {
            const auto handle = rstd_try(context.desired_child(usize()));
            handle_height = min(size.height, handle.height);
            rstd_try(context.arrange_child(usize(), {(size.width - min(size.width, handle.width)) / 2, 0,
                                                     min(size.width, handle.width), handle_height}));
        }
        rstd_try(context.arrange_child(usize(has_handle), {0, handle_height, size.width, size.height - handle_height}));
        return context.set_clip({true, shape.resolve({0, 0, size.width, size.height})});
    }
};

struct BottomDragContact {
    PointerKey key;
    Point origin;
    Scalar last_y{}, initial{};
    bool dragging{}, moved{}, first_delta{};
};
}

struct BottomDragState {
    Rc<SheetMotionFrame> frame;
    Rc<BottomAnchors> anchors;
    Action<void(BottomSheetValue)> change;
    BottomSheetValue value;
    Color focus_color;
    bool surface{}, gestures_enabled{true};
    PanRecognizer pan{sheet_pan};
    VelocityTracker velocity{};
    Option<BottomDragContact> contact;
    Option<Decay> fling;
    Serial fling_start{};
    MotionId scroll_driver;
    bool focused{};

    auto can_drag() const -> bool {
        return gestures_enabled && value != Hidden && !frame->back_from &&
               (anchors->drag_min() < anchors->height || (surface && anchors->overflow > 0));
    }

    void start(const InputEvent &input) {
        const PointerKey key{input.device, input.pointer};
        contact = Some(BottomDragContact{key, input.position, input.position.y, anchors->visible_at(frame->value)});
        velocity.add(input);
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (!can_drag())
            return InputDecision::reject();
        if (input.type == EventType::PointerDown) {
            if (contact || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary))
                return InputDecision::reject();
            if (surface) {
                fling = None();
                start(input);
            }
        } else if (!contact || contact->key != context.pointer()) {
            return InputDecision::reject();
        }
        auto decision = pan.observe(context, packet);
        if (surface && input.type == EventType::PointerUp && !contact->dragging)
            finish();
        return decision;
    }

    void cancel(InputContext &context, CancelReason reason) {
        pan.cancel(context, reason);
        if (surface && contact && contact->key == context.pointer())
            finish();
    }

    void scroll_to(Scalar amount) {
        const auto next = clamp(amount, 0, anchors->overflow);
        if (anchors->scroll != next) {
            anchors.get()->scroll = next;
            if (frame->session)
                (void)frame->session->document().invalidate_layout(frame->stage);
        }
    }

    void coast(Scalar speed) {
        if (!frame->session || !finite(speed) || __builtin_fabs(speed) < velocity_threshold ||
            (speed < 0 && anchors->scroll <= 0) || (speed > 0 && anchors->scroll >= anchors->overflow))
            return;
        fling_start = frame->session->document().animation_sample_time().unwrap_or(frame->time);
        fling = Some(Decay{{anchors->scroll, speed}});
        (void)frame->session->motion().request(scroll_driver);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!fling)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        const auto sample = fling->sample(now - min(now, fling_start));
        scroll_to(sample.value);
        if (sample.value <= 0 || sample.value >= anchors->overflow || __builtin_fabs(sample.velocity) < 5) {
            fling = None();
            return Ok(MotionStatus::Idle);
        }
        rstd_try(context.request_tick(now + min(Serial(8'333'333), ~Serial{} - now)));
        return Ok(MotionStatus::Running);
    }

    void move(const InputEvent &event) {
        const auto y = event.position.y;
        const auto delta = contact->first_delta ? pan.over_slop(contact->key, event.position).y : y - contact->last_y;
        contact->first_delta = false;
        contact->last_y = y;
        const auto current = anchors->visible_at(frame->value) + anchors->scroll;
        const auto overflow = surface && value == Expanded ? anchors->overflow : Scalar(0);
        const auto next = clamp(current - delta, anchors->drag_min(), anchors->height + overflow);
        scroll_to(max(Scalar(0), next - anchors->height));
        const auto visible = min(next, anchors->height);
        (void)frame.get()->drag_to(anchors->progress_at(visible),
                                   Some(Scalar(!anchors->past_dismiss_threshold(visible, 0))));
    }

    void finish() {
        velocity.remove(contact->key);
        const bool dragged = contact->dragging;
        contact = None();
        if (dragged)
            (void)frame.get()->end_drag();
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        if (surface && event.input.type == EventType::Wheel && event.phase != RoutePhase::Capture &&
            value == Expanded && (!contact || !contact->dragging) && anchors->overflow > 0 &&
            !context.default_prevented()) {
            const auto remaining = context.scroll_remaining().y;
            Scalar scale = 1;
            if (event.input.scroll_unit == ScrollUnit::Lines) {
                const auto line = context.document().default_text_line_size();
                scale = line ? 3 * max(Scalar(5), line->height) : Scalar(40);
            }
            fling = None();
            const auto before = anchors->scroll;
            scroll_to(before + remaining * scale);
            if (anchors->scroll != before) {
                const auto used = (anchors->scroll - before) / scale;
                (void)context.consume_scroll({0, clamp(used, min(Scalar(0), remaining), max(Scalar(0), remaining))});
            }
            return;
        }
        if (event.target != event.current)
            return;
        const auto &input = event.input;
        if (input.type == EventType::FocusGained || input.type == EventType::FocusLost) {
            if (surface)
                return;
            focused = input.type == EventType::FocusGained;
            (void)context.document().invalidate_paint(event.current);
            return;
        }
        const PointerKey key{input.device, input.pointer};
        const bool primary = input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary;
        if (input.type == EventType::PointerDown) {
            if (surface || contact || !primary || context.default_prevented())
                return;
            start(input);
            return;
        }
        if (!contact || contact->key != key)
            return;
        switch (input.type) {
        case EventType::CaptureGained:
            contact->dragging = contact->first_delta = true;
            contact->initial = anchors->visible_at(frame->value);
            (void)frame.get()->drag_to(frame->value);
            return;
        case EventType::PointerMove:
            velocity.add(input);
            if (!contact->dragging) {
                const auto dx = input.position.x - contact->origin.x;
                const auto dy = input.position.y - contact->origin.y;
                contact->moved |= dx * dx + dy * dy >= sheet_pan.threshold * sheet_pan.threshold;
                return;
            }
            move(input);
            break;
        case EventType::PointerUp: {
            if (!primary)
                return;
            auto target = value;
            if (contact->dragging) {
                if (!contact->first_delta)
                    move(input);
                velocity.add(input);
                const auto speed = -velocity.velocity(key).unwrap_or(Point{}).y;
                const auto visible = anchors->visible_at(frame->value);
                if ((surface || frame->scrim_fade) && anchors->hide_on_drag && !anchors->has_partial()) {
                    if (anchors->past_dismiss_threshold(visible, speed))
                        target = Hidden;
                } else {
                    target = anchors->settle(visible, contact->initial, speed);
                }
                if (surface && target == Expanded && visible == anchors->height && anchors->overflow > 0)
                    coast(speed);
            } else if (!surface && !contact->moved && context.hit_within() && !context.default_prevented()) {
                target = anchors->tap_from(value);
            }
            finish();
            if (target != value)
                change(target);
            break;
        }
        case EventType::PointerCancel:
        case EventType::CaptureLost:
            finish();
            return;
        default:
            return;
        }
        context.prevent_default();
        context.stop_propagation();
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        if (focused) {
            auto &paint = context.paint();
            const auto size = paint.size();
            const auto width = min(size.width, Scalar(42));
            const auto height = min(size.height, Scalar(16));
            if (width >= 2 && height >= 2)
                paint.canvas().border(
                    Shape::rounded_rect({(size.width - width) / 2, (size.height - height) / 2, width, height},
                                        height / 2),
                    2, focus_color);
        }
        return context.draw_content();
    }
};
}

namespace rstd {
using vui::material3::BottomDragState;
template <> struct Impl<vui::Behavior, BottomDragState> : ImplBase<BottomDragState> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <> struct Impl<vui::InputParticipant, BottomDragState> : ImplBase<BottomDragState> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};
template <> struct Impl<vui::DrawModifier, BottomDragState> : ImplBase<BottomDragState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <> struct Impl<vui::MotionDriver, BottomDragState> : ImplBase<BottomDragState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct BottomDrag {
    using State = BottomDragState;
    Rc<SheetMotionFrame> frame;
    Rc<BottomAnchors> anchors;
    Action<void(BottomSheetValue)> change;
    BottomSheetValue value;
    Color focus_color;
    bool surface{}, gestures_enabled{true};

    auto create() const -> State {
        return {frame.clone(), anchors.clone(), change, value, focus_color, surface, gestures_enabled};
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        state.change = change;
        if (state.value != value || (state.gestures_enabled && !gestures_enabled)) {
            if (state.contact)
                state.finish();
            state.fling = None();
            if (state.value == Hidden && value != Hidden)
                state.scroll_to(0);
        }
        state.value = value;
        state.gestures_enabled = gestures_enabled;
        if (state.focus_color != focus_color) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state.focus_color = focus_color;
        }
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto participant = rstd_try(context.session().input().arena().bind(context.target(), receiver.clone()), [&] {
            auto error = ComposeError(ComposeStage::Input);
            error.input = Some(_e);
            return Err(rstd::move(error));
        }());
        Binding scroll;
        if (surface) {
            auto registered = rstd_try(context.session().motion().bind(receiver.clone()),
                                       Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            state.scroll_driver = registered.id;
            scroll = rstd::move(registered.binding);
        }
        return Ok(EffectLease([binding = rstd::move(participant.binding), receiver = rstd::move(receiver),
                               scroll = rstd::move(scroll)]() mutable {
            scroll.disconnect();
            binding.disconnect();
            auto live = receiver.upgrade();
            if (live && live->get()->contact)
                live->get()->finish();
        }));
    }
};

struct BottomNestedDragState {
    Rc<SheetMotionFrame> frame;
    Rc<BottomAnchors> anchors;
    Action<void(BottomSheetValue)> change;
    BottomSheetValue value;
    bool enabled;
    struct Contact {
        UiId source;
        Scalar initial;
    };
    Option<Contact> contact;

    auto offer(ScrollNestedPhase phase, const ScrollNestedOffer &offer) -> Point {
        if (!enabled || value == Hidden || frame->back_from || (contact && contact->source != offer.source))
            return {};
        const auto visible = anchors->visible_at(frame->value);
        if (phase == ScrollNestedPhase::PreFling || phase == ScrollNestedPhase::PostFling)
            return fling(phase, visible, offer.available.y);
        Scalar next;
        if (phase == ScrollNestedPhase::PostScroll && offer.available.y < 0) {
            if (!contact && frame->dragging)
                return {};
            next = max(anchors->drag_min(), visible + offer.available.y);
        } else if (phase == ScrollNestedPhase::PreScroll && offer.available.y > 0 && contact) {
            next = min(contact->initial, visible + offer.available.y);
        } else {
            return {};
        }
        if ((phase == ScrollNestedPhase::PostScroll && next >= visible) ||
            (phase == ScrollNestedPhase::PreScroll && next <= visible))
            return {};
        if (!contact)
            contact = Some(Contact{offer.source, visible});
        (void)frame.get()->drag_to(anchors->progress_at(next),
                                   Some(Scalar(!anchors->past_dismiss_threshold(next, 0))));
        return {0, next - visible};
    }

    void cancel() {
        if (contact) {
            contact = None();
            (void)frame.get()->end_drag();
        }
    }

    auto destination(Scalar visible, Scalar speed) const -> BottomSheetValue {
        if (anchors->hide_on_drag && !anchors->has_partial())
            return anchors->past_dismiss_threshold(visible, speed) ? Hidden : value;
        return anchors->settle(visible, contact ? contact->initial : visible, speed);
    }

    void settle(BottomSheetValue target) {
        cancel();
        if (target != value)
            change(target);
    }

    auto fling(ScrollNestedPhase phase, Scalar visible, Scalar speed) -> Point {
        if (phase == ScrollNestedPhase::PreFling) {
            const auto moved = contact && visible != contact->initial;
            const auto expanding = !contact && speed > 0 && visible < anchors->height;
            if (!speed || (!moved && !expanding))
                return {};
        }
        if (!contact && (frame->dragging || !speed))
            return {};
        const auto target = destination(visible, speed);
        if (!contact && target == value)
            return {};
        settle(target);
        return {0, speed};
    }

    void finish(const ScrollNestedDragFinish &event) {
        if (!contact || contact->source != event.source)
            return;
        if (event.end == ScrollNestedDragEnd::Released)
            settle(destination(anchors->visible_at(frame->value), 0));
        else
            cancel();
    }
};

struct BottomNestedDrag {
    using State = BottomNestedDragState;
    Rc<SheetMotionFrame> frame;
    Rc<BottomAnchors> anchors;
    Action<void(BottomSheetValue)> change;
    BottomSheetValue value;
    bool enabled;

    auto create() const -> State { return {frame.clone(), anchors.clone(), change, value, enabled, {}}; }

    auto update(State &state, BehaviorContext &) const -> ComposeResult<empty> {
        if (state.value != value || !enabled)
            state.cancel();
        state.change = change;
        state.value = value;
        state.enabled = enabled;
        return Ok(empty{});
    }

    auto attach(State &, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto binding = rstd_try(
            ScrollView::on_nested_scroll(
                context.document(), context.target(),
                [receiver = receiver.clone()](ScrollNestedPhase phase, const ScrollNestedOffer &offer) {
                    auto live = receiver.upgrade();
                    return live ? live->get()->offer(phase, offer) : Point{};
                },
                [receiver = receiver.clone()](const ScrollNestedDragFinish &event) {
                    if (auto live = receiver.upgrade())
                        live->get()->finish(event);
                }),
            Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(EffectLease([binding = rstd::move(binding), receiver = rstd::move(receiver)]() mutable {
            binding.disconnect();
            if (auto live = receiver.upgrade())
                live->get()->cancel();
        }));
    }
};

auto bottom_handle(BottomSheetValue value, const SheetTransition &transition, const Theme &theme,
                   const Rc<BottomAnchors> &anchors, const Action<void(BottomSheetValue)> &change,
                   bool gestures_enabled, bool reachable_lower_anchor, source_location source) -> Element {
    auto grip = native(LayoutKind::Leaf)
                    .style(NodeStyleBuilder{}
                               .width(DockedDragHandleWidth)
                               .height(DockedDragHandleHeight)
                               .radius(DockedDragHandleHeight / 2)
                               .background(theme.colors.get(DockedDragHandleColor))
                               .horizontal(Alignment::Center)
                               .vertical(Alignment::Center)
                               .hit_test_visible(false)
                               .build());
    auto style = NodeStyleBuilder{}.width(handle_hit_height).height(handle_hit_height).build();
    if (!gestures_enabled || !reachable_lower_anchor)
        return compose::Stack{{rstd::move(grip)}, source}.style(
            NodeStyleBuilder(style).hit_test_visible(false).build());
    auto action = [value, anchors = anchors.clone(), change] {
        const auto target = anchors->tap_from(value);
        if (target != value)
            change(target);
    };
    auto handle =
        pressable(rstd::move(grip), rstd::move(action), {.focus_on_press = false, .pointer_enabled = false}, source)
            .style(style)
            .behavior(compose::Key{"bottom-sheet-drag"_str},
                      BottomDrag{transition.frame.clone(), anchors.clone(), change, value,
                                 theme.colors.get(FocusIndicatorColor)});
    auto semantics = Button::default_semantics();
    semantics.label = String::make("Bottom sheet handle"_str);
    return with_semantics(rstd::move(handle), rstd::move(semantics));
}

auto bottom_stage(Option<Element> body, BottomSheetValue value, const Content &sheet,
                  const Action<void(BottomSheetValue)> &change, const BottomSheetOptions &options,
                  const SheetTransition &transition, const Theme &theme, const Rc<BottomAnchors> &anchors, bool modal,
                  source_location source) -> Element {
    Vec<Element> children;
    const bool has_body = bool(body);
    const bool hide_on_drag = options.hide_on_drag ? *options.hide_on_drag : modal;
    if (body)
        children.push(compose::Stack{{body.unwrap()}, source}
                          .style(NodeStyleBuilder{}
                                     .horizontal(Alignment::Stretch)
                                     .vertical(Alignment::Stretch)
                                     .hit_self(false)
                                     .build())
                          .key(compose::Key{"bottom-sheet-body"_str}));

    if (transition.visible) {
        Vec<Element> parts;
        if (options.show_drag_handle)
            parts.push(bottom_handle(value, transition, theme, anchors, change,
                                     options.gestures_enabled && !options.scroll_content,
                                     options.allow_partial || hide_on_drag, source)
                           .key(compose::Key{"handle"_str}));
        parts.push(compose::Stack{{sheet.compose(compose::Key{"bottom-sheet-content"_str}, source)}, source}
                       .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build())
                       .key(compose::Key{"content"_str}));
        const auto shape = options.shape ? *options.shape : theme.shapes.get(DockedContainerShape);
        auto contents =
            element(SheetElement{BottomContentLayout{shape, options.show_drag_handle}}, rstd::move(parts), source)
                .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build());
        const auto color = options.container_color ? *options.container_color : theme.colors.get(DockedContainerColor);
        const auto elevation = modal ? DockedModalContainerElevation : DockedStandardContainerElevation;
        const bool interactive = value != Hidden;
        auto panel = popup_surface(rstd::move(contents), shape, color, elevation)
                         .style(NodeStyleBuilder{}
                                    .horizontal(Alignment::Stretch)
                                    .enabled(interactive)
                                    .hit_test_visible(interactive)
                                    .build())
                         .key(compose::Key{"bottom-sheet-panel"_str});
        if (options.scroll_content)
            panel = rstd::move(panel).behavior(
                compose::Key{"bottom-sheet-panel-scroll"_str},
                BottomDrag{transition.frame.clone(), anchors.clone(), change, value, {}, true,
                           options.gestures_enabled});
        else if (options.nested_drag)
            panel = rstd::move(panel).behavior(
                compose::Key{"bottom-sheet-nested-drag"_str},
                BottomNestedDrag{transition.frame.clone(), anchors.clone(), change, value, options.gestures_enabled});
        children.push(with_semantics(rstd::move(panel), {.role = modal ? SemanticsRole::Dialog : SemanticsRole::Generic,
                                                         .label = String::make("Bottom sheet"_str),
                                                         .exclude_subtree = !interactive}));
    }
    return element(SheetElement{BottomStageLayout{transition.frame.clone(), anchors.clone(), options.max_width,
                                                  options.peek_height, options.wide_side_margin, options.top_margin,
                                                  options.allow_partial, modal, has_body, options.scroll_content,
                                                  hide_on_drag}},
                   rstd::move(children), source)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build());
}

auto bottom_progress(BottomSheetValue value) -> Scalar { return value == Hidden ? 0 : value == Expanded ? 2 : 1; }
}

auto modal_bottom_sheet(BottomSheetValue value, Content sheet, Action<void(BottomSheetValue)> on_value_change,
                        BottomSheetOptions options, const SheetModalOptions &modal, source_location source) -> Element {
    value = normalize(value, options, true, source);
    return sheet_transition(
        bottom_progress(value), true,
        ContentFor<const SheetTransition &>{[value, sheet = rstd::move(sheet), change = rstd::move(on_value_change),
                                             options, modal = rstd::as<rstd::clone::Clone>(modal).clone(),
                                             source] [[vui::compose]] (const SheetTransition &transition) -> Element {
            const auto theme = require(current_theme(), source);
            const auto anchors =
                require(remember<Rc<BottomAnchors>>([] { return make_rc<BottomAnchors>(); }).get())->clone();
            auto stage = bottom_stage(None(), value, sheet, change, options, transition, theme, anchors, true, source);
            auto dismiss =
                Action<void(PopupCloseReason)>{[value, anchors = anchors.clone(), change](PopupCloseReason reason) {
                    if (value != Hidden)
                        change(reason != PopupCloseReason::OutsidePress && value == Expanded && anchors->has_partial()
                                   ? PartiallyExpanded
                                   : Hidden);
                }};
            const bool independent_scrim = options.nested_drag && !options.scroll_content && !options.allow_partial;
            auto next = Action<Scalar()>{[value, anchors = anchors.clone()] {
                return value == Expanded && anchors->has_partial() ? Scalar(1) : Scalar(0);
            }};
            return modal_sheet_overlay(rstd::move(stage), transition, rstd::move(dismiss), modal, source,
                                       independent_scrim, Some(rstd::move(next)));
        }},
        source);
}

auto bottom_sheet_scaffold(Element body, BottomSheetValue value, Content sheet,
                           Action<void(BottomSheetValue)> on_value_change, BottomSheetOptions options,
                           source_location source) -> Element {
    value = normalize(value, options, false, source);
    return sheet_transition(
        bottom_progress(value), false,
        ContentFor<const SheetTransition &>{[body = rstd::move(body), value, sheet = rstd::move(sheet),
                                             change = rstd::move(on_value_change), options,
                                             source] [[vui::compose]] (const SheetTransition &transition) -> Element {
            const auto theme = require(current_theme(), source);
            const auto anchors =
                require(remember<Rc<BottomAnchors>>([] { return make_rc<BottomAnchors>(); }).get())->clone();
            auto stage = bottom_stage(Some(Element(body)), value, sheet, change, options, transition, theme, anchors,
                                      false, source);
            return with_sheet_motion(rstd::move(stage), transition, theme.motion);
        }},
        source);
}
}
