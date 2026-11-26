export module vui.material3:theme;
export import vui.compose;

using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct ColorScheme {
    Color surface, on_surface, primary, on_primary, outline, track;

    friend auto operator==(const ColorScheme &, const ColorScheme &) -> bool = default;
};

struct Theme {
    ColorScheme colors;
    Scalar button_radius{24};

    friend auto operator==(const Theme &, const Theme &) -> bool = default;
};

auto light_theme() -> Theme;
auto dark_theme() -> Theme;
auto current_theme() -> ComposeResult<Theme>;
auto with_theme(Theme theme, Element content) -> Element;
}
