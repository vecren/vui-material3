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

struct [[pmacro::derive("rstd::Clone")]] WindowTitleBarIconButtonArgs {
    WindowTitleBarAction action;
    WindowTitleBarIconButtonOptions options;
};

[[vui::compose]]
auto window_title_bar_icon_button(WindowTitleBarIconButtonArgs args) -> compose::Element;

struct [[pmacro::derive("rstd::Clone")]] WindowTitleBarArgs {
    String title;
    Scalar width {};
    compose::WindowCaptionControls controls;
    Vec<WindowTitleBarAction> actions;
    compose::OptionalContentFor<Scalar> center;
    Scalar height { window_title_bar_height };
    Scalar center_min_width {};
};

[[vui::compose]]
auto window_title_bar(WindowTitleBarArgs args) -> compose::Element;

} // namespace vui::material3
