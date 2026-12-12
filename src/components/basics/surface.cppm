export module vui.material3:components.basics.surface;
export import :styles.surface;

using namespace rstd::prelude;

export namespace vui::material3 {
struct SurfaceOptions {
    Option<Color> color, content_color;
    ShapeSpec shape { ShapeSpec::rounded(0) };
    Scalar tonal_elevation {}, shadow_elevation {};
    Option<BorderStroke> border;
    bool right_to_left {};
    friend auto operator==(const SurfaceOptions &, const SurfaceOptions &) -> bool = default;
};

struct SurfaceArgs {
    SurfaceOptions options;
    compose::Content content;
    auto operator==(const SurfaceArgs &) const -> bool = default;
};

[[vui::compose]]
auto surface(SurfaceArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::SurfaceArgs> = true;
