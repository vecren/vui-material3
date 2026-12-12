module;
#include <rstd/macro.hpp>

module vui.material3;
import :icons.vector_icons;
import :styles.surface;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
auto make_path(slice<PathCommand> commands) -> Result<Path, UiError> {
    auto path = rstd_try(Path::create(commands), Err(_e == PathError::Limit ? UiError::Limit : UiError::InvalidValue));
    return Ok(rstd::move(path));
}

auto interpolate(Point from, Point to, Scalar progress) -> Point {
    return { from.x + (to.x - from.x) * progress, from.y + (to.y - from.y) * progress };
}

void paint_icon(Canvas &canvas, const Path &path, Point origin, Scalar extent, Color color) {
    const auto scale = extent / 24;
    canvas.save();
    canvas.transform({ scale, 0, 0, scale, origin.x, origin.y });
    canvas.fill_path(Path(path), color);
    canvas.restore();
}

struct IconPaint {
    using Node = IconPaint;
    Path path;
    Color color;

    auto eq(const IconPaint &other) const noexcept -> bool { return color == other.color && path.commands() == other.path.commands(); }
    auto ne(const IconPaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto extent = min(size.width, size.height);
        if (extent > 0)
            paint_icon(paint.canvas(), path, { (size.width - extent) / 2, (size.height - extent) / 2 }, extent, color);
        return Ok(empty {});
    }
};
} // namespace

auto VectorIcon::path(Scalar fill) const -> Result<Path, UiError> {
    if (!finite(fill) || segments.is_empty() || segments[usize()].start != 0)
        return Err(UiError::InvalidValue);
    fill = min(Scalar(1), max(Scalar(0), fill));
    usize selected {};
    for (usize i(1); i < segments.len(); ++i) {
        const auto start = segments[i].start;
        if (!finite(start) || start <= segments[i - usize(1)].start || start > 1)
            return Err(UiError::InvalidValue);
        if (start <= fill)
            selected = i;
    }
    const auto &segment = segments[selected];
    if (segment.to.is_empty() || segment.start == fill)
        return make_path(segment.from);
    if (segment.from.len() != segment.to.len())
        return Err(UiError::InvalidValue);
    if (segment.from.len() > usize(Path::max_commands))
        return Err(UiError::Limit);
    const auto next = selected + usize(1);
    const auto end = next < segments.len() ? segments[next].start : Scalar(1);
    const auto progress = (fill - segment.start) / (end - segment.start);
    Vec<PathCommand> commands;
    commands.reserve(segment.from.len());
    for (usize i {}; i < segment.from.len(); ++i) {
        const auto &from = segment.from[i], &to = segment.to[i];
        if (from.verb != to.verb)
            return Err(UiError::InvalidValue);
        commands.push(PathCommand { from.verb, interpolate(from.end, to.end, progress), interpolate(from.control1, to.control1, progress), interpolate(from.control2, to.control2, progress) });
    }
    return make_path(commands.as_slice());
}

auto symbol(VectorIcon icon, Scalar size) -> Result<compose::Element, UiError> {
    return symbol(icon, size, current_content_color());
}

auto symbol(VectorIcon icon, Scalar size, Color color, Scalar fill) -> Result<Element, UiError> {
    if (!finite(size) || size <= 0 || !color.valid())
        return Err(UiError::InvalidValue);
    auto path = rstd_try(icon.path(fill));
    return Ok(native(LayoutKind::Leaf)
                  .style(NodeStyleBuilder {}
                             .width(size)
                             .height(size)
                             .horizontal(Alignment::Center)
                             .vertical(Alignment::Center)
                             .hit_test_visible(false)
                             .build())
                  .behavior(IconPaint { rstd::move(path), color }));
}

auto draw_symbol(Canvas &canvas, VectorIcon icon, Point origin, Scalar size, Color color, Scalar fill)
    -> Result<empty, UiError> {
    if (!finite(size) || size <= 0 || !finite(origin.x) || !finite(origin.y) || !color.valid())
        return Err(UiError::InvalidValue);
    auto path = rstd_try(icon.path(fill));
    paint_icon(canvas, path, origin, size, color);
    return Ok(empty {});
}
} // namespace vui::material3
