module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.slider_presentation;
import :styles.motion;
import vui.material3.tokens.foundation;
import vui.material3.tokens.slider;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
struct SliderIndicatorMotion {
    UiId target;
    Option<Serial> started;
    Scalar progress{};
    bool showing{};

    auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
        if (!showing || progress >= 1)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!started)
            started = Some(Serial(now));
        constexpr auto duration_ns = tokens::MotionTokens::DurationShort2 * 1'000'000;
        progress = min(Scalar(now - *started) / duration_ns, Scalar(1));
        rstd_try(context.invalidate_paint(target));
        if (progress >= 1)
            return Ok(MotionStatus::Idle);
        rstd_try(context.request_frame());
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::SliderIndicatorMotion> : ImplBase<vui::material3::SliderIndicatorMotion> {
    auto sample(vui::MotionContext &context, vui::FrameTiming timing) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context, timing);
    }
};
}

namespace vui::material3 {
namespace {
constexpr Scalar label_size = 28;
constexpr Scalar label_gap = 4;
constexpr Scalar label_tip = 6;
constexpr Scalar halo_radius = 24;
constexpr float halo_opacity = .24f;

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
    bool legacy, vertical, enabled;

    auto operator==(const SliderAppearance &other) const -> bool {
        return same_formatter(formatter, other.formatter) && typography == other.typography &&
               background == other.background && text == other.text && halo == other.halo && shadow == other.shadow &&
               visibility == other.visibility && legacy == other.legacy && vertical == other.vertical &&
               enabled == other.enabled;
    }

    auto clone() const -> SliderAppearance {
        return {copy_formatter(formatter), typography, background, text, halo, shadow, visibility, legacy, vertical,
                enabled};
    }
};

auto center_in(Scalar center, Scalar extent, Scalar available) -> Scalar {
    if (extent >= available)
        return center;
    return min(available - extent / 2, max(extent / 2, center));
}

auto label_decorator(Rect box, Point thumb, bool vertical) -> Result<Path, UiError> {
    constexpr Scalar cubic = .552284749831;
    const auto r = box.height / 2;
    const auto c = r * cubic;
    const auto x = box.x, y = box.y, right = x + box.width, bottom = y + box.height;
    const auto center = Point{x + box.width / 2, y + r};
    const auto arrow = r * .62;
    const auto corner1 = vertical ? Point{right - arrow, center.y - arrow} : Point{center.x - arrow, bottom - arrow};
    const auto corner2 = vertical ? Point{right - arrow, center.y + arrow} : Point{center.x + arrow, bottom - arrow};
    const auto tip = vertical ? Point{right + label_tip, thumb.y} : Point{thumb.x, bottom + label_tip};
    const PathCommand commands[]{
        {PathVerb::Move, {x + r, y}},
        {PathVerb::Line, {right - r, y}},
        {PathVerb::Cubic, {right, y + r}, {right - r + c, y}, {right, y + r - c}},
        {PathVerb::Cubic, {right - r, bottom}, {right, bottom - r + c}, {right - r + c, bottom}},
        {PathVerb::Line, {x + r, bottom}},
        {PathVerb::Cubic, {x, bottom - r}, {x + r - c, bottom}, {x, bottom - r + c}},
        {PathVerb::Cubic, {x + r, y}, {x, y + r - c}, {x + r - c, y}},
        {PathVerb::Close},
        {PathVerb::Move, corner1},
        {PathVerb::Line, vertical ? tip : corner2},
        {PathVerb::Line, vertical ? corner2 : tip},
        {PathVerb::Close},
    };
    auto path = rstd_try(Path::create(slice<PathCommand>::from_array(commands)), Err(UiError::PaintFailed));
    return Ok(rstd::move(path));
}

struct SliderPresentation {
    struct State {
        SliderAppearance appearance;
        UiSession *session{};
        UiId target{};
        String label;
        Option<TextLayout> text_layout;
        Option<rstd::rc::Rc<SliderIndicatorMotion>> indicator;
        MotionRegistration motion;
        Binding events, focus, availability;

        auto default_label(Scalar value) const -> String {
            if (appearance.visibility == SliderLabelVisibility::Floating) {
                const auto floor = __builtin_floor(value);
                const auto rounded = value - floor >= .5 ? floor + 1 : floor;
                return rstd::format("{:.0}", rounded == 0 ? Scalar{} : rounded);
            }
            return f64(value).trunc().to_primitive() == value ? rstd::format("{:.0}", value)
                                                            : rstd::format("{:.2}", value);
        }

        void prepare_label(Scalar value) {
            auto text = appearance.formatter ? (*appearance.formatter)(value) : default_label(value);
            if (text.as_str() != label.as_str()) {
                label = rstd::move(text);
                text_layout = {};
            }
            if (text_layout || label.as_str()->is_empty())
                return;
            const auto format = appearance.typography.format();
            auto layout = session->document().shape_text({.text = label.as_str(),
                                                          .family = format.family,
                                                          .size = format.size,
                                                          .wrap = TextWrap::None,
                                                          .bold = format.bold,
                                                          .max_lines = 1,
                                                          .character_spacing = format.character_spacing,
                                                          .line_height = format.line_height,
                                                          .line_height_alignment = format.line_height_alignment});
            if (layout.is_ok())
                text_layout = Some(layout.unwrap());
        }

        auto floating_progress(bool showing) -> Scalar {
            if (!indicator)
                return 1;
            auto &state = *indicator->get();
            if (state.showing != showing) {
                state.showing = showing;
                state.started = {};
                state.progress = 0;
                if (showing && !session->motion().request(motion.id))
                    state.progress = 1;
            }
            return state.progress;
        }

        void invalidate() {
            if (session)
                (void)session->document().invalidate_paint(target);
        }

        void detach() {
            focus.disconnect();
            availability.disconnect();
            events.disconnect();
            motion.binding.disconnect();
            indicator = {};
            session = nullptr;
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            auto &paint = context.paint();
            if (!session || !appearance.enabled) {
                (void)floating_progress(false);
                return context.draw_content();
            }
            auto &document = session->document();
            const auto status = Slider::status(document, paint.id());
            if (status.is_err()) {
                (void)floating_progress(false);
                return context.draw_content();
            }
            const auto &input = session->input();
            const bool floating = appearance.visibility == SliderLabelVisibility::Floating;
            const bool show_floating = floating && (status->pressed || input.hovered(target, PointerKind::Mouse) ||
                                                    input.hovered(target, PointerKind::Pen) ||
                                                    input.focus_state(target).is_focus_visible);
            const auto progress = floating_progress(show_floating);
            const bool show_label = appearance.visibility == SliderLabelVisibility::Always ||
                                    (appearance.visibility == SliderLabelVisibility::Automatic && status->dragging) ||
                                    (show_floating && progress > 0);
            const bool show_halo = appearance.legacy && (status->dragging || input.focused() == Some(paint.id()));
            if (!show_label && !show_halo)
                return context.draw_content();

            const auto parts = Slider::parts(document, paint.id());
            if (parts.is_err())
                return context.draw_content();
            const auto bounds = document.layout_slot(parts->handle);
            const auto geometry = document.content_geometry(paint.id());
            const auto inverse = paint.local_to_node().inverse();
            if (bounds.is_err() || !*bounds || geometry.is_err() || !inverse)
                return context.draw_content();

            const auto thumb = **bounds;
            const auto center = Point{thumb.x + thumb.width / 2, thumb.y + thumb.height / 2};
            const auto mapping = *inverse * geometry->local_to_node;
            auto &canvas = paint.canvas();
            if (show_halo) {
                canvas.save();
                canvas.transform(mapping);
                canvas.fill(Shape::circle(center, halo_radius), appearance.halo);
                canvas.restore();
            }
            rstd_try(context.draw_content());

            if (!show_label)
                return Ok(empty{});
            prepare_label(status->value);
            if (!text_layout)
                return Ok(empty{});
            const auto text_bounds = text_layout->typographic_bounds();
            if (floating) {
                constexpr Scalar diameter = 32;
                constexpr auto elevation = tokens::ElevationTokens::Level2;
                const auto height = max(diameter, text_bounds.height);
                const auto width = max(diameter, text_bounds.width);
                const auto box =
                    appearance.vertical ? Rect{thumb.x - label_gap - width, center.y - height / 2, width, height}
                                        : Rect{center.x - width / 2, thumb.y - label_gap - height, width, height};
                const auto middle = Point{box.x + width / 2, box.y + height / 2};
                const auto shape = Shape::rounded_rect(box, diameter / 2);
                const auto scale = motion_easing(MotionEasing::Standard, progress);
                const auto opacity = [alpha = float(progress)](Color color) {
                    return color.modulate({alpha, alpha, alpha, alpha});
                };
                canvas.save();
                canvas.transform(mapping *
                                 Transform{scale, 0, 0, scale, middle.x * (1 - scale), middle.y * (1 - scale)});
                canvas.shadow(shape, {.color = opacity(appearance.shadow),
                                      .offset = {0, elevation},
                                      .sigma = .75 * elevation});
                canvas.fill(shape, opacity(appearance.background));
                canvas.text(TextLayout(*text_layout), {middle.x - text_bounds.x - text_bounds.width / 2,
                                                      middle.y - text_bounds.y - text_bounds.height / 2},
                            opacity(appearance.text));
                canvas.restore();
                return Ok(empty{});
            }
            const auto height =
                appearance.legacy
                    ? max(label_size, text_bounds.height + 8)
                    : max(Scalar(32), text_bounds.height + 2 * tokens::SliderTokens::ValueIndicatorActiveBottomSpace);
            const auto width = max(height, text_bounds.width + (appearance.legacy ? 8 : 20));
            const auto y = center_in(center.y, height, geometry->size.height);
            const auto x = center_in(center.x, width, geometry->size.width);
            const auto gap = label_gap + (appearance.legacy ? label_tip : 0);
            const auto box = appearance.vertical ? Rect{thumb.x - gap - width, y - height / 2, width, height}
                                                 : Rect{x - width / 2, thumb.y - gap - height, width, height};
            canvas.save();
            canvas.transform(mapping);
            if (appearance.legacy) {
                auto path = label_decorator(box, center, appearance.vertical);
                if (path.is_err()) {
                    canvas.restore();
                    return Err(path.unwrap_err());
                }
                canvas.fill_path(path.unwrap(), appearance.background);
            } else {
                canvas.fill(Shape::capsule(box), appearance.background);
            }
            canvas.text(TextLayout(*text_layout),
                        {box.x + (width - text_bounds.width) / 2 - text_bounds.x,
                         box.y + (height - text_bounds.height) / 2 - text_bounds.y},
                        appearance.text);
            canvas.restore();
            return Ok(empty{});
        }
    };

    SliderAppearance appearance;

    auto create() const -> State { return {.appearance = appearance.clone()}; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.appearance == appearance)
            return Ok(empty{});
        if (state.appearance.typography != appearance.typography)
            state.text_layout = {};
        state.appearance = appearance.clone();
        rstd_try(context.document().invalidate_paint(context.target()),
                 Err(ComposeError(ComposeStage::Effect, Some<UiError>(_e))));
        return Ok(empty{});
    }
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        state.session = &context.session();
        if (appearance.visibility != SliderLabelVisibility::Floating)
            return Ok(EffectLease{});
        state.target = context.target();
        auto lease = EffectLease([weak = receiver.clone()] {
            if (auto live = weak.upgrade())
                live->get()->detach();
        });
        state.indicator = Some(rstd::rc::make_rc<SliderIndicatorMotion>(SliderIndicatorMotion{.target = state.target}));
        state.motion = rstd_try(state.session->motion().bind(state.indicator->downgrade()),
                                Err(ComposeError(ComposeStage::Effect, Some<UiError>(UiError::Limit))));
        state.events = context.document().bindings().make();
        auto &input = state.session->input();
        const auto input_error = [](InputError source) {
            auto error = ComposeError(ComposeStage::Effect);
            error.input = Some(source);
            return error;
        };
        for (auto type : {EventType::PointerEnter, EventType::PointerLeave}) {
            rstd_try(input.on(state.target, type, state.events.guard(),
                              [weak = receiver.clone()](auto &, const auto &event) {
                                  if (event.input.pointer_kind != PointerKind::Touch)
                                      if (auto live = weak.upgrade())
                                          live->get()->invalidate();
                              }),
                     Err(input_error(_e)));
        }
        state.focus = rstd_try(input.on_focus_changed(state.target, [weak = receiver.clone()](const FocusState &) {
            if (auto live = weak.upgrade())
                live->get()->invalidate();
        }), Err(input_error(_e)));
        state.availability =
            rstd_try(input.on_pointer_availability_changed(state.target, [weak = receiver.clone()](bool) {
                if (auto live = weak.upgrade())
                    live->get()->invalidate();
            }), Err(input_error(_e)));
        return Ok(rstd::move(lease));
    }
};
}

auto slider_presentation(Element control, const Theme &theme, const SliderOptions &options, const SliderStyle &style)
    -> Element {
    using namespace tokens::SliderTokens;
    const bool legacy = options.variant == SliderVariant::Legacy;
    const auto halo = style.thumb.modulate({halo_opacity, halo_opacity, halo_opacity, halo_opacity});
    const auto visibility = options.label_visibility == SliderLabelVisibility::Default
                                ? SliderLabelVisibility::Automatic
                                : options.label_visibility;
    const auto floating = visibility == SliderLabelVisibility::Floating;
    const auto shadow = theme.colors.shadow.modulate({.24f, .24f, .24f, .24f});
    return rstd::move(control).behavior(
        compose::Key{floating ? "material3-slider-floating-presentation"_str : "material3-slider-presentation"_str},
        SliderPresentation{{copy_formatter(options.format_value),
                            theme.typography.get(floating ? TypographyRole::LabelMedium
                                                         : legacy ? TypographyRole::BodySmall : TypographyRole::LabelLarge),
                            floating ? theme.colors.inverse_surface
                                     : legacy ? theme.colors.primary : theme.colors.get(ValueIndicatorContainerColor),
                            floating ? theme.colors.inverse_on_surface
                                     : legacy ? theme.colors.on_primary
                                              : theme.colors.get(ValueIndicatorLabelLabelTextColor),
                            halo, shadow, visibility, legacy, options.input.axis == SliderAxis::Vertical,
                            options.enabled}});
}
}
