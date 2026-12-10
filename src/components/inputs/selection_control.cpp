module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.selection_control;
import :components.buttons.button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
namespace check_tokens = tokens::CheckboxTokens;
namespace radio_tokens = tokens::RadioButtonTokens;

constexpr Color transparent { 0, 0, 0, 0 };
constexpr Serial clear_mark_delay = 100'000'000;
constexpr Scalar radio_stroke = 2;
constexpr Scalar radio_dot_size = 12;
constexpr Scalar radio_padding = 2;

enum class Indicator { Checkbox,
                       Radio };

auto unit(Scalar value) -> Scalar { return min(Scalar(1), max(Scalar(0), value)); }
auto mix(Scalar from, Scalar to, Scalar t) -> Scalar { return from + (to - from) * t; }
auto opacity(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

auto mix(Color from, Color to, Scalar t) -> Color {
    return { float(mix(from.r, to.r, t)), float(mix(from.g, to.g, t)), float(mix(from.b, to.b, t)), float(mix(from.a, to.a, t)) };
}

auto shifted(Point point, Point direction, Scalar extent) -> Point {
    return { point.x + extent * direction.x, point.y + extent * direction.y };
}

auto draw_mark(Canvas &canvas, Rect box, Scalar fraction, Scalar flatten, Scalar width, Color color)
    -> Result<empty, UiError> {
    if (fraction <= 0 || color.a == 0 || width <= 0)
        return Ok(empty {});
    auto point = [&](Scalar x, Scalar y) -> Point {
        return { box.x + x * box.width, box.y + y * box.height };
    };
    const auto start = point(.25, .5);
    const auto join = point(mix(.4, .5, flatten), mix(.65, .5, flatten));
    const auto finish = point(.75, mix(.3, .5, flatten));
    const auto a = f64(join.x - start.x).hypot(f64(join.y - start.y)).to_primitive();
    const auto b = f64(finish.x - join.x).hypot(f64(finish.y - join.y)).to_primitive();
    const Point first { (join.x - start.x) / a, (join.y - start.y) / a };
    const Point second { (finish.x - join.x) / b, (finish.y - join.y) / b };
    const Point n1 { -first.y, first.x }, n2 { -second.y, second.x };
    const auto half = width / 2;
    const auto length = (a + b) * fraction;
    const auto head = shifted(start, first, -half);
    const auto tail = length <= a ? shifted(start, first, length + half) : shifted(join, second, length - a + half);
    const auto end_normal = length <= a ? n1 : n2;
    Vec<PathCommand> points;
    points.push({ PathVerb::Move, shifted(head, n1, half) });
    auto corner = [&](Scalar offset) -> Point {
        return shifted(join, { n1.x + n2.x, n1.y + n2.y }, offset / (1 + first.x * second.x + first.y * second.y));
    };
    if (length > a)
        points.push({ PathVerb::Line, corner(half) });
    points.push({ PathVerb::Line, shifted(tail, end_normal, half) });
    points.push({ PathVerb::Line, shifted(tail, end_normal, -half) });
    if (length > a)
        points.push({ PathVerb::Line, corner(-half) });
    points.push({ PathVerb::Line, shifted(head, n1, -half) });
    points.push({ PathVerb::Close });
    auto path = rstd_try(Path::create(points.as_slice()), Err(UiError::InvalidValue));
    canvas.fill_path(rstd::move(path), color);
    return Ok(empty {});
}

struct IndicatorStyle {
    Indicator kind;
    CheckboxState state;
    CheckboxStateColors colors;
    MotionScheme motion;
    Scalar outline_width, mark_width;
    bool enabled;

    auto marked() const -> bool { return state != CheckboxState::Unchecked; }
    auto mixed() const -> bool { return state == CheckboxState::Indeterminate; }
    friend auto operator==(const IndicatorStyle &, const IndicatorStyle &) -> bool = default;
};
} // namespace

struct SelectionGraphicState {
    auto attach(BehaviorContext &context, Weak<SelectionGraphicState> receiver) -> ComposeResult<EffectLease>;

    IndicatorStyle style;
    CheckboxStateColors previous;
    SpringTransition amount, flatten, color { 1 };
    UiSession *session {};
    UiId node;
    MotionId motion;
    Serial time {};
    Option<Serial> clear_at;

    explicit SelectionGraphicState(IndicatorStyle value)
        : style(value), previous(value.colors), amount(value.marked() ? 1 : 0), flatten(value.mixed() ? 1 : 0) {}

    auto sampled_colors() const -> CheckboxStateColors {
        const auto t = unit(color.sample(time).value);
        return { mix(previous.box, style.colors.box, t), mix(previous.outline, style.colors.outline, t), mix(previous.mark, style.colors.mark, t) };
    }

    auto update(IndicatorStyle next) -> Result<empty, UiError> {
        if (style == next)
            return Ok(empty {});
        if (!session) {
            *this = SelectionGraphicState(next);
            return Ok(empty {});
        }
        auto &document = session->document();
        time = max(time, document.animation_sample_time().unwrap_or(time));
        if (style.colors != next.colors || style.enabled != next.enabled) {
            previous = sampled_colors();
            color.snap(next.enabled && style.enabled ? 0 : 1, time);
        }
        const auto fast_exit = next.kind == Indicator::Checkbox && !next.marked();
        color.retarget(1, time, fast_exit ? next.motion.fast_effects : next.motion.default_effects);
        if (next.state != style.state || next.motion != style.motion) {
            if (next.kind == Indicator::Radio) {
                amount.retarget(next.marked() ? 1 : 0, time, next.motion.fast_spatial);
            } else if (!next.marked() && style.marked()) {
                clear_at = Some(time + min(clear_mark_delay, ~Serial {} - time));
                amount.snap(amount.sample(time).value, time);
                flatten.snap(flatten.sample(time).value, time);
            } else if (next.marked()) {
                if (!style.marked() && !clear_at)
                    flatten.snap(next.mixed() ? 1 : 0, time);
                clear_at = None();
                amount.retarget(1, time, next.motion.default_spatial);
                flatten.retarget(next.mixed() ? 1 : 0, time, next.motion.default_spatial);
            }
        }
        style = next;
        rstd_try(document.invalidate_paint(node));
        (void)session->motion().request(motion);
        return Ok(empty {});
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        if (clear_at && time >= *clear_at) {
            amount.snap(0, time);
            flatten.snap(0, time);
            clear_at = None();
        }
        rstd_try(session->document().invalidate_paint(node), Err(MotionError::Unavailable));
        if (!clear_at && !amount.running(time) && !flatten.running(time) && !color.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        auto next = time + min(interval, ~Serial {} - time);
        if (clear_at)
            next = min(next, *clear_at);
        rstd_try(context.request_tick(next));
        return Ok(MotionStatus::Running);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto size = context.paint().size();
        auto &canvas = context.paint().canvas();
        const Point center { size.width / 2, size.height / 2 };
        const auto face = sampled_colors();
        const auto progress = unit(amount.sample(time).value);
        if (style.kind == Indicator::Radio) {
            canvas.border(Shape::circle(center, radio_tokens::IconSize / 2), radio_stroke, face.outline);
            const auto radius = progress * radio_dot_size / 2 - radio_stroke / 2;
            if (radius > 0)
                canvas.fill(Shape::circle(center, radius), face.mark);
        } else {
            constexpr auto side = check_tokens::ContainerSize;
            const Rect bounds { center.x - side / 2, center.y - side / 2, side, side };
            const auto box = check_tokens::ContainerShape.resolve(bounds);
            if (face.box == face.outline || style.outline_width == 0 || face.outline.a == 0) {
                if (face.box.a > 0)
                    canvas.fill(box, face.box);
            } else {
                if (face.box.a > 0)
                    canvas.fill(box.inset(style.outline_width), face.box);
                canvas.border(box, style.outline_width, face.outline);
            }
            rstd_try(
                draw_mark(canvas, bounds, progress, unit(flatten.sample(time).value), style.mark_width, face.mark));
        }
        return context.draw_content();
    }
};
} // namespace vui::material3

namespace rstd {
using vui::material3::SelectionGraphicState;
template <>
struct Impl<vui::DrawModifier, SelectionGraphicState> : ImplBase<SelectionGraphicState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <>
struct Impl<vui::MotionDriver, SelectionGraphicState> : ImplBase<SelectionGraphicState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {

auto SelectionGraphicState::attach(BehaviorContext &context, Weak<SelectionGraphicState> receiver) -> ComposeResult<EffectLease> {
    session = &context.session();
    node = context.target();
    auto registered = rstd_try(session->motion().bind(rstd::move(receiver)),
                               Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    motion = registered.id;
    return Ok(EffectLease([binding = rstd::move(registered.binding)]() mutable {
        binding.disconnect();
    }));
}

namespace {
struct SelectionGraphic {
    using Node = SelectionGraphicState;
    IndicatorStyle style;

    auto create() const -> ComposeResult<Node> { return Ok(Node(style)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        rstd_try(state.update(style), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty {});
    }
};

auto selection_control(ref<str> label, IndicatorStyle indicator, const Theme &theme, Option<ClickAction> clicked,
                       Color layer, Color focus, Option<ButtonInteractionSource> source, source_location location)
    -> Element {
    const auto radio = indicator.kind == Indicator::Radio;
    const auto extent = radio ? radio_tokens::IconSize + 2 * radio_padding : check_tokens::ContainerSize;
    auto graphic = native(LayoutKind::Leaf, {}, location)
                       .style(NodeStyleBuilder {}.width(extent).height(extent).hit_test_visible(false).build())
                       .behavior(SelectionGraphic { indicator });
    if (!clicked)
        return graphic;

    auto style = button_style(theme, ButtonVariant::Text);
    const auto layer_size = radio ? radio_tokens::StateLayerSize : check_tokens::StateLayerSize;
    const auto layer_shape = ShapeSpec::rounded(layer_size / 2);
    style.container = style.disabled_container = style.outline = transparent;
    style.content = layer;
    style.focus = focus;
    style.content_padding = {};
    style.minimum_width = style.container_height = layer_size;
    SemanticsPatch description { .role = Some(radio ? SemanticsRole::RadioButton : SemanticsRole::Checkbox),
                                 .label = Some(String::make(label)),
                                 .indeterminate = Some(indicator.mixed()) };
    if (!indicator.mixed())
        description.checked = Some(indicator.marked());
    auto button = button_surface(rstd::move(graphic), rstd::move(clicked).unwrap(), style, { layer_shape, layer_shape }, theme.motion, { .enabled = indicator.enabled, .interaction_source = rstd::move(source), .indication = { .focus = ButtonFocusIndication::InsetRing } }, location);
    return rstd::move(button).modifier(compose::Modifier {}.then(semantics(rstd::move(description))));
}

auto check_appearance(const CheckboxColors &colors, bool enabled, CheckboxState state) -> CheckboxStateColors {
    switch (state) {
    case CheckboxState::Unchecked:
        return enabled ? colors.unchecked : colors.disabled_unchecked;
    case CheckboxState::Checked:
        return enabled ? colors.checked : colors.disabled_checked;
    case CheckboxState::Indeterminate:
        return enabled ? colors.indeterminate : colors.disabled_indeterminate;
    }
    return {};
}

auto make_checkbox(ref<str> label, CheckboxState state, Option<ClickAction> clicked, CheckboxOptions options,
                   source_location location) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto colors = options.colors.unwrap_or(checkbox_colors(theme, options.error));
    const auto face = check_appearance(colors, options.enabled, state);
    if (unsigned(state) > unsigned(CheckboxState::Indeterminate) || !face.box.valid() || !face.outline.valid() ||
        !face.mark.valid() || !finite(options.checkmark_stroke) || options.checkmark_stroke < 0 ||
        !finite(options.outline_stroke) || options.outline_stroke < 0 ||
        options.checkmark_stroke > check_tokens::ContainerSize / 2 ||
        options.outline_stroke > check_tokens::ContainerSize / 2)
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    return selection_control(label,
                             { Indicator::Checkbox, state, face, theme.motion, options.outline_stroke, options.checkmark_stroke, options.enabled },
                             theme,
                             rstd::move(clicked),
                             face.outline,
                             theme.colors.get(check_tokens::FocusIndicatorColor),
                             rstd::move(options.interaction_source),
                             location);
}

auto make_radio(ref<str> label, bool selected, Option<ClickAction> clicked, RadioButtonOptions options,
                source_location location) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto colors = options.colors.unwrap_or(radio_button_colors(theme));
    const auto face = options.enabled ? (selected ? colors.selected : colors.unselected)
                                      : (selected ? colors.disabled_selected : colors.disabled_unselected);
    if (!face.valid())
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    return selection_control(label,
                             { Indicator::Radio,
                               selected ? CheckboxState::Checked : CheckboxState::Unchecked,
                               { transparent, face, face },
                               theme.motion,
                               radio_stroke,
                               0,
                               options.enabled },
                             theme,
                             rstd::move(clicked),
                             face,
                             theme.colors.secondary,
                             rstd::move(options.interaction_source),
                             location);
}
} // namespace

auto checkbox_colors(const Theme &theme, bool error) -> CheckboxColors {
    const auto &colors = theme.colors;
    const auto fill =
        colors.get(error ? check_tokens::SelectedErrorContainerColor : check_tokens::SelectedContainerColor);
    const auto mark = colors.get(error ? check_tokens::SelectedErrorIconColor : check_tokens::SelectedIconColor);
    const auto outline =
        colors.get(error ? check_tokens::UnselectedErrorOutlineColor : check_tokens::UnselectedOutlineColor);
    const auto disabled_fill = opacity(colors.get(check_tokens::SelectedDisabledContainerColor),
                                       check_tokens::SelectedDisabledContainerOpacity);
    const auto disabled_outline = opacity(colors.get(check_tokens::UnselectedDisabledOutlineColor),
                                          check_tokens::UnselectedDisabledContainerOpacity);
    const CheckboxStateColors selected { fill, fill, mark };
    const CheckboxStateColors disabled_selected { disabled_fill, disabled_fill, colors.get(check_tokens::SelectedDisabledIconColor) };
    return { { transparent, outline, transparent }, selected, selected, { transparent, disabled_outline, transparent }, disabled_selected, disabled_selected };
}

auto checkbox(String label, bool checked, Action<void(bool)> on_change, CheckboxOptions options, source_location source)
    -> Element {
    return make_checkbox(label, checked ? CheckboxState::Checked : CheckboxState::Unchecked, Some(ClickAction { [checked, on_change = rstd::move(on_change)] {
                             on_change(!checked);
                         } }),
                         rstd::move(options),
                         source);
}

auto checkbox(bool checked, CheckboxOptions options, source_location source) -> Element {
    return tri_state_checkbox(checked ? CheckboxState::Checked : CheckboxState::Unchecked, rstd::move(options), source);
}

auto tri_state_checkbox(String label, CheckboxState state, ClickAction clicked, CheckboxOptions options,
                        source_location source) -> Element {
    return make_checkbox(label, state, Some(rstd::move(clicked)), rstd::move(options), source);
}

auto tri_state_checkbox(CheckboxState state, CheckboxOptions options, source_location source) -> Element {
    return make_checkbox(""_str, state, {}, rstd::move(options), source);
}

auto radio_button_colors(const Theme &theme) -> RadioButtonColors {
    const auto &colors = theme.colors;
    return {
        colors.get(radio_tokens::SelectedIconColor),
        colors.get(radio_tokens::UnselectedIconColor),
        opacity(colors.get(radio_tokens::DisabledSelectedIconColor), radio_tokens::DisabledSelectedIconOpacity),
        opacity(colors.get(radio_tokens::DisabledUnselectedIconColor), radio_tokens::DisabledUnselectedIconOpacity)
    };
}

auto radio_button(String label, bool selected, ClickAction clicked, RadioButtonOptions options, source_location source)
    -> Element {
    return make_radio(label, selected, Some(rstd::move(clicked)), rstd::move(options), source);
}

auto radio_button(bool selected, RadioButtonOptions options, source_location source) -> Element {
    return make_radio(""_str, selected, {}, rstd::move(options), source);
}

auto radio_group(Element content, Index count, bool horizontal) -> Element {
    return with_semantics(rstd::move(content),
                          { .collection = Some(SemanticsCollection { Some(horizontal ? Index(1) : count),
                                                                     Some(horizontal ? count : Index(1)),
                                                                     horizontal }) });
}
} // namespace vui::material3
