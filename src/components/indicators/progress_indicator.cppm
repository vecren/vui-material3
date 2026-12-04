export module vui.material3:components.indicators.progress_indicator;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct ProgressBuffer {
    Scalar begin{}, end{};
    Color color;

    friend auto operator==(const ProgressBuffer &, const ProgressBuffer &) -> bool = default;
};

struct ProgressValue {
    struct Buffer {
        Scalar begin{}, end{};
        friend auto operator==(const Buffer &, const Buffer &) -> bool = default;
    };
    Scalar progress{};
    Option<Buffer> buffer;
    friend auto operator==(const ProgressValue &, const ProgressValue &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] ProgressIndicatorOptions {
    // Empty progress selects the indeterminate indicator. Extent is the length or diameter.
    Option<Scalar> progress, extent, thickness, gap, stop_size, amplitude, wavelength;
    Option<Color> color, track_color;
    bool animate{true}, right_to_left{};
    // An empty label uses the control's default accessible name.
    String label;
    // Tints the remaining track in normalized coordinates on determinate linear indicators.
    Option<ProgressBuffer> buffer;
    // A live source is determinate and updates the mounted indicator without recomposition.
    state::Value<ProgressValue> live_value;
};

[[vui::compose]]
auto linear_progress_indicator(ProgressIndicatorOptions options = {},
                               source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto circular_progress_indicator(ProgressIndicatorOptions options = {},
                                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto linear_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                    source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto circular_wavy_progress_indicator(ProgressIndicatorOptions options = {},
                                      source_location source = source_location::current()) -> Element;
}
