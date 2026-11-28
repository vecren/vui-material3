export module vui.material3:loading_indicator;
import :theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct LoadingIndicatorOptions {
    Option<Scalar> progress, size;
    Option<Color> color, container_color;
    Option<ShapeSpec> container_shape;
    slice<RoundedPolygon> polygons;
    bool animate{true};
    ref<str> label{"Loading"_str};
};

auto loading_indicator(LoadingIndicatorOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto contained_loading_indicator(LoadingIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
}
