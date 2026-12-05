module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.side_sheet;
import :components.popups.popup_surface;
import :components.popups.sheet_motion;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Scalar detached_margin = 16;
constexpr Scalar dismiss_velocity = 500;
constexpr PanOptions side_pan { .axis = PanAxis::Horizontal };

auto right_edge(SideSheetEdge edge, bool right_to_left) -> bool {
    switch (edge) {
    case SideSheetEdge::Start:
        return right_to_left;
    case SideSheetEdge::End:
        return !right_to_left;
    case SideSheetEdge::Left:
        return false;
    case SideSheetEdge::Right:
        return true;
    }
    return false;
}

auto fraction(Scalar value) -> Scalar { return min(Scalar(1), max(Scalar(0), value)); }

auto fill_style() -> NodeStyleBuilder {
    return NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false);
}

void validate(const SideSheetOptions &options, source_location source) {
    require(unsigned(options.edge) <= unsigned(SideSheetEdge::Right) &&
                unsigned(options.layout) <= unsigned(SideSheetLayout::Coplanar) && finite(options.width) &&
                options.width > 0 && (!options.container_color || options.container_color->valid()),
            "invalid side sheet options"_str,
            source);
}

template <class Layout>
struct SideSheetNode {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

struct SideSurfaceClip {
    ShapeSpec shape;
    bool rtl;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        return context.measure_child(usize(), limits);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.set_clip({ true, shape.resolve({ 0, 0, size.width, size.height }, rtl) }));
        return context.arrange_child(usize(), { 0, 0, size.width, size.height });
    }
};

struct SideDock {
    Rc<SheetMotionFrame> frame;
    Scalar width, inset;
    bool right, has_body, coplanar;

    auto extent(Scalar panel_width, Scalar margin) const -> Scalar {
        return (panel_width + margin) * fraction(frame->value);
    }

    auto margin(Scalar space) const -> Scalar { return min(space / 2, inset); }

    auto constrain_width(Scalar available) const -> Scalar { return min(width, available - 2 * margin(available)); }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto panel_index = usize(has_body ? 1 : 0);
        const bool shown = context.child_count() > panel_index;
        const auto available = limits.max_width.unwrap_or(width + 2 * inset);
        const auto panel_width = constrain_width(available);
        auto panel_height = limits.max_height;
        if (panel_height)
            panel_height = Some(*panel_height - 2 * margin(*panel_height));
        Size panel;
        if (shown)
            panel = rstd_try(context.measure_child(
                panel_index,
                { Some(Scalar(panel_width)), panel_height, panel_width, panel_height.unwrap_or(0) }));
        const auto occupied = shown && coplanar ? extent(panel_width, margin(available)) : 0;
        Size body;
        if (has_body) {
            auto body_limits = limits;
            if (body_limits.max_width)
                body_limits.max_width = Some(max(Scalar(0), *body_limits.max_width - occupied));
            body_limits.min_width = max(Scalar(0), body_limits.min_width - occupied);
            body = rstd_try(context.measure_child(usize(), body_limits));
        }
        return Ok(Size { limits.max_width.unwrap_or(
                             max(limits.min_width, max(body.width + occupied, shown ? panel.width + 2 * inset : 0))),
                         limits.max_height.unwrap_or(
                             max(limits.min_height, max(body.height, shown ? panel.height + 2 * inset : 0))) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto panel_index = usize(has_body ? 1 : 0);
        if (context.child_count() == panel_index)
            return has_body ? context.arrange_child(usize(), { 0, 0, size.width, size.height }) : Ok(empty {});

        const auto x_margin = margin(size.width), y_margin = margin(size.height);
        const auto panel_width = constrain_width(size.width);
        const auto visible = extent(panel_width, x_margin);
        if (has_body) {
            const auto reserved = coplanar ? visible : 0;
            rstd_try(context.arrange_child(usize(), { right ? 0 : reserved, 0, size.width - reserved, size.height }));
        }
        const auto panel_x = right ? size.width - visible : visible - panel_width;
        rstd_try(context.arrange_child(panel_index, { panel_x, y_margin, panel_width, size.height - 2 * y_margin }));
        return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
    }
};

struct SideContact {
    PointerKey key;
    Point last;
    bool captured {}, first_delta {};
};
}

struct SideSheetDragState {
    auto attach(BehaviorContext &context, Weak<SideSheetDragState> receiver) -> ComposeResult<EffectLease>;
    Rc<SheetMotionFrame> frame;
    ClickAction dismiss;
    bool enabled, right, detached;
    UiSession *session {};
    UiId node;
    PanRecognizer pan { side_pan };
    VelocityTracker velocity {};
    Option<SideContact> contact;

    void reset() {
        if (contact) {
            velocity.remove(contact->key);
            if (contact->captured)
                (void)frame.get()->end_drag();
            contact = None();
        }
        pan = PanRecognizer(side_pan);
    }

    auto observe(InputContext &context, const InputPacket &packet) -> InputDecision {
        const auto &input = packet.input;
        if (!enabled || frame->back_from)
            return InputDecision::reject();
        if (input.type == EventType::PointerDown) {
            if (contact)
                return contact->key == context.pointer() ? InputDecision {} : InputDecision::reject();
            if (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary)
                return InputDecision::reject();
            contact = Some(SideContact { context.pointer(), input.position });
            velocity.add(input);
        } else if (!contact || contact->key != context.pointer()) {
            return InputDecision::reject();
        } else if (contact->captured) {
            return {};
        } else if (input.type == EventType::PointerUp || input.type == EventType::PointerCancel) {
            reset();
            return {};
        }
        return pan.observe(context, packet);
    }

    void cancel(InputContext &context, CancelReason) {
        if (contact && contact->key == context.pointer())
            reset();
    }

    auto local_vector(Point delta) const -> Point {
        const auto snapshot = session->input().snapshot();
        if (!snapshot)
            return delta;
        const auto to_surface = snapshot->content_to_surface(node);
        const auto inverse = to_surface.is_ok() ? to_surface->inverse() : None<Transform>();
        if (!inverse)
            return delta;
        const auto mapped = inverse->map(delta), origin = inverse->map({});
        return { mapped.x - origin.x, mapped.y - origin.y };
    }

    auto travel() const -> Scalar {
        const auto snapshot = session->input().snapshot();
        const auto *panel = snapshot ? snapshot->get(node) : nullptr;
        return panel ? panel->layout_bounds.width + (detached ? detached_margin : 0) : 0;
    }

    auto direction() const -> Scalar { return right ? -1 : 1; }

    void move(const InputEvent &input) {
        const auto distance = travel();
        if (distance <= 0)
            return;
        const auto delta = contact->first_delta
                               ? pan.over_slop(contact->key, input.position)
                               : Point { input.position.x - contact->last.x, input.position.y - contact->last.y };
        contact->first_delta = false;
        contact->last = input.position;
        velocity.add(input);
        (void)frame.get()->drag_to(fraction(frame->value + direction() * local_vector(delta).x / distance));
    }

    auto should_dismiss() const -> bool {
        const auto offset = frame->value;
        if (offset <= 0 || offset >= 1)
            return offset <= 0;
        const auto speed = local_vector(velocity.velocity(contact->key).unwrap_or(Point {}));
        const auto x = f64(speed.x).abs().to_primitive();
        return x >= dismiss_velocity && x >= f64(speed.y).abs().to_primitive() ? direction() * speed.x < 0
                                                                               : offset <= .5;
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        const auto &input = event.input;
        const PointerKey key { input.device, input.pointer };
        if (!contact || contact->key != key || event.target != event.current)
            return;
        switch (input.type) {
        case EventType::CaptureGained:
            contact->first_delta = contact->captured = true;
            (void)frame.get()->drag_to(fraction(frame->value));
            return;
        case EventType::PointerMove:
            if (!contact->captured)
                return;
            move(input);
            break;
        case EventType::PointerUp:
            if (contact->captured &&
                (input.pointer_kind == PointerKind::Touch || input.button == PointerButton::Primary)) {
                move(input);
                const bool close = should_dismiss();
                reset();
                if (close)
                    dismiss();
                break;
            }
            return;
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
using vui::material3::SideSheetDragState;
template <>
struct Impl<vui::Behavior, SideSheetDragState> : ImplBase<SideSheetDragState> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <>
struct Impl<vui::InputParticipant, SideSheetDragState> : ImplBase<SideSheetDragState> {
    auto observe(vui::InputContext &context, const vui::InputPacket &packet) -> vui::InputDecision {
        return self().observe(context, packet);
    }
    void cancel(vui::InputContext &context, vui::CancelReason reason) { self().cancel(context, reason); }
};
}

namespace vui::material3 {
auto SideSheetDragState::attach(BehaviorContext &context, Weak<SideSheetDragState> receiver) -> ComposeResult<EffectLease> {
    session = &context.session();
    node = context.target();
    auto participant = rstd_try(session->input().arena().bind(node, receiver.clone()), [&] {
        auto error = ComposeError(ComposeStage::Input);
        error.input = Some(_e);
        return Err(rstd::move(error));
    }());
    return Ok(EffectLease([binding = rstd::move(participant.binding), receiver = rstd::move(receiver)]() mutable {
        if (auto value = receiver.upgrade())
            value->get()->reset();
        binding.disconnect();
    }));
}

namespace {
struct SideSheetDrag {
    using Node = SideSheetDragState;
    Rc<SheetMotionFrame> frame;
    ClickAction dismiss;
    bool enabled, right, detached;

    auto create() const -> ComposeResult<Node> { return Ok(Node { frame.clone(), dismiss, enabled, right, detached }); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        if (!enabled || right != state.right || detached != state.detached)
            state.reset();
        state.dismiss = dismiss;
        state.enabled = enabled;
        state.right = right;
        state.detached = detached;
        return Ok(ModifierChange::None);
    }
};

auto panel(Content content, bool open, bool modal, bool right, const SideSheetOptions &options,
           const SheetTransition &transition, const Theme &theme, ClickAction dismiss, source_location source)
    -> Element {
    auto shape = theme.shapes.get(ShapeRole::CornerNone);
    if (options.detached || modal) {
        shape = theme.shapes.get(ShapeRole::CornerLarge);
        if (!options.detached)
            shape = shape.with_corners(right != options.right_to_left ? 9 : 6);
    }
    if (options.shape)
        shape = *options.shape;
    const auto color = options.container_color ? *options.container_color
                       : modal                 ? theme.colors.surface_container_low
                                               : theme.colors.surface;
    auto padded = compose::Stack { { content.compose(compose::Key { "side-sheet-content"_str }, source) }, source }.style(
        fill_style().build());
    auto clipped =
        element(SideSheetNode { SideSurfaceClip { shape, options.right_to_left } }, elements({ rstd::move(padded) }), source)
            .style(fill_style().build());
    const auto elevation = modal ? tokens::ElevationTokens::Level1 : tokens::ElevationTokens::Level0;
    auto surface = popup_surface(rstd::move(clipped), shape, color, elevation, {}, options.right_to_left)
                       .style(fill_style().enabled(open).hit_self(true).hit_test_visible(open).build())
                       .behavior(compose::Key { "side-sheet-drag"_str },
                                 SideSheetDrag { transition.frame.clone(), rstd::move(dismiss), open && options.gestures_enabled, right, options.detached })
                       .key(compose::Key { "side-sheet-panel"_str });
    if (!open)
        return with_semantics(rstd::move(surface), { .exclude_subtree = true });
    if (modal)
        return with_semantics(rstd::move(surface),
                              { .role = SemanticsRole::Dialog, .label = String::make("Side sheet"_str) });
    return surface;
}

auto stage(Vec<Element> children, bool has_body, bool right, const SideSheetOptions &options,
           const SheetTransition &transition, source_location source) -> Element {
    return element(
               SideSheetNode { SideDock { transition.frame.clone(), options.width, options.detached ? detached_margin : 0, right, has_body, has_body && options.layout == SideSheetLayout::Coplanar } },
               rstd::move(children),
               source)
        .style(fill_style().build());
}
}

auto modal_side_sheet(bool open, Content sheet, ClickAction on_dismiss_request, SideSheetOptions options,
                      const SheetModalOptions &modal, source_location source) -> Element {
    validate(options, source);
    auto render = ContentFor<const SheetTransition &> {
        [open, sheet, on_dismiss_request, options, modal = rstd::as<rstd::clone::Clone>(modal).clone(), source] [[vui::compose]] (const SheetTransition &transition) -> Element {
            const auto theme = require(current_theme(), source);
            const bool right = right_edge(options.edge, options.right_to_left);
            Vec<Element> children;
            if (transition.visible)
                children.push(panel(sheet, open, true, right, options, transition, theme, on_dismiss_request, source));
            auto dock = stage(rstd::move(children), false, right, options, transition, source);
            return modal_sheet_overlay(
                rstd::move(dock),
                transition,
                Action<void(PopupCloseReason)> { [dismiss = on_dismiss_request](PopupCloseReason) {
                    dismiss();
                } },
                modal,
                source);
        }
    };
    return sheet_transition(open ? 1 : 0, true, rstd::move(render), source);
}

auto standard_side_sheet(Element body, bool open, Content sheet, ClickAction on_close_request, SideSheetOptions options,
                         source_location source) -> Element {
    validate(options, source);
    auto render =
        ContentFor<const SheetTransition &> { [body, open, sheet, on_close_request, options, source] [[vui::compose]] (const SheetTransition &transition) -> Element {
            const auto theme = require(current_theme(), source);
            const bool right = right_edge(options.edge, options.right_to_left);
            auto children = elements(
                { compose::Stack { { body }, source }.style(fill_style().build()).key(compose::Key { "side-sheet-body"_str }) });
            if (transition.visible)
                children.push(panel(sheet, open, false, right, options, transition, theme, on_close_request, source));
            return with_sheet_motion(stage(rstd::move(children), true, right, options, transition, source), transition, theme.motion);
        } };
    return sheet_transition(open ? 1 : 0, false, rstd::move(render), source);
}
}
