export module vui.material3.color:spaces;

import vui;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3 {
using Argb = u32;

constexpr auto argb_from_rgba(u8 red, u8 green, u8 blue, u8 alpha) -> Argb {
    return (alpha.into<u32>() << 24_u64) | (red.into<u32>() << 16_u64) | (green.into<u32>() << 8_u64) |
           blue.into<u32>();
}
constexpr auto argb_from_rgb(u8 red, u8 green, u8 blue) -> Argb { return argb_from_rgba(red, green, blue, 255_u8); }
constexpr auto alpha_from_argb(Argb argb) -> u8 { return (argb >> 24_u64).as_cast<u8>(); }
constexpr auto red_from_argb(Argb argb) -> u8 { return ((argb >> 16_u64) & 0xff_u32).as_cast<u8>(); }
constexpr auto green_from_argb(Argb argb) -> u8 { return ((argb >> 8_u64) & 0xff_u32).as_cast<u8>(); }
constexpr auto blue_from_argb(Argb argb) -> u8 { return (argb & 0xff_u32).as_cast<u8>(); }

auto argb_from_color(Color color) -> rstd::Result<Argb, UiError>;
auto color_from_argb(Argb argb) -> Color;

// XYZ uses 0–100 relative luminance, matching the D65 reference white below.
struct Xyz {
    f64 x {}, y {}, z {};
};

struct Lab {
    f64 l {}, a {}, b {};
};

inline constexpr Xyz white_point_d65 { 95.047_f64, 100.0_f64, 108.883_f64 };

auto argb_from_linear_rgb(f64 red, f64 green, f64 blue) -> Argb; // linear sRGB on 0–100
auto xyz_from_argb(Argb argb) -> Xyz;
auto argb_from_xyz(Xyz xyz) -> Argb;
auto lab_from_xyz(Xyz xyz) -> Lab;
auto xyz_from_lab(Lab lab) -> Xyz;
auto lab_from_argb(Argb argb) -> Lab;
auto argb_from_lab(Lab lab) -> Argb;
// Map to the sRGB boundary along the input lightness and hue.
auto argb_from_lab_gamut_mapped(Lab lab) -> Argb;
auto argb_from_lstar(f64 tone) -> Argb;
auto lstar_from_argb(Argb argb) -> f64;
auto lstar_from_y(f64 y) -> f64;
auto y_from_lstar(f64 tone) -> f64;

class ViewingConditions {
  public:
    static auto standard() -> const ViewingConditions &;
    static auto make(Xyz white_point, f64 adapting_luminance, f64 background_lstar, f64 surround,
                     bool discounting_illuminant = false) -> rstd::Result<ViewingConditions, UiError>;
    static auto with_background_tone(f64 tone) -> rstd::Result<ViewingConditions, UiError>;

    auto n() const -> f64 { return n_; }
    auto aw() const -> f64 { return aw_; }
    auto nbb() const -> f64 { return nbb_; }
    auto ncb() const -> f64 { return nbb_; }
    auto c() const -> f64 { return c_; }
    auto nc() const -> f64 { return nc_; }
    auto z() const -> f64 { return z_; }

  private:
    ViewingConditions() = default;
    friend struct Cam16;

    f64 n_ {}, aw_ {}, nbb_ {}, c_ {}, nc_ {}, fl_ {}, fl_root_ {}, z_ {};
    Xyz discount_;
};

struct Cam16 {
    f64 hue {}, chroma {}, j {}, q {}, m {}, s {}, jstar {}, astar {}, bstar {};

    static auto from_argb(Argb argb, const ViewingConditions &viewing = ViewingConditions::standard()) -> Cam16;
    static auto from_xyz(Xyz xyz, const ViewingConditions &viewing = ViewingConditions::standard()) -> Cam16;
    static auto from_jch(f64 j, f64 chroma, f64 hue, const ViewingConditions &viewing = ViewingConditions::standard())
        -> Cam16;
    static auto from_ucs(f64 jstar, f64 astar, f64 bstar,
                         const ViewingConditions &viewing = ViewingConditions::standard()) -> Cam16;
    auto xyz(const ViewingConditions &viewing = ViewingConditions::standard()) const -> Xyz;
    auto argb(const ViewingConditions &viewing = ViewingConditions::standard()) const -> Argb;
    auto distance(const Cam16 &other) const -> f64;
};

class Hct {
  public:
    static auto from_argb(Argb argb) -> Hct;
    static auto from(f64 hue, f64 chroma, f64 tone) -> Hct;

    auto hue() const -> f64 { return hue_; }
    auto chroma() const -> f64 { return chroma_; }
    auto tone() const -> f64 { return tone_; }
    auto argb() const -> Argb { return argb_; }
    auto in_viewing_conditions(const ViewingConditions &viewing) const -> Hct;

  private:
    Hct(Argb argb, f64 hue, f64 chroma, f64 tone) : argb_(argb), hue_(hue), chroma_(chroma), tone_(tone) {}

    Argb argb_;
    f64 hue_, chroma_, tone_;
};
}

namespace vui::material3::color_math {
auto normalized_hue(f64 hue) -> f64;
auto srgb_channel(f64 linear_component) -> f64;
auto chromatic_adaptation(f64 component) -> f64;
auto inverse_chromatic_adaptation(f64 component) -> f64;
}
