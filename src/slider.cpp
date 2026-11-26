module vui.material3;
import :slider;
import :theme;
import vui.material3.tokens.slider;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::move;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
struct TrackPaint {
    using State = TrackPaint;
    NodeRef slider;
    SliderStyle style;
    vui::SliderOptions input;
    UiDocument *document{};

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.style != style || state.input.axis != input.axis || state.input.reversed != input.reversed)
            context.document().invalidate_paint(context.target()).unwrap();
        state.style = style;
        state.slider = slider;
        state.input = input;
    }
    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        state.document = &context.document();
        return {};
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto drawn = context.draw_content();
        if (drawn.is_err()) return drawn;
        auto id = slider.id();
        const auto status = document && id.is_ok()
            ? Slider::status(*document, id.unwrap()).unwrap_or(SliderStatus{}) : SliderStatus{};
        auto &paint = context.paint();
        const auto size = paint.size();
        const Rect track{0, 0, size.width, size.height};
        auto &canvas = paint.canvas();
        canvas.fill(style.inactive_shape.resolve(track), style.inactive);
        if (status.ratio <= 0) return Ok(empty{});
        auto active = track;
        if (input.axis == SliderAxis::Horizontal) {
            active.width *= status.ratio;
            if (input.reversed) active.x = track.width - active.width;
        } else {
            active.height *= status.ratio;
            if (input.reversed) active.y = track.height - active.height;
        }
        canvas.fill(style.active_shape.resolve(active), style.active);
        return Ok(empty{});
    }
};

struct ThumbPaint {
    using State = ThumbPaint;
    ShapeSpec shape;
    Color color;

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.shape != shape || state.color != color) {
            state = *this;
            context.document().invalidate_paint(context.target()).unwrap();
        }
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto size = paint.size();
        paint.canvas().fill(shape.resolve({0, 0, size.width, size.height}), color);
        return context.draw_content();
    }
};

struct SliderFocus {
    using State = SliderFocus;
    Color color;
    UiSession *session{};

    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.color != color) context.document().invalidate_paint(context.target()).unwrap();
        state.color = color;
    }
    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        state.session = &context.session();
        return {};
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto drawn = context.draw_content();
        if (drawn.is_err()) return drawn;
        auto &paint = context.paint();
        if (session && session->input().focused() == Some(paint.id())) {
            const auto size = paint.size();
            paint.canvas().border(Shape::capsule({0, 0, size.width, size.height}), 1, color);
        }
        return Ok(empty{});
    }
};
}

auto slider_style(const Theme &theme) -> SliderStyle {
    const auto &colors = theme.colors;
    using namespace tokens::SliderTokens;
    return {.active = colors.get(ActiveTrackColor), .inactive = colors.get(InactiveTrackColor),
            .thumb = colors.get(HandleColor), .focus = colors.outline,
            .active_shape = theme.shapes.get(ActiveTrackShape), .inactive_shape = theme.shapes.get(InactiveTrackShape),
            .thumb_shape = theme.shapes.get(HandleShape)};
}

auto slider(ref<str> label, Scalar value, ValueAction changed, SliderOptions options, source_location source)
    -> ComposeResult<Element> {
    auto theme = current_theme();
    if (theme.is_err()) return Err(theme.unwrap_err());
    auto style = options.style.unwrap_or(slider_style(theme.unwrap()));
    auto reference = options.reference.unwrap_or(NodeRef{});
    const auto vertical = options.input.axis == SliderAxis::Vertical;
    auto track = options.slots.track ? options.slots.track.unwrap() : native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}.width(vertical ? style.thickness : style.length)
            .height(vertical ? style.length : style.thickness).build())
        .behavior(compose::Key{"material3-slider-track"_str}, TrackPaint{reference, style, options.input});
    auto thumb = options.slots.thumb ? options.slots.thumb.unwrap() : native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}.width(style.thumb_size).height(style.thumb_size).build())
        .behavior(compose::Key{"material3-slider-thumb"_str}, ThumbPaint{style.thumb_shape, style.thumb});
    return Ok(compose::slider(move(track), move(thumb), value, move(changed), options.input, label, source)
        .style(NodeStyleBuilder{}.min_height(vertical ? 0 : 48).min_width(vertical ? 48 : 0).build())
        .behavior(compose::Key{"material3-slider-focus"_str}, SliderFocus{style.focus})
        .reference(move(reference)));
}
}
