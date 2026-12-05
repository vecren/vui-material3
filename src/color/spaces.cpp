// Adapted from Material Color Utilities (0f07b68), Copyright 2021 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module vui.material3.color;

import vui;
import :hct;
import :spaces;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
constexpr f64 pi = 3.14159265358979323846_f64;
constexpr f64 lab_e = 216.0_f64 / 24389.0_f64;
constexpr f64 lab_kappa = 24389.0_f64 / 27.0_f64;
constexpr f64 ucs_chroma_factor = .0228_f64;
constexpr f64 ucs_lightness_factor = .007_f64;
constexpr f64 srgb_to_xyz[3][3] {
    { .41233895_f64, .35762064_f64, .18051042_f64 },
    { .2126_f64, .7152_f64, .0722_f64 },
    { .01932141_f64, .11916382_f64, .95034478_f64 },
};
constexpr f64 xyz_to_srgb[3][3] {
    { 3.2413774792388685_f64, -1.5376652402851851_f64, -.49885366846268053_f64 },
    { -.9691452513005321_f64, 1.8758853451067872_f64, .04156585616912061_f64 },
    { .05562093689691305_f64, -.20395524564742123_f64, 1.0571799111220335_f64 },
};
constexpr f64 xyz_to_cam16_rgb[3][3] {
    { .401288_f64, .650173_f64, -.051461_f64 },
    { -.250268_f64, 1.204414_f64, .045854_f64 },
    { -.002079_f64, .048952_f64, .953127_f64 },
};
constexpr f64 cam16_rgb_to_xyz[3][3] {
    { 1.86206786_f64, -1.01125463_f64, .14918677_f64 },
    { .38752654_f64, .62144744_f64, -.00897398_f64 },
    { -.01584150_f64, -.03412294_f64, 1.04996444_f64 },
};

auto all_finite(Xyz values) -> bool { return values.x.is_finite() && values.y.is_finite() && values.z.is_finite(); }

auto multiply(Xyz vector, const f64 (&matrix)[3][3]) -> Xyz {
    return {
        vector.x * matrix[0][0] + vector.y * matrix[0][1] + vector.z * matrix[0][2],
        vector.x * matrix[1][0] + vector.y * matrix[1][1] + vector.z * matrix[1][2],
        vector.x * matrix[2][0] + vector.y * matrix[2][1] + vector.z * matrix[2][2],
    };
}

auto linearize(u8 channel) -> f64 {
    const auto normalized = channel.into<f64>() / 255.0_f64;
    const auto linear =
        normalized <= .040449936_f64 ? normalized / 12.92_f64 : ((normalized + .055_f64) / 1.055_f64).powf(2.4_f64);
    return linear * 100_f64;
}

auto delinearize(f64 component) -> u8 {
    if (!(component > 0_f64))
        return 0_u8;
    if (component >= 100_f64)
        return 255_u8;
    return color_math::srgb_channel(component).round().as_cast<u8>();
}

auto lab_f(f64 t) -> f64 { return t > lab_e ? t.powf(1.0_f64 / 3.0_f64) : (lab_kappa * t + 16_f64) / 116_f64; }

auto lab_inverse_f(f64 ft) -> f64 {
    const auto cube = ft * ft * ft;
    return cube > lab_e ? cube : (116_f64 * ft - 16_f64) / lab_kappa;
}

auto bounded_tone(f64 tone) -> f64 {
    return tone.is_finite() ? rstd::cmp::min(100.0_f64, rstd::cmp::max(0.0_f64, tone)) : 0.0_f64;
}

auto sign(f64 value) -> f64 { return value < 0_f64 ? -1_f64 : value > 0_f64 ? 1_f64
                                                                            : 0_f64; }

auto chroma_factor(const ViewingConditions &viewing) -> f64 {
    const auto base = 1.64_f64 - (.29_f64).powf(viewing.n());
    return base.powf(.73_f64);
}

auto eccentricity(f64 hue_radians) -> f64 { return .25_f64 * ((hue_radians + 2.0_f64).cos() + 3.8_f64); }
}

namespace color_math {
auto normalized_hue(f64 hue) -> f64 { return hue.is_finite() ? hue.rem_euclid(360_f64) : 0_f64; }

auto srgb_channel(f64 linear_component) -> f64 {
    const auto normalized = linear_component / 100_f64;
    const auto encoded =
        normalized <= .0031308_f64 ? normalized * 12.92_f64 : 1.055_f64 * normalized.powf(1.0_f64 / 2.4_f64) - .055_f64;
    return encoded * 255_f64;
}

auto chromatic_adaptation(f64 component) -> f64 {
    const auto factor = component.abs().powf(.42_f64);
    return sign(component) * 400_f64 * factor / (factor + 27.13_f64);
}

auto inverse_chromatic_adaptation(f64 component) -> f64 {
    const auto magnitude = component.abs();
    const auto base = rstd::cmp::max(0.0_f64, 27.13_f64 * magnitude / (400_f64 - magnitude));
    return sign(component) * base.powf(1.0_f64 / .42_f64);
}
}

auto argb_from_color(Color color) -> Result<Argb, UiError> {
    if (!color.valid())
        return Err(UiError::InvalidValue);
    const auto opacity = f64(color.a);
    const auto alpha = (opacity * 255_f64).round().as_cast<u8>();
    if (alpha == 0_u8)
        return Ok(0_u32);
    const auto scale = 100_f64 / opacity;
    return Ok(argb_from_rgba(delinearize(f64(color.r) * scale), delinearize(f64(color.g) * scale), delinearize(f64(color.b) * scale), alpha));
}

auto color_from_argb(Argb argb) -> Color {
    return Color::from_srgba8(red_from_argb(argb).to_primitive(), green_from_argb(argb).to_primitive(), blue_from_argb(argb).to_primitive(), alpha_from_argb(argb).to_primitive())
        .unwrap();
}

auto argb_from_linear_rgb(f64 red, f64 green, f64 blue) -> Argb {
    return argb_from_rgb(delinearize(red), delinearize(green), delinearize(blue));
}

auto xyz_from_argb(Argb argb) -> Xyz {
    return multiply({ linearize(red_from_argb(argb)), linearize(green_from_argb(argb)), linearize(blue_from_argb(argb)) },
                    srgb_to_xyz);
}

auto argb_from_xyz(Xyz xyz) -> Argb {
    const auto linear_rgb = multiply(xyz, xyz_to_srgb);
    return argb_from_linear_rgb(linear_rgb.x, linear_rgb.y, linear_rgb.z);
}

auto lab_from_xyz(Xyz xyz) -> Lab {
    const auto fx = lab_f(xyz.x / white_point_d65.x);
    const auto fy = lab_f(xyz.y / white_point_d65.y);
    const auto fz = lab_f(xyz.z / white_point_d65.z);
    return { 116_f64 * fy - 16_f64, 500_f64 * (fx - fy), 200_f64 * (fy - fz) };
}

auto xyz_from_lab(Lab lab) -> Xyz {
    const auto fy = (lab.l + 16_f64) / 116_f64;
    return {
        white_point_d65.x * lab_inverse_f(lab.a / 500_f64 + fy),
        white_point_d65.y * lab_inverse_f(fy),
        white_point_d65.z * lab_inverse_f(fy - lab.b / 200_f64),
    };
}

auto lab_from_argb(Argb argb) -> Lab { return lab_from_xyz(xyz_from_argb(argb)); }

auto argb_from_lab_gamut_mapped(Lab lab) -> Argb {
    lab.l = bounded_tone(lab.l);
    if (!lab.a.is_finite() || !lab.b.is_finite())
        return argb_from_lstar(lab.l);
    const auto sample = [&](f64 chroma_scale) {
        return multiply(xyz_from_lab({ lab.l, lab.a * chroma_scale, lab.b * chroma_scale }), xyz_to_srgb);
    };
    const auto in_gamut = [](Xyz linear_rgb) {
        constexpr auto minimum = -.00001_f64;
        constexpr auto maximum = 100.00001_f64;
        return linear_rgb.x >= minimum && linear_rgb.x <= maximum && linear_rgb.y >= minimum &&
               linear_rgb.y <= maximum && linear_rgb.z >= minimum && linear_rgb.z <= maximum;
    };
    auto linear_rgb = sample(1_f64);
    if (in_gamut(linear_rgb))
        return argb_from_linear_rgb(linear_rgb.x, linear_rgb.y, linear_rgb.z);
    auto low = 0_f64, high = 1_f64;
    linear_rgb = sample(low);
    for (unsigned i {}; i < 12; ++i) {
        const auto middle = (low + high) * .5_f64;
        const auto candidate = sample(middle);
        if (in_gamut(candidate)) {
            low = middle;
            linear_rgb = candidate;
        } else {
            high = middle;
        }
    }
    return argb_from_linear_rgb(linear_rgb.x, linear_rgb.y, linear_rgb.z);
}
auto argb_from_lab(Lab lab) -> Argb { return argb_from_xyz(xyz_from_lab(lab)); }

auto argb_from_lstar(f64 tone) -> Argb {
    const auto channel = delinearize(y_from_lstar(bounded_tone(tone)));
    return argb_from_rgb(channel, channel, channel);
}

auto lstar_from_argb(Argb argb) -> f64 { return lstar_from_y(xyz_from_argb(argb).y); }
auto lstar_from_y(f64 y) -> f64 { return 116_f64 * lab_f(y / 100_f64) - 16_f64; }
auto y_from_lstar(f64 tone) -> f64 { return 100_f64 * lab_inverse_f((tone + 16_f64) / 116_f64); }

auto ViewingConditions::standard() -> const ViewingConditions & {
    static const auto viewing = with_background_tone(50_f64).unwrap();
    return viewing;
}

auto ViewingConditions::with_background_tone(f64 tone) -> Result<ViewingConditions, UiError> {
    return make(white_point_d65, 200_f64 / pi * y_from_lstar(50_f64) / 100_f64, tone, 2_f64);
}

auto ViewingConditions::make(Xyz white_point, f64 adapting_luminance, f64 background_lstar, f64 surround,
                             bool discounting_illuminant) -> Result<ViewingConditions, UiError> {
    if (!all_finite(white_point) || white_point.y <= 0_f64 || !adapting_luminance.is_finite() ||
        adapting_luminance <= 0_f64 || !background_lstar.is_finite() || background_lstar < 0_f64 ||
        background_lstar > 100_f64 || !surround.is_finite() || surround < 0_f64 || surround > 2_f64)
        return Err(UiError::InvalidValue);

    const auto white_response = multiply(white_point, xyz_to_cam16_rgb);
    if (!all_finite(white_response) || white_response.x <= 0_f64 || white_response.y <= 0_f64 ||
        white_response.z <= 0_f64)
        return Err(UiError::InvalidValue);

    const auto f = .8_f64 + surround / 10_f64;
    const auto raw_d = f * (1_f64 - 1_f64 / 3.6_f64 * ((-adapting_luminance - 42_f64) / 92_f64).exp());
    const auto d = discounting_illuminant ? 1.0_f64 : rstd::cmp::min(1.0_f64, rstd::cmp::max(0.0_f64, raw_d));
    const auto k = 1_f64 / (5_f64 * adapting_luminance + 1_f64);
    const auto k4 = k * k * k * k;
    const auto n = y_from_lstar(rstd::cmp::max(.1_f64, background_lstar)) / white_point.y;
    const auto fl =
        k4 * adapting_luminance + .1_f64 * (1_f64 - k4) * (1_f64 - k4) * (5_f64 * adapting_luminance).cbrt();
    if (!n.is_finite() || n <= 0_f64 || !fl.is_finite() || fl <= 0_f64)
        return Err(UiError::InvalidValue);

    const auto interpolate = [](f64 a, f64 b, f64 t) {
        return (1_f64 - t) * a + t * b;
    };
    ViewingConditions viewing;
    viewing.n_ = n;
    viewing.nbb_ = .725_f64 / n.powf(.2_f64);
    viewing.c_ = f >= .9_f64 ? interpolate(.59_f64, .69_f64, (f - .9_f64) * 10_f64)
                             : interpolate(.525_f64, .59_f64, (f - .8_f64) * 10_f64);
    viewing.nc_ = f;
    viewing.fl_ = fl;
    viewing.fl_root_ = fl.powf(.25_f64);
    viewing.z_ = 1.48_f64 + n.sqrt();
    viewing.discount_ = {
        d * (100_f64 / white_response.x) + 1_f64 - d,
        d * (100_f64 / white_response.y) + 1_f64 - d,
        d * (100_f64 / white_response.z) + 1_f64 - d,
    };
    const auto red = color_math::chromatic_adaptation(fl * viewing.discount_.x * white_response.x / 100_f64);
    const auto green = color_math::chromatic_adaptation(fl * viewing.discount_.y * white_response.y / 100_f64);
    const auto blue = color_math::chromatic_adaptation(fl * viewing.discount_.z * white_response.z / 100_f64);
    viewing.aw_ = (2_f64 * red + green + .05_f64 * blue) * viewing.nbb_;
    if (!all_finite(viewing.discount_) || !viewing.aw_.is_finite() || viewing.aw_ <= 0_f64)
        return Err(UiError::InvalidValue);
    return Ok(viewing);
}

auto Cam16::from_argb(Argb argb, const ViewingConditions &viewing) -> Cam16 {
    return from_xyz(xyz_from_argb(argb), viewing);
}

auto Cam16::from_xyz(Xyz xyz, const ViewingConditions &viewing) -> Cam16 {
    if (!all_finite(xyz))
        return {};
    const auto cones = multiply(xyz, xyz_to_cam16_rgb);
    const auto red = color_math::chromatic_adaptation(viewing.fl_ * (viewing.discount_.x * cones.x) / 100_f64);
    const auto green = color_math::chromatic_adaptation(viewing.fl_ * (viewing.discount_.y * cones.y) / 100_f64);
    const auto blue = color_math::chromatic_adaptation(viewing.fl_ * (viewing.discount_.z * cones.z) / 100_f64);
    const auto a = (11_f64 * red - 12_f64 * green + blue) / 11_f64;
    const auto b = (red + green - 2_f64 * blue) / 9_f64;
    const auto u = (20_f64 * red + 20_f64 * green + 21_f64 * blue) / 20_f64;
    const auto p2 = (40_f64 * red + 20_f64 * green + blue) / 20_f64;
    if (!(p2 > 0_f64) || !(u + .305_f64 > 0_f64))
        return {};

    const auto hue = color_math::normalized_hue(b.atan2(a) * (180_f64 / pi));
    const auto j = 100_f64 * (p2 * viewing.nbb() / viewing.aw()).powf(viewing.c() * viewing.z());
    const auto hue_prime = hue < 20.14_f64 ? hue + 360_f64 : hue;
    const auto p1 = (50'000.0_f64 / 13.0_f64) * eccentricity(hue_prime * (pi / 180_f64)) * viewing.nc() * viewing.ncb();
    const auto t = p1 * a.hypot(b) / (u + .305_f64);
    const auto chroma = chroma_factor(viewing) * t.powf(.9_f64) * (j / 100_f64).sqrt();
    return from_jch(j, chroma, hue, viewing);
}

auto Cam16::from_jch(f64 j, f64 chroma, f64 hue, const ViewingConditions &viewing) -> Cam16 {
    if (!j.is_finite() || j <= 0_f64 || !chroma.is_finite() || chroma < 0_f64)
        return {};
    hue = color_math::normalized_hue(hue);
    const auto root_j = (j / 100_f64).sqrt();
    const auto q = 4_f64 / viewing.c() * root_j * (viewing.aw() + 4_f64) * viewing.fl_root_;
    const auto m = chroma * viewing.fl_root_;
    const auto s = 50_f64 * ((chroma / root_j * viewing.c()) / (viewing.aw() + 4_f64)).sqrt();
    const auto jstar = (1_f64 + 100_f64 * ucs_lightness_factor) * j / (1_f64 + ucs_lightness_factor * j);
    const auto mstar = (1_f64 / ucs_chroma_factor) * (ucs_chroma_factor * m).ln_1p();
    const auto radians = hue * (pi / 180_f64);
    return { hue, chroma, j, q, m, s, jstar, mstar * radians.cos(), mstar * radians.sin() };
}

auto Cam16::from_ucs(f64 jstar, f64 astar, f64 bstar, const ViewingConditions &viewing) -> Cam16 {
    if (!all_finite({ jstar, astar, bstar }))
        return {};
    const auto mstar = astar.hypot(bstar);
    const auto m = (ucs_chroma_factor * mstar).exp_m1() / ucs_chroma_factor;
    const auto j = jstar / (1_f64 - (jstar - 100_f64) * ucs_lightness_factor);
    return from_jch(j, m / viewing.fl_root_, bstar.atan2(astar) * (180_f64 / pi), viewing);
}

auto Cam16::xyz(const ViewingConditions &viewing) const -> Xyz {
    if (!all_finite({ j, chroma, hue }) || j <= 0_f64 || chroma < 0_f64)
        return {};
    const auto t = (chroma / (j / 100_f64).sqrt() / chroma_factor(viewing)).powf(1.0_f64 / .9_f64);
    const auto radians = hue * (pi / 180_f64);
    const auto ac = viewing.aw() * (j / 100_f64).powf(1_f64 / viewing.c() / viewing.z());
    const auto p1 = eccentricity(radians) * (50'000.0_f64 / 13.0_f64) * viewing.nc() * viewing.ncb();
    const auto p2 = ac / viewing.nbb();
    const auto sin_hue = radians.sin();
    const auto cos_hue = radians.cos();
    const auto gamma = 23_f64 * (p2 + .305_f64) * t / (23_f64 * p1 + 11_f64 * t * cos_hue + 108_f64 * t * sin_hue);
    const auto a = gamma * cos_hue;
    const auto b = gamma * sin_hue;
    const auto red = (460_f64 * p2 + 451_f64 * a + 288_f64 * b) / 1403_f64;
    const auto green = (460_f64 * p2 - 891_f64 * a - 261_f64 * b) / 1403_f64;
    const auto blue = (460_f64 * p2 - 220_f64 * a - 6300_f64 * b) / 1403_f64;

    const auto scale = 100_f64 / viewing.fl_;
    return multiply(
        {
            scale * color_math::inverse_chromatic_adaptation(red) / viewing.discount_.x,
            scale * color_math::inverse_chromatic_adaptation(green) / viewing.discount_.y,
            scale * color_math::inverse_chromatic_adaptation(blue) / viewing.discount_.z,
        },
        cam16_rgb_to_xyz);
}

auto Cam16::argb(const ViewingConditions &viewing) const -> Argb { return argb_from_xyz(xyz(viewing)); }

auto Cam16::distance(const Cam16 &other) const -> f64 {
    const auto delta_j = jstar - other.jstar;
    const auto delta_a = astar - other.astar;
    const auto delta_b = bstar - other.bstar;
    const auto distance = (delta_j * delta_j + delta_a * delta_a + delta_b * delta_b).sqrt();
    return 1.41_f64 * distance.powf(.63_f64);
}

auto Hct::from_argb(Argb argb) -> Hct {
    const auto xyz = xyz_from_argb(argb);
    const auto cam = Cam16::from_xyz(xyz);
    return Hct(argb, cam.hue, cam.chroma, lstar_from_y(xyz.y));
}

auto Hct::from(f64 hue, f64 chroma, f64 tone) -> Hct { return from_argb(hct::solve(hue, chroma, tone)); }

auto Hct::in_viewing_conditions(const ViewingConditions &viewing) const -> Hct {
    const auto viewed = Cam16::from_argb(argb_).xyz(viewing);
    const auto recast = Cam16::from_xyz(viewed);
    return from(recast.hue, recast.chroma, lstar_from_y(viewed.y));
}
}
