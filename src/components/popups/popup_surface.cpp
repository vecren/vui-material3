module vui.material3;
import :components.popups.popup_surface;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
struct PopupSurface {
    using Node = PopupSurface;
    ShapeSpec shape;
    Color color;
    Scalar elevation;
    Option<ButtonBorder> border;
    bool right_to_left;

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        node = *this;
        return Ok(ModifierChange::Draw);
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({ 0, 0, size.width, size.height }, right_to_left);
        auto &canvas = paint.canvas();
        if (elevation > 0)
            canvas.shadow(outline, { .color = { 0, 0, 0, .24f }, .offset = { 0, elevation }, .sigma = .75 * elevation });
        canvas.fill(outline, color);
        if (border && border->width > 0)
            canvas.border(outline, border->width, border->color);
        return context.draw_content();
    }
};
}

auto popup_surface(Element content, ShapeSpec shape, Color color, Scalar shadow_elevation, Option<ButtonBorder> border,
                   bool right_to_left) -> Element {
    return compose::Stack { rstd::move(content) }.behavior(
        compose::Key { "popup-surface"_str },
        PopupSurface { shape, color, shadow_elevation, border, right_to_left });
}
}
