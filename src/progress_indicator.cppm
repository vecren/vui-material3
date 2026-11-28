export module vui.material3:progress_indicator;
import :theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct ProgressIndicatorOptions {
    // Empty progress selects the indeterminate indicator. Extent is the length or diameter.
    Option<Scalar> progress, extent, thickness, gap, stop_size, amplitude, wavelength;
    Option<Color> color, track_color;
    bool animate{true}, right_to_left{};
    ref<str> label{"Progress"_str};
};

auto linear_progress_indicator(ProgressIndicatorOptions options = {},
                               source_location source = source_location::current()) -> ComposeResult<Element>;
auto circular_progress_indicator(ProgressIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
auto linear_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                    source_location source = source_location::current()) -> ComposeResult<Element>;
auto circular_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                      source_location source = source_location::current()) -> ComposeResult<Element>;
}
