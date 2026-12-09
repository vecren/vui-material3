export module vui.material3:components.navigation.window_title_bar;
import :icons.vector_icons;
import vui.compose;
import vui.compose.window_caption;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;

export namespace vui::material3 {
inline constexpr Scalar window_title_bar_height = 36;
inline constexpr Scalar window_corner_radius = tokens::ShapeTokens::CornerLarge.radii.top_left;

struct [[pmacro::derive("rstd::Clone")]] WindowTitleBarAction {
    String label;
    VectorIcon icon;
    compose::Action<void()> activate;
};

struct WindowTitleBarIconButtonOptions {
    Size container { 32, 24 };
    Scalar icon_size { 18 }, radius { 12 };
    bool enabled { true };
};

[[vui::compose]]
auto window_title_bar_icon_button(WindowTitleBarAction action, WindowTitleBarIconButtonOptions options = {},
                                  source_location source = source_location::current()) -> compose::Element;

[[vui::compose]]
auto window_title_bar(String title, Scalar width, const compose::WindowCaptionControls &controls,
                      Vec<WindowTitleBarAction> actions, source_location source = source_location::current())
    -> compose::Element;

[[vui::compose]]
auto window_title_bar(String title, Scalar width, const compose::WindowCaptionControls &controls,
                      source_location source = source_location::current()) -> compose::Element;
} // namespace vui::material3
