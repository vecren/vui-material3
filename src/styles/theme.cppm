export module vui.material3:styles.theme;
export import vui.material3.color;
export import vui.material3.tokens;
export import vui.compose;

using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct Theme {
    ColorScheme colors;
    Scalar button_radius { 24 };
    Shapes shapes;
    Typography typography;
    MotionScheme motion { MotionScheme::standard() };

    friend auto operator==(const Theme &, const Theme &) -> bool = default;
};

auto light_theme() -> Theme;
auto dark_theme() -> Theme;
auto expressive_theme() -> Theme;
auto current_theme() -> ComposeResult<Theme>;
[[vui::compose]]
auto with_theme(Theme theme, compose::Content content) -> Element;
}
