module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.scroll_field_presentation;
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
constexpr float disabled_alpha = .38f;

auto unit(Scalar amount) -> Scalar { return min(Scalar(1), max(Scalar(0), amount)); }

auto opacity(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

auto mix(Scalar from, Scalar to, Scalar amount) -> Scalar { return from + (to - from) * amount; }

auto mix_color(Color from, Color to, Scalar amount) -> Color {
    const auto alpha = float(mix(from.a, to.a, amount));
    return { min(alpha, float(mix(from.r, to.r, amount))), min(alpha, float(mix(from.g, to.g, amount))), min(alpha, float(mix(from.b, to.b, amount))), alpha };
}

auto item_format(const TypographyStyle &style) -> TextFormat {
    auto format = style.format();
    format.wrap = TextWrap::None;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    return format;
}

auto item_color(const ScrollFieldColors &colors, bool selected, bool enabled) -> Color {
    if (enabled)
        return selected ? colors.selected_content : colors.content;
    return selected ? colors.disabled_selected_content : colors.disabled_content;
}

struct ScrollFieldLayout {
    long long first_page;
    Rc<Scalar> position;
    Scalar width, height, item_height;
    ShapeSpec shape;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto wanted_width = max(width, limits.min_width);
        const auto wanted_height = max(height, limits.min_height);
        const auto bounded_width = min(wanted_width, limits.max_width.unwrap_or(wanted_width));
        const auto bounded_height = min(wanted_height, limits.max_height.unwrap_or(wanted_height));
        for (usize item; item < context.child_count(); ++item)
            rstd_try(context.measure_child(item, { Some(Scalar(bounded_width)), {} }));
        return Ok(Size { bounded_width, bounded_height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto origin = size.height / 2 + (Scalar(first_page) - *position) * item_height;
        for (usize item; item < context.child_count(); ++item) {
            const auto desired = rstd_try(context.desired_child(item));
            const auto center = origin + Scalar(item.to_primitive()) * item_height;
            const auto item_width = min(size.width, desired.width);
            rstd_try(context.arrange_child(
                item,
                { (size.width - item_width) / 2, center - desired.height / 2, item_width, desired.height }));
        }
        return context.set_clip({ true, shape.resolve({ 0, 0, size.width, size.height }) });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct ScrollFieldSurfaceStyle {
    ShapeSpec shape;
    Color container, focus;
    bool enabled;

    auto operator==(const ScrollFieldSurfaceStyle &) const -> bool = default;
};

struct ScrollFieldTextStyle {
    TypographyStyle regular, emphasized;
    Color color;
    SpringSpec motion;
    bool selected;

    auto operator==(const ScrollFieldTextStyle &) const -> bool = default;

    auto format(Scalar amount) const -> TypographyStyle {
        auto style = amount < .5 ? regular : emphasized;
        style.size = mix(regular.size, emphasized.size, amount);
        style.line_height = mix(regular.line_height, emphasized.line_height, amount);
        style.tracking = mix(regular.tracking, emphasized.tracking, amount);
        return style;
    }
};
}

struct ScrollFieldSurfaceState {
    ScrollFieldSurfaceStyle style;
    bool focused {};

    void handle(EventContext &context, const RoutedEvent &event) {
        if (event.target != event.current)
            return;
        if (event.input.type == EventType::FocusGained || event.input.type == EventType::FocusLost) {
            focused = event.input.type == EventType::FocusGained;
            (void)context.document().invalidate_paint(event.current);
        }
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = style.shape.resolve({ 0, 0, size.width, size.height });
        auto color = style.container;
        if (style.enabled && focused) {
            const auto focus = opacity(style.focus, tokens::StateLayerTokens::FocusOpacity);
            const auto keep = 1 - focus.a;
            color = { focus.r + color.r * keep, focus.g + color.g * keep, focus.b + color.b * keep, focus.a + color.a * keep };
        }
        if (color.a > 0)
            paint.canvas().fill(outline, color);
        return context.draw_content();
    }
};

struct ScrollFieldTextState {
    auto attach(BehaviorContext &context, Weak<ScrollFieldTextState> receiver) -> ComposeResult<EffectLease>;

    ScrollFieldTextStyle style;
    SpringTransition selection, color_fraction { 1 };
    Color color_from;
    UiSession *session {};
    UiId node;
    MotionId driver;
    Serial time {};

    explicit ScrollFieldTextState(ScrollFieldTextStyle style)
        : style(style), selection(style.selected ? 1 : 0), color_from(style.color) {}

    auto color() const -> Color { return mix_color(color_from, style.color, unit(color_fraction.sample(time).value)); }

    auto publish() -> Result<empty, UiError> {
        const auto type = style.format(unit(selection.sample(time).value));
        auto &document = session->document();
        rstd_try(document.set_text_format(node, item_format(type)));
        return document.set_text_color(node, color());
    }

    auto update(const ScrollFieldTextStyle &next) -> ComposeResult<empty> {
        if (style == next)
            return Ok(empty {});
        if (!session) {
            *this = ScrollFieldTextState(next);
            return Ok(empty {});
        }
        time = max(time, session->document().animation_sample_time().unwrap_or(time));
        if (style.color != next.color) {
            color_from = color();
            color_fraction.snap(0, time);
            color_fraction.retarget(1, time, next.motion);
        }
        selection.retarget(next.selected ? 1 : 0, time, next.motion);
        style = next;
        rstd_try(publish(), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        rstd_try(session->motion().request(driver), Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
        return Ok(empty {});
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        time = max(time, context.now_ns());
        rstd_try(publish(), Err(MotionError::Unavailable));
        if (!selection.running(time) && !color_fraction.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(time + min(interval, ~Serial {} - time)));
        return Ok(MotionStatus::Running);
    }
};
}

namespace rstd {
using vui::material3::ScrollFieldSurfaceState;
using vui::material3::ScrollFieldTextState;

template <>
struct Impl<vui::Behavior, ScrollFieldSurfaceState> : ImplBase<ScrollFieldSurfaceState> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <>
struct Impl<vui::DrawModifier, ScrollFieldSurfaceState> : ImplBase<ScrollFieldSurfaceState> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
template <>
struct Impl<vui::MotionDriver, ScrollFieldTextState> : ImplBase<ScrollFieldTextState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {

auto ScrollFieldTextState::attach(BehaviorContext &context, Weak<ScrollFieldTextState> receiver) -> ComposeResult<EffectLease> {
    auto registered = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                               Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    session = &context.session();
    node = context.target();
    driver = registered.id;
    return Ok(EffectLease([binding = rstd::move(registered.binding)]() mutable {
        binding.disconnect();
    }));
}

namespace {
struct ScrollFieldSurface {
    using Node = ScrollFieldSurfaceState;
    ScrollFieldSurfaceStyle style;

    auto create() const -> ComposeResult<Node> { return Ok(Node { style }); }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        if (state.style != style) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state.style = style;
        }
        return Ok(ModifierChange::Draw);
    }
};

struct AnimateScrollFieldText {
    using Node = ScrollFieldTextState;
    ScrollFieldTextStyle style;

    auto create() const -> ComposeResult<Node> { return Ok(Node(style)); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        rstd_try(state.update(style));
        return Ok(ModifierChange::None);
    }

};
}

auto scroll_field_colors(const Theme &theme) -> ScrollFieldColors {
    const auto &colors = theme.colors;
    return { colors.surface_container_lowest,
             colors.outline,
             colors.on_surface,
             opacity(colors.surface_container_lowest, disabled_alpha),
             opacity(colors.on_surface, disabled_alpha),
             opacity(colors.on_surface, disabled_alpha) };
}

auto scroll_field_item_scope(Index index, bool selected, bool enabled, const Theme &theme,
                             const ScrollFieldColors &colors) -> ScrollFieldItemScope {
    const auto typography =
        theme.typography.get(selected ? TypographyRole::DisplayLargeEmphasized : TypographyRole::DisplayMedium);
    return { index, selected, enabled, item_color(colors, selected, enabled), item_format(typography) };
}

auto scroll_field_default_item(String label, const ScrollFieldItemScope &scope, const Theme &theme,
                               const ScrollFieldColors &colors, source_location source) -> Element {
    const ScrollFieldTextStyle style { theme.typography.get(TypographyRole::DisplayMedium),
                                       theme.typography.get(TypographyRole::DisplayLargeEmphasized),
                                       item_color(colors, scope.selected, scope.enabled),
                                       theme.motion.fast_spatial,
                                       scope.selected };
    return compose::text(label.as_str(), source)
        .color(scope.color)
        .format(scope.format.view())
        .behavior(compose::Key { "scroll-field-text"_str }, AnimateScrollFieldText { style });
}

auto scroll_field_presentation(Vec<Element> items, long long first_page, Rc<Scalar> position,
                               const ScrollFieldOptions &options, ScrollFieldColors colors, ShapeSpec shape,
                               Color focus_color, source_location source) -> Element {
    Vec<Element> children;
    auto page = Serial(first_page);
    for (auto &item : items) {
        auto child = compose::Stack { { rstd::move(item) }, source }
                         .style(NodeStyleBuilder {}.enabled(false).hit_self(false).hit_test_visible(false).build())
                         .key(compose::Key { page++ });
        children.push(with_semantics(rstd::move(child), { .exclude_subtree = true }));
    }
    const auto style = NodeStyleBuilder {}.enabled(options.enabled).focusable(options.enabled).hit_self(true).build();
    const auto color = options.enabled ? colors.container : colors.disabled_container;
    return element(ScrollFieldLayout { first_page, rstd::move(position), options.width, options.height, options.item_height, shape },
                   rstd::move(children),
                   source)
        .style(style)
        .behavior(compose::Key { "scroll-field-surface"_str },
                  ScrollFieldSurface { { shape, color, focus_color, options.enabled } });
}
}
