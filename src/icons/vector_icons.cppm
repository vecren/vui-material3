export module vui.material3:icons.vector_icons;
import vui.compose;

using namespace rstd::prelude;

export namespace vui::material3 {
struct IconPathSegment {
    Scalar start;
    slice<PathCommand> from;
    slice<PathCommand> to;
};

// The path commands use a 24 by 24 viewport. Generated segments have static storage.
struct VectorIcon {
    slice<IconPathSegment> segments;

    auto path(Scalar fill = 0) const -> Result<Path, UiError>;
};

[[vui::compose]]
auto symbol(VectorIcon icon, Scalar size) -> Result<compose::Element, UiError>;
auto symbol(VectorIcon icon, Scalar size, Color color, Scalar fill = 0) -> Result<compose::Element, UiError>;
auto draw_symbol(Canvas &canvas, VectorIcon icon, Point origin, Scalar size, Color color, Scalar fill = 0)
    -> Result<empty, UiError>;
} // namespace vui::material3
