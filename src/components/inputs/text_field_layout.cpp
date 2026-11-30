module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.text_field_layout;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using enum TextFieldPart;
constexpr Scalar default_width = 280;
constexpr Scalar container_height = 56;
constexpr Scalar text_inset = 16;
constexpr Scalar icon_inset = 12;
constexpr Scalar icon_gap = 16;
constexpr Scalar icon_size = 24;
constexpr Scalar affix_gap = 2;
constexpr Scalar vertical_inset = 8;
constexpr Scalar caption_gap = 4;
constexpr Scalar counter_gap = 16;
constexpr Scalar notch_padding = 4;

auto reduced(Option<Scalar> bound, Scalar amount) -> Option<Scalar> {
    return bound ? Some(max(Scalar(0), *bound - amount)) : None();
}

auto lerp(Scalar start, Scalar end, Scalar fraction) -> Scalar { return start + (end - start) * fraction; }

struct FieldLayout {
    Rc<TextFieldGeometry> geometry;
    TextFieldParts parts;
    TextFieldPresentation presentation;

    auto outlined() const -> bool { return presentation.options.variant == TextFieldVariant::Outlined; }
    auto floating_height() const -> Scalar { return outlined() ? Scalar(0) : presentation.label_line_height; }

    auto outer_inset(TextFieldPart icon, Scalar width) const -> Scalar {
        return min(parts[icon] ? icon_inset : text_inset, width / 3);
    }

    auto icon_span(Scalar width, Scalar edge) const -> Scalar {
        return width - min(max(Scalar(0), width - icon_size), 2 * edge);
    }

    auto horizontal_gaps(Scalar room) const -> Scalar {
        const auto icons = Scalar(bool(parts[Leading])) + Scalar(bool(parts[Trailing]));
        return icons > 0 ? min(room / (icons + 1), icon_gap) : 0;
    }

    auto affix_spacing(Scalar room) const -> Scalar {
        const auto affixes = Scalar(bool(parts[Prefix])) + Scalar(bool(parts[Suffix]));
        return affixes > 0 ? min(room / (affixes + 1), affix_gap) : 0;
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width =
            min(max(default_width, limits.min_width), limits.max_width.unwrap_or(max(default_width, limits.min_width)));
        auto probe = [&](TextFieldPart part, Scalar room, Option<Scalar> height = {}) -> Result<Size, UiError> {
            if (auto index = parts[part])
                return context.measure_child(*index, {Some(max(Scalar(0), room)), height});
            return Ok(Size{});
        };
        const auto caption_width = max(Scalar(0), width - 2 * text_inset);
        const auto counter = rstd_try(probe(Counter, caption_width));
        const auto caption_width_left = caption_width - counter.width - (parts[Counter] ? counter_gap : 0);
        const auto support = rstd_try(probe(Supporting, caption_width_left));
        const auto captions =
            parts[Supporting] || parts[Counter] ? caption_gap + max(support.height, counter.height) : Scalar(0);
        const auto start = outer_inset(Leading, width);
        const auto end = outer_inset(Trailing, width);
        auto remaining = width - start - end;
        const auto leading = rstd_try(probe(Leading, remaining / (parts[Trailing] ? 2 : 1)));
        const auto trailing = rstd_try(probe(Trailing, remaining - leading.width));
        remaining = max(Scalar(0), remaining - icon_span(leading.width, start) - icon_span(trailing.width, end));
        remaining -= horizontal_gaps(remaining) * (Scalar(bool(parts[Leading])) + Scalar(bool(parts[Trailing])));
        rstd_try(probe(Label, remaining));
        const auto prefix = rstd_try(probe(Prefix, remaining / (parts[Suffix] ? 3 : 2)));
        const auto suffix = rstd_try(probe(Suffix, (remaining - prefix.width) / 2));
        remaining = max(Scalar(0), remaining - prefix.width - suffix.width);
        remaining -= affix_spacing(remaining) * (Scalar(bool(parts[Prefix])) + Scalar(bool(parts[Suffix])));
        const auto label_height = floating_height();
        const auto reserved = 2 * vertical_inset + label_height + captions;
        const auto editor = rstd_try(probe(Editor, remaining, reduced(limits.max_height, reserved)));
        const auto content_height = max(max(editor.height, prefix.height), suffix.height);
        const auto height = max(container_height, max(max(leading.height, trailing.height),
                                                      content_height + 2 * vertical_inset + label_height));
        const auto total = max(limits.min_height, height + captions);
        return Ok(Size{width, min(total, limits.max_height.unwrap_or(total))});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Size measured[unsigned(Count)];
        for (unsigned part{}; part < unsigned(Count); ++part)
            if (auto index = parts[static_cast<TextFieldPart>(part)])
                measured[part] = rstd_try(context.desired_child(*index));
        const auto part_size = [&](TextFieldPart part) { return measured[unsigned(part)]; };
        const auto leading = part_size(Leading);
        const auto trailing = part_size(Trailing);
        const auto label = part_size(Label);
        const auto prefix = part_size(Prefix);
        const auto suffix = part_size(Suffix);
        const auto support = part_size(Supporting);
        const auto counter = part_size(Counter);
        const bool rtl = presentation.options.right_to_left;
        const bool outline = outlined();
        const auto x_for = [&](Scalar start, Scalar width) { return rtl ? size.width - start - width : start; };
        const auto place = [&](TextFieldPart part, Scalar start, Scalar y, Size extent) -> Result<empty, UiError> {
            if (auto index = parts[part])
                return context.arrange_child(*index, {x_for(start, extent.width), y, extent.width, extent.height});
            return Ok(empty{});
        };
        auto next = *geometry;
        const auto footer =
            parts[Supporting] || parts[Counter] ? caption_gap + max(support.height, counter.height) : Scalar(0);
        const auto field_height = max(Scalar(0), size.height - footer);
        next.container = {0, 0, size.width, field_height};
        const auto center_y = [&](Scalar height) { return max(Scalar(0), (field_height - height) / 2); };
        const auto start = outer_inset(Leading, size.width);
        const auto end = outer_inset(Trailing, size.width);
        const auto leading_span = icon_span(leading.width, start);
        const auto trailing_span = icon_span(trailing.width, end);
        const auto gap = horizontal_gaps(max(Scalar(0), size.width - start - end - leading_span - trailing_span));
        const auto text_start = start + leading_span + (parts[Leading] ? gap : 0);
        const auto text_end = size.width - end - trailing_span - (parts[Trailing] ? gap : 0);
        const auto room = max(Scalar(0), text_end - text_start - prefix.width - suffix.width);
        const auto spacing = affix_spacing(room);
        const auto editor_start = text_start + prefix.width + (parts[Prefix] ? spacing : 0);
        const auto editor_width =
            max(Scalar(0), room - (Scalar(bool(parts[Prefix])) + Scalar(bool(parts[Suffix]))) * spacing);
        const auto progress = next.label_progress;
        const auto float_height = floating_height();
        const auto editor_height =
            min(part_size(Editor).height, max(Scalar(0), field_height - 2 * vertical_inset - float_height));
        const auto text_y = !outline && parts[Label] ? vertical_inset + float_height : center_y(editor_height);
        rstd_try(place(Editor, editor_start, text_y, {editor_width, editor_height}));
        rstd_try(place(Prefix, text_start, text_y, prefix));
        rstd_try(place(Suffix, text_end - suffix.width, text_y, suffix));
        rstd_try(place(Leading, start - (leading.width - leading_span) / 2, center_y(leading.height), leading));
        rstd_try(place(Trailing, size.width - end - (trailing.width + trailing_span) / 2, center_y(trailing.height),
                       trailing));

        next.notch_left = next.notch_right = 0;
        if (const auto index = parts[Label]) {
            const auto target_scale = presentation.floating ? presentation.label_scale : Scalar(1);
            const auto scale = lerp(1, presentation.label_scale, progress) / target_scale;
            const Size scaled{label.width * scale, label.height * scale};
            const auto end_label = outline ? min(text_inset, size.width / 3) : text_start;
            const auto label_x = x_for(lerp(text_start, end_label, progress), scaled.width);
            const auto lower_label = presentation.options.max_lines == 1 ? center_y(scaled.height) : vertical_inset;
            const auto upper_label = outline ? -scaled.height / 2 : vertical_inset + (float_height - scaled.height) / 2;
            const auto label_y = lerp(lower_label, upper_label, progress);
            rstd_try(context.place_child(
                *index, {{label_x, label_y, scaled.width, scaled.height}, label, {scale, 0, 0, scale, 0, 0}}));
            if (outline && scaled.width > 0 && progress > 0) {
                const auto notch_width = (scaled.width + 2 * notch_padding) * progress;
                const auto anchored = rtl ? label_x + scaled.width + notch_padding : label_x - notch_padding;
                next.notch_left = rtl ? anchored - notch_width : anchored;
                next.notch_right = next.notch_left + notch_width;
            }
        }
        const auto footer_y = field_height + caption_gap;
        const auto footer_inset = min(text_inset, size.width / 3);
        rstd_try(place(Supporting, footer_inset, footer_y, support));
        rstd_try(place(Counter, max(footer_inset, size.width - footer_inset - counter.width), footer_y, counter));

        if (next != *geometry) {
            *geometry.get() = next;
            context.request_paint();
        }
        return Ok(empty{});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto notched_outline(Shape shape, Scalar thickness, Scalar left, Scalar right) -> Result<Path, PathError> {
    const auto &b = shape.bounds;
    const auto r = shape.radii;
    const auto x0 = b.x;
    const auto x1 = b.x + b.width;
    const auto y0 = b.y;
    const auto y1 = b.y + b.height;
    const auto t = thickness;
    const auto i = [](Scalar radius, Scalar inset) { return max(Scalar(0), radius - inset); };
    const PathCommand outline[]{
        {PathVerb::Move, {right, y0}},
        {PathVerb::Line, {x1 - r.top_right, y0}},
        {PathVerb::Quadratic, {x1, y0 + r.top_right}, {x1, y0}},
        {PathVerb::Line, {x1, y1 - r.bottom_right}},
        {PathVerb::Quadratic, {x1 - r.bottom_right, y1}, {x1, y1}},
        {PathVerb::Line, {x0 + r.bottom_left, y1}},
        {PathVerb::Quadratic, {x0, y1 - r.bottom_left}, {x0, y1}},
        {PathVerb::Line, {x0, y0 + r.top_left}},
        {PathVerb::Quadratic, {x0 + r.top_left, y0}, {x0, y0}},
        {PathVerb::Line, {left, y0}},
        {PathVerb::Line, {left, y0 + t}},
        {PathVerb::Line, {x0 + t + i(r.top_left, t), y0 + t}},
        {PathVerb::Quadratic, {x0 + t, y0 + t + i(r.top_left, t)}, {x0 + t, y0 + t}},
        {PathVerb::Line, {x0 + t, y1 - t - i(r.bottom_left, t)}},
        {PathVerb::Quadratic, {x0 + t + i(r.bottom_left, t), y1 - t}, {x0 + t, y1 - t}},
        {PathVerb::Line, {x1 - t - i(r.bottom_right, t), y1 - t}},
        {PathVerb::Quadratic, {x1 - t, y1 - t - i(r.bottom_right, t)}, {x1 - t, y1 - t}},
        {PathVerb::Line, {x1 - t, y0 + t + i(r.top_right, t)}},
        {PathVerb::Quadratic, {x1 - t - i(r.top_right, t), y0 + t}, {x1 - t, y0 + t}},
        {PathVerb::Line, {right, y0 + t}},
        {PathVerb::Close},
    };
    return Path::create(slice<PathCommand>::from_array(outline));
}
}

struct TextFieldDecorationState {
    Rc<TextFieldGeometry> geometry;
    TextFieldPresentation presentation;
    FocusRequester focus;
    compose::State<bool> hovered;
    SpringTransition transition;
    Binding events;
    MotionRegistration motion;
    UiSession *session{};
    UiId node;
    Serial time{};

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        const auto progress = min(Scalar(1), max(Scalar(0), transition.sample(time).value));
        if (progress != geometry->label_progress) {
            geometry.get()->label_progress = progress;
            rstd_try(session->document().invalidate_layout(node), Err(MotionError::Unavailable));
        }
        if (!transition.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(time + min(interval, ~Serial{} - time)));
        return Ok(MotionStatus::Running);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto b = geometry->container;
        if (b.width <= 0 || b.height <= 0)
            return context.draw_content();
        auto &canvas = context.paint().canvas();
        const auto shape = presentation.shape.resolve(b, presentation.options.right_to_left).normalized();
        if (presentation.container.a > 0)
            canvas.fill(shape, presentation.container);
        const auto t = min(presentation.thickness, min(b.width, b.height) / 2);
        if (presentation.options.variant == TextFieldVariant::Filled) {
            canvas.rect({b.x, b.y + b.height - t, b.width, t}, presentation.indicator);
        } else {
            const auto flat_left = b.x + max(t, shape.radii.top_left);
            const auto flat_right = b.x + b.width - max(t, shape.radii.top_right);
            const auto left = max(flat_left, geometry->notch_left);
            const auto right = min(flat_right, geometry->notch_right);
            if (right > left && shape.kind != ShapeKind::Ellipse) {
                const auto path = rstd_try(notched_outline(shape, t, left, right), Err(UiError::InvalidValue));
                canvas.fill_path(path, presentation.indicator);
            } else {
                canvas.border(shape, t, presentation.indicator);
            }
        }
        return context.draw_content();
    }
};
}

namespace rstd {
template <>
struct Impl<vui::DrawModifier, vui::material3::TextFieldDecorationState>
    : ImplBase<vui::material3::TextFieldDecorationState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <>
struct Impl<vui::MotionDriver, vui::material3::TextFieldDecorationState>
    : ImplBase<vui::material3::TextFieldDecorationState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
struct FieldDecoration {
    using State = TextFieldDecorationState;
    Rc<TextFieldGeometry> geometry;
    TextFieldPresentation presentation;
    FocusRequester focus;
    compose::State<bool> hovered;

    auto create() const -> State {
        return {geometry.clone(), presentation, focus, hovered, SpringTransition(presentation.floating ? 1 : 0)};
    }

    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto &previous = state.presentation;
        const bool repaint = previous.indicator != presentation.indicator ||
                             previous.container != presentation.container || previous.shape != presentation.shape ||
                             previous.thickness != presentation.thickness ||
                             previous.options.right_to_left != presentation.options.right_to_left ||
                             previous.options.variant != presentation.options.variant;
        state.presentation = presentation;
        if (repaint)
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
        if (!state.session)
            return Ok(empty{});
        state.time = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
        if (state.transition.retarget(presentation.floating ? 1 : 0, state.time, presentation.motion))
            rstd_try(state.session->motion().request(state.motion.id),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty{});
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> weak) const -> ComposeResult<EffectLease> {
        state.session = &context.session();
        state.node = context.target();
        state.events = context.document().bindings().make();
        state.motion = rstd_try(state.session->motion().bind(weak.clone()),
                                Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        auto &input = state.session->input();
        auto hover = [weak = weak.clone()](auto &, const RoutedEvent &event) {
            if (event.input.pointer_kind == PointerKind::Touch)
                return;
            if (auto live = weak.upgrade()) {
                const auto &state = **live;
                const bool within =
                    event.input.type != EventType::PointerLeave && state.geometry->container.contains(event.local);
                (void)state.hovered.set(within);
            }
        };
        auto pointer = [weak = weak.clone()](EventContext &context, const RoutedEvent &event) {
            if (context.default_prevented())
                return;
            if (event.input.pointer_kind != PointerKind::Touch && event.input.button != PointerButton::Primary)
                return;
            if (auto live = weak.upgrade()) {
                const auto &state = **live;
                if (state.presentation.options.enabled && event.target != state.focus.target().unwrap_or(UiId{}) &&
                    state.geometry->container.contains(event.local))
                    (void)state.focus.request_focus();
            }
        };
        auto listen = [&](EventType type, auto callback,
                          RoutePhase phase = RoutePhase::Target) -> ComposeResult<empty> {
            rstd_try(input.on(state.node, type, state.events.guard(), rstd::move(callback), phase),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
            return Ok(empty{});
        };
        rstd_try(listen(EventType::PointerEnter, hover));
        rstd_try(listen(EventType::PointerLeave, hover));
        rstd_try(listen(EventType::PointerMove, hover));
        rstd_try(listen(EventType::PointerMove, hover, RoutePhase::Bubble));
        rstd_try(listen(EventType::PointerDown, pointer));
        rstd_try(listen(EventType::PointerDown, pointer, RoutePhase::Bubble));
        return Ok(EffectLease([weak] {
            if (auto live = weak.upgrade()) {
                live->get()->motion.binding.disconnect();
                live->get()->events.disconnect();
                live->get()->session = nullptr;
            }
        }));
    }
};
}

auto text_field_layout(Vec<Element> children, TextFieldParts parts, const TextFieldPresentation &presentation,
                       Rc<TextFieldGeometry> geometry, FocusRequester focus, compose::State<bool> hovered,
                       source_location source) -> Element {
    auto body = element(FieldLayout{geometry.clone(), parts, presentation}, rstd::move(children), source)
                    .style(NodeStyleBuilder{}
                               .horizontal(Alignment::Stretch)
                               .vertical(Alignment::Stretch)
                               .enabled(presentation.options.enabled)
                               .build())
                    .behavior(compose::Key{"material3-text-field-decoration"_str},
                              FieldDecoration{geometry.clone(), presentation, focus, hovered});
    body = focus_properties(rstd::move(body), {.retain_on_pointer_press_inside = true});
    return stack({rstd::move(body)}, source).style(NodeStyleBuilder{}.hit_self(false).build());
}
}
