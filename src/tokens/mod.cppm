export module vui.material3.tokens;
export import vui.material3.tokens.roles;
export import vui;

using namespace rstd::prelude;

export namespace vui::material3 {
struct ShapeSpec {
    ShapeKind kind{ShapeKind::RoundedRectangle};
    CornerRadii radii;
    bool full_round{true};
    bool directional{};
    unsigned corners{15};

    static constexpr auto rounded(CornerRadii radii, bool directional = false) -> ShapeSpec {
        return {ShapeKind::RoundedRectangle, radii, false, directional};
    }
    static constexpr auto rounded(Scalar radius) -> ShapeSpec {
        return rounded({radius, radius, radius, radius});
    }
    auto resolve(Rect bounds, bool right_to_left = false) const -> Shape;
    auto with_corners(unsigned mask) const -> ShapeSpec;
    friend auto operator==(const ShapeSpec &, const ShapeSpec &) -> bool = default;
};

struct Shapes {
    ShapeSpec extra_small, small, medium, large, large_increased;
    ShapeSpec extra_large, extra_large_increased, extra_extra_large, full, none;

    Shapes();
    auto get(ShapeRole role) const -> ShapeSpec;
    friend auto operator==(const Shapes &, const Shapes &) -> bool = default;
};

class FontFamilyName {
    rstd::rc::Rc<String> name_;

  public:
    FontFamilyName() = default;
    explicit FontFamilyName(ref<str> name);
    auto name() const -> ref<str>;
    friend auto operator==(const FontFamilyName &left, const FontFamilyName &right) -> bool {
        return left.name() == right.name();
    }
};

struct TypographyStyle {
    Scalar size{14}, line_height{20}, tracking{.1};
    unsigned weight{500};
    FontFamilyName family;

    auto format() const -> TextFormat;
    friend auto operator==(const TypographyStyle &, const TypographyStyle &) -> bool = default;
};

class Typography {
    TypographyStyle styles_[unsigned(TypographyRole::Count)];
  public:
    Typography();
    auto get(TypographyRole role) const -> TypographyStyle;
    void set(TypographyRole role, TypographyStyle style);
    friend auto operator==(const Typography &, const Typography &) -> bool = default;
};

struct CubicBezier {
    Scalar x1, y1, x2, y2;
    auto sample(Scalar progress) const -> Scalar;
    friend auto operator==(const CubicBezier &, const CubicBezier &) -> bool = default;
};

struct SpringSpec {
    Scalar stiffness, damping_ratio;
    auto make(ScalarMotion initial, Scalar target) const -> Spring;
    friend auto operator==(const SpringSpec &, const SpringSpec &) -> bool = default;
};

struct MotionScheme {
    SpringSpec default_effects, default_spatial, fast_effects, fast_spatial, slow_effects, slow_spatial;

    auto get(MotionRole role) const -> SpringSpec;
    static auto standard() -> MotionScheme;
    static auto expressive() -> MotionScheme;
    friend auto operator==(const MotionScheme &, const MotionScheme &) -> bool = default;
};
} // namespace vui::material3
