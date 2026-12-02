export module vui.material3:components.navigation.window_title_bar;
import vui.compose;
import vui.compose.window_caption;

using namespace rstd::prelude;

export namespace vui::material3 {
inline constexpr Scalar window_title_bar_height = 36;

[[vui::compose]]
auto window_title_bar(String title, Scalar width, const compose::WindowCaptionControls &controls,
                      source_location source = source_location::current()) -> compose::Element;
} // namespace vui::material3
