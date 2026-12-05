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
        return Ok(empty {});
    const auto r = shape.radii;
    const auto t = min(thickness, min(b.width, b.height) / 2);
    const auto left = max(b.x + max(t, r.top_left), notch_left);
    const auto right = min(b.x + b.width - max(t, r.top_right), notch_right);
    if (right <= left || shape.kind == ShapeKind::Ellipse) {
        canvas.border(shape, t, border);
        return Ok(empty {});
    }

    // Keep the clipping edges away from the outer outline's antialiasing ramp.
    const auto pad = max(Scalar(1), t);
    const auto x0 = b.x - pad, x1 = b.x + b.width + pad;
    const auto y0 = b.y - pad, y1 = b.y + b.height + pad;
    const auto gap_end = b.y + min(t + pad, b.height / 2);
    const PathCommand clip[] {
        { PathVerb::Move, { x0, y0 } },
        { PathVerb::Line, { left, y0 } },
        { PathVerb::Line, { left, gap_end } },
        { PathVerb::Line, { right, gap_end } },
        { PathVerb::Line, { right, y0 } },
        { PathVerb::Line, { x1, y0 } },
        { PathVerb::Line, { x1, y1 } },
        { PathVerb::Line, { x0, y1 } },
        { PathVerb::Close },
    };
    auto path = Path::create(slice<PathCommand>::from_array(clip));
    if (!path)
        return Err(UiError::InvalidValue);
    canvas.save();
    canvas.clip_path(path.unwrap());
    canvas.border(shape, t, border);
    canvas.restore();
    return Ok(empty {});
}
} // namespace vui::material3
