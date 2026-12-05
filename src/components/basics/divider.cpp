module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.basics.divider;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
struct DividerLayout {
    Scalar thickness;
    bool vertical;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto minimum_axis = vertical ? limits.min_height : limits.min_width;
        auto maximum_axis = vertical ? limits.max_height : limits.max_width;
        const auto length = context.measuring_intrinsics() ? minimum_axis : maximum_axis.unwrap_or(minimum_axis);
        const auto minimum_cross = vertical ? limits.min_width : limits.min_height;
        auto maximum_cross = vertical ? limits.max_width : limits.max_height;
        auto cross = max(minimum_cross, thickness);
        cross = min(cross, maximum_cross.unwrap_or(cross));
        return Ok(vertical ? Size { cross, length } : Size { length, cross });
    }

    auto arrange(LayoutArrangeContext &, Size) -> Result<empty, UiError> { return Ok(empty {}); }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct DividerSurface {
    using State = DividerSurface;
    Color color;
    Scalar start, end;
    bool vertical;

    friend auto operator==(const DividerSurface &, const DividerSurface &) -> bool = default;

    auto create() const -> State { return *this; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state != *this) {
            rstd_try(context.document().invalidate_paint(context.target()),
                     Err(ComposeError(ComposeStage::Effect, Some(_e))));
            state = *this;
        }
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto length = (vertical ? size.height : size.width) - start - end;
        if (length > 0 && size.width > 0 && size.height > 0) {
            const auto bounds = vertical ? Rect { 0, start, size.width, length } : Rect { start, 0, length, size.height };
            paint.canvas().fill(Shape::rectangle(bounds), color);
        }
        return Ok(empty {});
    }
};

auto divider(DividerOptions options, bool vertical, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto color = options.color.unwrap_or(theme.colors.get(tokens::DividerTokens::Color));
    require(color.valid() && finite(options.thickness) && options.thickness >= 0 && finite(options.start_inset) &&
                options.start_inset >= 0 && finite(options.end_inset) && options.end_inset >= 0,
            "invalid divider style"_str,
            source);
    const auto mirror = !vertical && options.right_to_left;
    auto style = NodeStyleBuilder {}.hit_test_visible(false);
    if (vertical)
        style.vertical(Alignment::Stretch);
    else
        style.horizontal(Alignment::Stretch);
    return element(DividerLayout { options.thickness, vertical }, {}, source)
        .style(style.build())
        .behavior(compose::Key { "divider"_str },
                  DividerSurface { color, mirror ? options.end_inset : options.start_inset, mirror ? options.start_inset : options.end_inset, vertical });
}
}

auto horizontal_divider(DividerOptions options, source_location source) -> Element {
    return divider(options, false, source);
}

auto vertical_divider(DividerOptions options, source_location source) -> Element {
    return divider(options, true, source);
}
}
