export module vui.material3:components.indicators.progress_indicator;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] ProgressIndicatorOptions {
    // Empty progress selects the indeterminate indicator. Extent is the length or diameter.
    Option<Scalar> progress, extent, thickness, gap, stop_size, amplitude, wavelength;
    Option<Color> color, track_color;
    bool animate{true}, right_to_left{};
    String label{"Progress"_Str};
};

[[vui::compose]]
auto linear_progress_indicator(ProgressIndicatorOptions options = {},
                               source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto circular_progress_indicator(ProgressIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto linear_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                    source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto circular_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                      source_location source = source_location::current()) -> ComposeResult<Element>;
}
