module vui.material3;
import :components.pickers.color_picker_slider;
import :components.pickers.color_picker_surfaces;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;

namespace vui::material3::color_picker_detail {
namespace {
struct ChannelTrack {
    using Node = ChannelTrack;
    Color low, high;
    ColorPickerTrack kind;

    auto operator==(const ChannelTrack &) const -> bool = default;
    auto eq(const ChannelTrack &other) const noexcept -> bool { return *this == other; }
    auto ne(const ChannelTrack &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(*this); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        if (size.width <= 0 || size.height <= 0)
            return context.draw_content();
        const Rect bounds { 0, 0, size.width, size.height };
        const auto shape = Shape::rounded_rect(bounds, size.height / 2);
        const bool alpha = kind == ColorPickerTrack::Alpha;
        const GradientStop channel_stops[] { { 0, alpha ? high : low, alpha ? 0.f : 1.f }, { 1, high } };
        const GradientStop hue_stops[] {
            { 0, color_from_argb(0xffff0000_u32) },
            { 1.0 / 6, color_from_argb(0xffffff00_u32) },
            { 2.0 / 6, color_from_argb(0xff00ff00_u32) },
            { 3.0 / 6, color_from_argb(0xff00ffff_u32) },
            { 4.0 / 6, color_from_argb(0xff0000ff_u32) },
            { 5.0 / 6, color_from_argb(0xffff00ff_u32) },
            { 1, color_from_argb(0xffff0000_u32) },
        };
        const auto stops = kind == ColorPickerTrack::Hue ? slice<GradientStop>::from_array(hue_stops)
                                                         : slice<GradientStop>::from_array(channel_stops);
        auto gradient = Gradient::linear({ 0, 0 }, { size.width, 0 }, stops, GradientSpread::Pad, GradientInterpolation::Srgb);
        if (!gradient)
            return Err(gradient.unwrap_err());
        if (alpha) {
            canvas.save();
            canvas.clip(shape);
            draw_color_checker(canvas, bounds, 6);
            canvas.restore();
        }
        canvas.fill(shape, GradientPaint(rstd::move(gradient).unwrap()));
        return context.draw_content();
    }
};
}

auto picker_slider(String label, Scalar value, ValueAction changed, vui::SliderOptions input,
                   Scalar width, ColorPickerSliderColors colors, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    auto style = slider_style(theme);
    style.thickness = 16;
    style.thumb_size = 8;
    style.thumb_height = Some(Scalar(24));
    style.pressed_thumb_size = None();
    style.thumb = color_from_argb(colors.thumb);
    style.thumb_shape = ShapeSpec::rounded(4);
    style.thumb_outline = { 1, 1, 1, 1 };
    style.thumb_outline_width = 2;
    style.focus = theme.colors.primary;
    style.minimum_interactive_size = 24;
    style.length = max(Scalar(1), width - style.thumb_size);
    auto track = SliderTrackContent { [paint = ChannelTrack { color_from_argb(colors.low | 0xff000000_u32), color_from_argb(colors.high | 0xff000000_u32), colors.track }](const SliderTrackScope &scope) {
        return native(LayoutKind::Leaf).width(scope.style.length).height(scope.style.thickness).hit_test_visible(false).behavior(paint);
    } };
    return slider(rstd::move(label), value, rstd::move(changed), { .input = input, .style = Some(style), .slots = { .track = Some(rstd::move(track)) }, .label_visibility = SliderLabelVisibility::Never }, source);
}
}
