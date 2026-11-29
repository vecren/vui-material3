export module vui.material3:components.indicators.loading_indicator;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] LoadingIndicatorOptions {
    Option<Scalar> progress, size;
    Option<Color> color, container_color;
    Option<ShapeSpec> container_shape;
    Vec<RoundedPolygon> polygons;
    bool animate{true};
    String label{"Loading"_Str};
};

[[vui::compose]]
auto loading_indicator(LoadingIndicatorOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
[[vui::compose]]
auto contained_loading_indicator(LoadingIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
}
