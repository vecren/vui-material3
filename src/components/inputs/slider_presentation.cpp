module;
#include <rstd/macro.hpp>

module vui.material3;
import rstd;
import :components.inputs.slider_presentation;
import :styles.motion;
import vui.material3.tokens.foundation;
import vui.material3.tokens.slider;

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
constexpr Scalar label_gap = 4;
constexpr Scalar label_tip = 6;
constexpr Scalar halo_radius = 24;
constexpr float halo_opacity = .24f;
constexpr Scalar label_elevation = tokens::ElevationTokens::Level2;
constexpr Scalar label_shadow_sigma = .75 * label_elevation, label_shadow_spread = 3 * label_shadow_sigma;

using ValueFormatter = Action<String(Scalar)>;

auto copy_formatter(const Option<ValueFormatter> &formatter) -> Option<ValueFormatter> {
    return formatter ? Some(ValueFormatter(*formatter)) : None<ValueFormatter>();
}

auto same_formatter(const Option<ValueFormatter> &a, const Option<ValueFormatter> &b) -> bool {
    return a.is_some() == b.is_some() && (!a || a->same_instance(*b));
}

struct SliderAppearance {
    Option<ValueFormatter> formatter;
    TypographyStyle typography;
    Color background, text, halo, shadow;
    SliderLabelVisibility visibility;
    bool legacy, vertical, enabled, range;

    auto operator==(const SliderAppearance &other) const -> bool {
        return same_formatter(formatter, other.formatter) && typography == other.typography &&
               background == other.background && text == other.text && halo == other.halo && shadow == other.shadow &&
               visibility == other.visibility && legacy == other.legacy && vertical == other.vertical &&
               enabled == other.enabled && range == other.range;
    }

    auto clone() const -> SliderAppearance {
        return { copy_formatter(formatter),
                 typography,
                 background,
                 text,
                 halo,
                 shadow,
                 visibility,
                 legacy,
                 vertical,
                 enabled,
                 range };
    }

    auto floating() const -> bool { return visibility == SliderLabelVisibility::Floating; }
};

struct ThumbView {
    UiId node;
    Scalar value {};
    bool pressed {}, dragging {}, focused {};
};

auto hovered(const EventRouter &input, UiId node) -> bool {
    return input.hovered(node, PointerKind::Mouse) || input.hovered(node, PointerKind::Pen);
}

auto default_label(Scalar value, bool floating) -> String {
    if (floating) {
        const auto floor = rstd::f64(value).floor().to_primitive();
        const auto rounded = value - floor >= .5 ? floor + 1 : floor;
        return rstd::format("{:.0}", rounded == 0 ? Scalar {} : rounded);
    }
    return f64(value).trunc().to_primitive() == value ? rstd::format("{:.0}", value) : rstd::format("{:.2}", value);
}

struct ThumbLabel {
    String text;
    Option<TextLayout> layout;
    Option<Scalar> value;
    Scalar layout_width {};
    Scalar progress {}, from {};
    Serial started {};
    bool showing {};

    void prepare(UiDocument &document, const SliderAppearance &appearance, Scalar next, Scalar width) {
        if (value && *value == next && layout_width == width)
            return;
        auto formatted =
            appearance.formatter ? (*appearance.formatter)(next) : default_label(next, appearance.floating());
        value = Some(Scalar(next));
        if (text.as_str() == formatted.as_str() && layout_width == width)
            return;
        text = rstd::move(formatted);
        layout_width = width;
        layout = {};
        if (text.as_str()->is_empty() || width <= 0)
            return;
        const auto format = appearance.typography.format();
        auto shaped = document.shape_text({ .text = text.as_str(),
                                            .family = format.family,
                                            .size = format.size,
                                            .width = Some(Scalar(width)),
                                            .wrap = TextWrap::None,
                                            .bold = format.bold,
                                            .max_lines = 1,
                                            .overflow = TextOverflow::Ellipsis,
                                            .character_spacing = format.character_spacing,
                                            .line_height = format.line_height,
                                            .line_height_alignment = format.line_height_alignment,
                                            .weight = format.weight });
        if (shaped.is_ok())
            layout = Some(shaped.unwrap());
    }

    auto sample(Serial now, bool show) -> bool {
        constexpr auto duration = tokens::MotionTokens::DurationShort2 * 1'000'000;
        if (now >= started) {
            const auto delta = Scalar(now - started) / duration;
            progress = showing ? min(Scalar(1), from + delta) : max(Scalar(0), from - delta);
        }
        if (showing != show) {
            from = progress;
            started = now;
            showing = show;
        }
        return progress != Scalar(showing);
    }

    void hide() {
        showing = false;
        progress = from = 0;
    }
    void forget_layout() {
        value = {};
        layout = {};
        layout_width = 0;
    }
};

auto clamp_position(Scalar leading, Scalar extent, Scalar available, Scalar margin) -> Scalar {
    return min(max(margin, available - margin - extent), max(margin, leading));
}

auto anchor_rect(const UiUpdate &accepted, UiId node, Size surface) -> Option<Rect> {
    const auto *thumb = accepted.get(node);
    if (!thumb)
        return None();
    const auto visible = visible_surface_bounds(accepted, node, thumb->layout_bounds);
    if (!visible || visible->x >= surface.width || visible->y >= surface.height || visible->x + visible->width <= 0 ||
        visible->y + visible->height <= 0)
        return None();
    const auto transform = accepted.local_to_surface(node);
    if (transform.is_err())
        return None();
    const auto &bounds = thumb->layout_bounds;
    const Point corners[] { transform->map({ bounds.x, bounds.y }), transform->map({ bounds.x + bounds.width, bounds.y }), transform->map({ bounds.x, bounds.y + bounds.height }), transform->map({ bounds.x + bounds.width, bounds.y + bounds.height }) };
    auto low = corners[0], high = low;
    for (const auto point : corners) {
        low = { min(low.x, point.x), min(low.y, point.y) };
        high = { max(high.x, point.x), max(high.y, point.y) };
    }
    const Rect rect { low.x, low.y, high.x - low.x, high.y - low.y };
    return rect.valid() ? Some(Rect(rect)) : None<Rect>();
}

auto label_decorator(Rect box, Point thumb, bool vertical, bool after) -> Result<Path, PathError> {
    constexpr Scalar cubic = .552284749831;
    const auto r = min(box.height, box.width) / 2;
    const auto c = r * cubic;
    const auto x = box.x, y = box.y, right = x + box.width, bottom = y + box.height;
    const auto center = Point { x + box.width / 2, y + box.height / 2 };
    const auto arrow = r * .62;
    const auto edge = vertical ? (after ? x : right) : (after ? y : bottom);
    const auto inset = edge + (after ? arrow : -arrow);
    const auto endpoint = edge + (after ? -label_tip : label_tip);
    const auto corner1 = vertical ? Point { inset, center.y - arrow } : Point { center.x - arrow, inset };
    const auto corner2 = vertical ? Point { inset, center.y + arrow } : Point { center.x + arrow, inset };
    const auto tip = vertical ? Point { endpoint, thumb.y } : Point { thumb.x, endpoint };
    const auto first = vertical != after ? tip : corner2;
    const auto second = vertical != after ? corner2 : tip;
    const PathCommand commands[] {
        { PathVerb::Move, { x + r, y } },
        { PathVerb::Line, { right - r, y } },
        { PathVerb::Cubic, { right, y + r }, { right - r + c, y }, { right, y + r - c } },
        { PathVerb::Line, { right, bottom - r } },
        { PathVerb::Cubic, { right - r, bottom }, { right, bottom - r + c }, { right - r + c, bottom } },
        { PathVerb::Line, { x + r, bottom } },
        { PathVerb::Cubic, { x, bottom - r }, { x + r - c, bottom }, { x, bottom - r + c } },
        { PathVerb::Line, { x, y + r } },
        { PathVerb::Cubic, { x + r, y }, { x, y + r - c }, { x + r - c, y } },
        { PathVerb::Close },
        { PathVerb::Move, corner1 },
        { PathVerb::Line, first },
        { PathVerb::Line, second },
        { PathVerb::Close },
    };
    return Path::create(slice<PathCommand>::from_array(commands));
}

auto label_padding(const SliderAppearance &appearance) -> Scalar {
    return appearance.floating() ? 0 : appearance.legacy ? 8
                                                         : 20;
}

void record_label(Vec<FrameDraw> &draws, const SliderAppearance &appearance, const TextLayout &layout,
                  const Rect &thumb, Size surface, Scalar margin, Scalar progress) {
    const bool floating = appearance.floating();
    const auto text = layout.typographic_bounds();
    const auto height =
        min(surface.height - margin * 2,
            appearance.legacy && !floating
                ? max(Scalar(28), text.height + 8)
                : max(Scalar(32),
                      text.height + (floating ? 0 : 2 * tokens::SliderTokens::ValueIndicatorActiveBottomSpace)));
    const auto width = min(surface.width - margin * 2, max(height, text.width + label_padding(appearance)));
    if (width <= 0 || height <= 0)
        return;
    const Point center { thumb.x + thumb.width / 2, thumb.y + thumb.height / 2 };
    const auto gap = label_gap + (appearance.legacy && !floating ? label_tip : 0);
    const auto before = appearance.vertical ? thumb.x : thumb.y;
    const auto extent = appearance.vertical ? width : height;
    const auto available = appearance.vertical ? surface.width : surface.height;
    const auto trailing = before + (appearance.vertical ? thumb.width : thumb.height);
    const bool after = before - gap - extent < margin && available - trailing > before;
    const auto main = after ? trailing + gap : before - gap - extent;
    const Rect box = appearance.vertical
                         ? Rect { clamp_position(main, width, surface.width, margin),
                                  clamp_position(center.y - height / 2, height, surface.height, margin),
                                  width,
                                  height }
                         : Rect { clamp_position(center.x - width / 2, width, surface.width, margin),
                                  clamp_position(main, height, surface.height, margin),
                                  width,
                                  height };
    const Point middle { box.x + width / 2, box.y + height / 2 };
    Transform transform;
    auto tint = [alpha = float(progress)](Color color) {
        return color.modulate({ alpha, alpha, alpha, alpha });
    };
    if (floating) {
        const auto scale = motion_easing(MotionEasing::Standard, progress);
        transform = { scale, 0, 0, scale, middle.x * (1 - scale), middle.y * (1 - scale) };
        auto caster = Shape::rounded_rect(box, 16).normalized();
        caster.bounds.y += label_elevation;
        const Rect shadow_bounds { box.x - label_shadow_spread, caster.bounds.y - label_shadow_spread, width + 2 * label_shadow_spread, height + 2 * label_shadow_spread };
        draws.push(FrameDraw::ShapeShadow(caster, shadow_bounds, label_shadow_sigma, tint(appearance.shadow), transform, no_clip, RenderId {}, false));
    }
    if (appearance.legacy && !floating) {
        auto path = label_decorator(box, center, appearance.vertical, after);
        if (path.is_ok())
            draws.push(FrameDraw::Path(path.unwrap(), appearance.background, PathFillRule::NonZero, transform, no_clip, RenderId {}));
    } else {
        const auto shape = floating ? Shape::rounded_rect(box, 16) : Shape::capsule(box);
        draws.push(FrameDraw::Shape(shape.normalized(), tint(appearance.background), Scalar(0), transform, no_clip, RenderId {}));
    }
    const Point origin { middle.x - text.x - text.width / 2, middle.y - text.y - text.height / 2 };
    draws.push(FrameDraw::Text(TextLayout(layout), origin, tint(appearance.text), transform, no_clip, RenderId {}));
}
}

struct SliderPresentationState {
    SliderAppearance appearance;
    UiSession *session {};
    UiId target {};
    ThumbLabel labels[2];
    Binding overlay;

    void wake() {
        if (session && overlay.alive())
            (void)session->frame_content().request(overlay.guard());
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        if (!session || !appearance.legacy || !appearance.enabled)
            return context.draw_content();
        auto &document = session->document();
        const auto status = Slider::status(document, target);
        if (!status || (!status->dragging && session->input().focused() != Some(UiId(target))))
            return context.draw_content();
        const auto parts = Slider::parts(document, target);
        if (!parts)
            return context.draw_content();
        auto &paint = context.paint();
        const auto bounds = document.layout_slot(parts->handle);
        const auto geometry = document.content_geometry(target);
        const auto inverse = paint.local_to_node().inverse();
        if (bounds.is_err() || !*bounds || geometry.is_err() || !inverse)
            return context.draw_content();
        const auto thumb = **bounds;
        const Point center { thumb.x + thumb.width / 2, thumb.y + thumb.height / 2 };
        auto &canvas = paint.canvas();
        canvas.save();
        canvas.transform(*inverse * geometry->local_to_node);
        canvas.fill(Shape::circle(center, halo_radius), appearance.halo);
        canvas.restore();
        return context.draw_content();
    }

    auto record(const UiUpdate &accepted, SurfaceInfo surface, Vec<FrameDraw> &draws)
        -> Result<FrameContentStatus, FrameError> {
        if (!session || !appearance.enabled || appearance.visibility == SliderLabelVisibility::Never ||
            !accepted.get(target) || !session->input().pointer_scope_allows(target)) {
            for (auto &label : labels)
                label.hide();
            return Ok(FrameContentStatus::Idle);
        }
        auto &document = session->document();
        const auto &input = session->input();
        ThumbView thumbs[2];
        if (appearance.range) {
            const auto status = RangeSlider::status(document, target);
            const auto parts = RangeSlider::parts(document, target);
            if (!status || !parts)
                return Ok(FrameContentStatus::Idle);
            const auto resolve = [&](RangeSliderThumb thumb, UiId node, Scalar value) {
                return ThumbView { node, value, status->pressed == Some(RangeSliderThumb(thumb)), status->dragging == Some(RangeSliderThumb(thumb)), status->focused == Some(RangeSliderThumb(thumb)) && input.focus_state(node).is_focus_visible };
            };
            thumbs[0] = resolve(RangeSliderThumb::Start, parts->start, status->values.start);
            thumbs[1] = resolve(RangeSliderThumb::End, parts->end, status->values.end);
        } else {
            const auto status = Slider::status(document, target);
            const auto parts = Slider::parts(document, target);
            if (!status || !parts)
                return Ok(FrameContentStatus::Idle);
            thumbs[1] = { parts->handle, status->value, status->pressed, status->dragging, input.focus_state(target).is_focus_visible };
        }
        const bool floating = appearance.floating();
        const bool available = input.pointer_available(target);
        const auto active = [&](const ThumbView &thumb) {
            if (!thumb.node.valid() || !available)
                return false;
            if (thumb.pressed)
                return true;
            if (thumbs[0].pressed || thumbs[1].pressed)
                return false;
            return thumb.focused || hovered(input, appearance.range ? thumb.node : target);
        };
        const auto now = accepted.animation_sample_time().unwrap_or(Serial {});
        const auto margin = floating            ? label_shadow_spread + label_elevation
                            : appearance.legacy ? label_tip
                                                : label_gap;
        bool animating {};
        const auto foreground = thumbs[0].pressed || thumbs[0].dragging || thumbs[0].focused ? 0u : 1u;
        for (auto index : { 1u - foreground, foreground }) {
            auto &label = labels[index];
            const auto &thumb = thumbs[index];
            const bool show =
                floating ? active(thumb) : appearance.visibility == SliderLabelVisibility::Always || thumb.dragging;
            if (!show && (!floating || (!label.showing && label.progress <= 0)))
                continue;
            const auto anchor = anchor_rect(accepted, thumb.node, surface.logical_size);
            if (!anchor) {
                label.hide();
                continue;
            }
            if (floating) {
                animating |= label.sample(now, show);
                if (label.progress <= 0)
                    continue;
            }
            label.prepare(document, appearance, thumb.value, surface.logical_size.width - 2 * margin - label_padding(appearance));
            if (label.layout)
                record_label(draws, appearance, *label.layout, *anchor, surface.logical_size, margin, floating ? label.progress : 1);
        }
        return Ok(animating ? FrameContentStatus::Running : FrameContentStatus::Idle);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::FrameOverlayDriver, vui::material3::SliderPresentationState>
    : ImplBase<vui::material3::SliderPresentationState> {
    auto record(const vui::UiUpdate &accepted, vui::SurfaceInfo surface, Vec<vui::FrameDraw> &draws)
        -> Result<vui::FrameContentStatus, vui::FrameError> {
        return self().record(accepted, surface, draws);
    }
};
}

namespace vui::material3 {
namespace {
struct SliderLabelOverlay {
    using Node = SliderLabelOverlay;
    Weak<SliderPresentationState> receiver;

    auto create() const -> ComposeResult<Node> { return Ok(Node { receiver.clone() }); }
    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty {}); }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        auto live = receiver.upgrade();
        if (!live)
            return Err(ComposeError(ComposeStage::Effect, Some(UiError::Cancelled)));
        live->get()->overlay =
            rstd_try(context.session().frame_content().bind_overlay(receiver.clone()),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        return Ok(EffectLease([weak = receiver.clone()] {
            if (auto state = weak.upgrade()) {
                state->get()->overlay.disconnect();
                for (auto &label : state->get()->labels)
                    label.hide();
            }
        }));
    }
};

struct FloatingSliderLabelInput {
    using Node = FloatingSliderLabelInput;
    Weak<SliderPresentationState> receiver;

    auto create() const -> ComposeResult<Node> { return Ok(Node { receiver.clone() }); }
    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> { return Ok(empty {}); }

    auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
        auto events = context.document().bindings().make();
        auto &input = context.session().input();
        const auto target = context.target();
        const auto input_error = [](InputError cause) {
            auto error = ComposeError(ComposeStage::Effect);
            error.input = Some(cause);
            return error;
        };
        const auto wake = [weak = receiver.clone()] {
            if (auto live = weak.upgrade())
                live->get()->wake();
        };
        for (auto phase : { RoutePhase::Capture, RoutePhase::Target })
            for (auto type : { EventType::PointerEnter, EventType::PointerLeave, EventType::PointerDown, EventType::PointerUp, EventType::PointerCancel, EventType::FocusGained, EventType::FocusLost })
                rstd_try(input.on(target, type, events.guard(), [wake](auto &, const auto &) {
                    wake();
                },
                                  phase),
                         Err(input_error(_e)));
        auto focus = rstd_try(input.on_focus_changed(target, [wake](const FocusState &) {
            wake();
        }),
                              Err(input_error(_e)));
        auto availability = rstd_try(input.on_pointer_availability_changed(target, [wake](bool) {
            wake();
        }),
                                     Err(input_error(_e)));
        return Ok(EffectLease([events = rstd::move(events), focus = rstd::move(focus), availability = rstd::move(availability)]() mutable {
            availability.disconnect();
            focus.disconnect();
            events.disconnect();
        }));
    }
};

struct SliderPresentation {
    struct Node {
        static constexpr bool auto_invalidate = false;
        Rc<SliderPresentationState> state;

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> { return state.get()->draw(context); }

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            state.get()->session = &context.session();
            state.get()->target = context.target();
            return Ok(EffectLease([weak = state.downgrade()] {
                if (auto live = weak.upgrade())
                    live->get()->session = nullptr;
            }));
        }
    };

    SliderAppearance appearance;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { make_rc<SliderPresentationState>(SliderPresentationState { .appearance = appearance.clone() }) });
    }

    auto delegates(const Node &node, ModifierDelegates &children) const -> ComposeResult<empty> {
        if (appearance.visibility != SliderLabelVisibility::Never)
            children.add(SliderLabelOverlay { node.state.downgrade() });
        if (appearance.floating())
            children.add(FloatingSliderLabelInput { node.state.downgrade() });
        return Ok(empty {});
    }

    auto update(Node &node, BehaviorContext &context) const -> ComposeResult<empty> {
        auto &state = *node.state.get();
        if (state.appearance == appearance)
            return Ok(empty {});
        const bool floating_changed = state.appearance.floating() != appearance.floating();
        if (floating_changed)
            for (auto &label : state.labels)
                label.hide();
        if (floating_changed || state.appearance.typography != appearance.typography ||
            !same_formatter(state.appearance.formatter, appearance.formatter))
            for (auto &label : state.labels)
                label.forget_layout();
        if (state.appearance.legacy || appearance.legacy)
            context.invalidate_draw();
        state.appearance = appearance.clone();
        state.wake();
        return Ok(empty {});
    }
};

auto present(Element control, const Theme &theme, const SliderStyle &style,
             const compose::OptionalAction<String(Scalar)> &formatter, SliderLabelVisibility visibility, bool legacy,
             bool vertical, bool enabled, bool range) -> Element {
    using namespace tokens::SliderTokens;
    const auto halo = style.thumb.modulate({ halo_opacity, halo_opacity, halo_opacity, halo_opacity });
    const auto floating = visibility == SliderLabelVisibility::Floating;
    const auto shadow = theme.colors.shadow.modulate({ .24f, .24f, .24f, .24f });
    SliderAppearance appearance { formatter ? Some(ValueFormatter(*formatter)) : None<ValueFormatter>(),
                                  theme.typography.get(floating ? TypographyRole::LabelMedium
                                                       : legacy ? TypographyRole::BodySmall
                                                                : TypographyRole::LabelLarge),
                                  floating ? theme.colors.inverse_surface
                                  : legacy ? theme.colors.primary
                                           : theme.colors.get(ValueIndicatorContainerColor),
                                  floating ? theme.colors.inverse_on_surface
                                  : legacy ? theme.colors.on_primary
                                           : theme.colors.get(ValueIndicatorLabelLabelTextColor),
                                  halo,
                                  shadow,
                                  visibility,
                                  legacy,
                                  vertical,
                                  enabled,
                                  range };
    return rstd::move(control).behavior(SliderPresentation { rstd::move(appearance) });
}
}

auto slider_presentation(Element control, const Theme &theme, const SliderArgs &options, const SliderStyle &style)
    -> Element {
    const auto visibility = options.label_visibility == SliderLabelVisibility::Default
                                ? SliderLabelVisibility::Automatic
                                : options.label_visibility;
    return present(rstd::move(control), theme, style, options.format_value, visibility, options.variant == SliderVariant::Legacy, options.input.axis == SliderAxis::Vertical, options.enabled, false);
}

auto range_slider_presentation(Element control, const Theme &theme, const RangeSliderArgs &options,
                               const SliderStyle &style) -> Element {
    return present(rstd::move(control), theme, style, options.format_value, options.label_visibility, false, options.input.axis == SliderAxis::Vertical, options.enabled, true);
}
}
