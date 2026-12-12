module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.basics.surface_frame;
import :styles.surface;

using namespace rstd::prelude;
using namespace vui::compose;

namespace vui::material3 {
namespace {
struct SurfacePaint {
    using Node = SurfacePaint;
    ShapeSpec shape;
    Color color;
    Scalar elevation;
    Option<BorderStroke> border;
    bool right_to_left;

    auto operator==(const SurfacePaint &) const -> bool = default;
    auto eq(const SurfacePaint &other) const noexcept -> bool { return *this == other; }
    auto ne(const SurfacePaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node = *this;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({ 0, 0, size.width, size.height }, right_to_left);
        auto &canvas = paint.canvas();
        if (elevation > 0)
            canvas.shadow(outline, { .color = { 0, 0, 0, .24f }, .offset = { 0, elevation }, .sigma = .75 * elevation });
        canvas.fill(outline, color);
        rstd_try(context.draw_content());
        if (border && border->width > 0)
            canvas.border(outline, border->width, border->color);
        return Ok(empty {});
    }
};

struct SurfaceBox {
    Option<ShapeSpec> clip;
    bool right_to_left {};

    auto operator==(const SurfaceBox &) const -> bool = default;
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        // Only the clipped box blocks input. The outer box paints the unbounded shadow.
        style.hit_self = clip.is_some();
        return Ok(context.layout_adapter(previous, style, *this));
    }
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        Size size { limits.min_width, limits.min_height };
        for (usize i {}; i < context.child_count(); ++i) {
            const auto child = rstd_try(context.measure_child(i, limits));
            size.width = rstd::cmp::max(size.width, child.width);
            size.height = rstd::cmp::max(size.height, child.height);
        }
        return Ok(size);
    }
    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const Rect bounds { 0, 0, size.width, size.height };
        if (clip)
            rstd_try(context.set_clip({ true, clip->resolve(bounds, right_to_left) }));
        for (usize i {}; i < context.child_count(); ++i)
            rstd_try(context.arrange_child(i, bounds));
        return Ok(empty {});
    }
};
}

auto surface_paint(ShapeSpec shape, Color color, Scalar shadow_elevation, Option<BorderStroke> border,
                   bool right_to_left) -> BehaviorDeclaration {
    return BehaviorDeclaration(SurfacePaint { shape, color, shadow_elevation, border, right_to_left });
}

auto surface_frame(Element content, ShapeSpec shape, Color color, Scalar shadow_elevation,
                   Option<BorderStroke> border, bool right_to_left, source_location source) -> Element {
    auto clipped = element(SurfaceBox { Some(shape), right_to_left }, elements({ rstd::move(content) }), source)
                       .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
    return element(SurfaceBox {}, elements({ rstd::move(clipped) }), source)
        .behavior(surface_paint(shape, color, shadow_elevation, border, right_to_left));
}
}
