export module vui.material3:components.indicators.loading_indicator;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class LoadingIndicatorFit { Conservative,
                                 Radial };

struct [[pmacro::derive("rstd::Clone")]] LoadingIndicatorOptions {
    Option<Scalar> progress, size;
    Option<Color> color, container_color;
    Option<ShapeSpec> container_shape;
    Vec<RoundedPolygon> polygons;
    bool animate { true };
    Option<String> label;
    // Active shape size at the nominal container size; unset uses the Material token ratio.
    Option<Scalar> active_size;
    // Radial fits each input shape's sampled outline before morphing.
    LoadingIndicatorFit fit { LoadingIndicatorFit::Conservative };
};

[[vui::compose]]
auto loading_indicator(LoadingIndicatorOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto contained_loading_indicator(LoadingIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> Element;
}
