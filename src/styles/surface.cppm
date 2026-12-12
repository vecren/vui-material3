export module vui.material3:styles.surface;
export import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct BorderStroke {
    Color color;
    Scalar width { 1 };
    friend auto operator==(const BorderStroke &, const BorderStroke &) -> bool = default;
};

[[vui::compose]]
auto current_content_color() -> Color;
[[vui::compose]]
auto current_absolute_tonal_elevation() -> Scalar;
[[vui::compose]]
auto with_tonal_elevation_enabled(bool enabled, compose::Content content) -> Element;
}
