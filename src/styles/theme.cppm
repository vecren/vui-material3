export module vui.material3:styles.theme;
export import vui.material3.color;
export import vui.material3.tokens;
export import vui.compose;

using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct Theme {
    static constexpr Scalar default_minimum_interactive_size = 48;

    ColorScheme colors;
    Scalar button_radius { 24 };
    Shapes shapes;
    Typography typography;
    MotionScheme motion { MotionScheme::standard() };
    Scalar minimum_interactive_size { default_minimum_interactive_size };

    friend auto operator==(const Theme &, const Theme &) -> bool = default;
};

auto light_theme() -> Theme;
auto dark_theme() -> Theme;
auto expressive_theme() -> Theme;
[[vui::compose]]
auto current_theme() -> Theme;

struct ThemeArgs {
    Theme theme;
    compose::Content content;
    auto operator==(const ThemeArgs &) const -> bool = default;
};

[[vui::compose]]
auto with_theme(ThemeArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ThemeArgs> = true;

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::current_theme>;
