module vui.material3:components.inputs.outlined_field;
import :styles.theme;

using namespace rstd::prelude;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
inline constexpr Scalar field_notch_padding = 4;

auto draw_field_outline(Canvas &canvas, Shape shape, Scalar thickness, Color border, Scalar notch_left,
                        Scalar notch_right) -> Result<empty, UiError> {
    const auto &b = shape.bounds;
    if (b.width <= 0 || b.height <= 0)
        return Ok(empty{});
    const auto r = shape.radii;
    const auto t = min(thickness, min(b.width, b.height) / 2);
    const auto left = max(b.x + max(t, r.top_left), notch_left);
    const auto right = min(b.x + b.width - max(t, r.top_right), notch_right);
    if (right <= left || shape.kind == ShapeKind::Ellipse) {
        canvas.border(shape, t, border);
        return Ok(empty{});
    }

    const auto x0 = b.x, x1 = b.x + b.width, y0 = b.y, y1 = b.y + b.height;
    const auto inset_radius = [t](Scalar radius) { return max(Scalar(0), radius - t); };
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
        {PathVerb::Line, {x0 + t + inset_radius(r.top_left), y0 + t}},
        {PathVerb::Quadratic, {x0 + t, y0 + t + inset_radius(r.top_left)}, {x0 + t, y0 + t}},
        {PathVerb::Line, {x0 + t, y1 - t - inset_radius(r.bottom_left)}},
        {PathVerb::Quadratic, {x0 + t + inset_radius(r.bottom_left), y1 - t}, {x0 + t, y1 - t}},
        {PathVerb::Line, {x1 - t - inset_radius(r.bottom_right), y1 - t}},
        {PathVerb::Quadratic, {x1 - t, y1 - t - inset_radius(r.bottom_right)}, {x1 - t, y1 - t}},
        {PathVerb::Line, {x1 - t, y0 + t + inset_radius(r.top_right)}},
        {PathVerb::Quadratic, {x1 - t - inset_radius(r.top_right), y0 + t}, {x1 - t, y0 + t}},
        {PathVerb::Line, {right, y0 + t}},
        {PathVerb::Close},
    };
    const auto path = Path::create(slice<PathCommand>::from_array(outline));
    if (!path)
        return Err(UiError::InvalidValue);
    canvas.fill_path(*path, border);
    return Ok(empty{});
}
} // namespace vui::material3
