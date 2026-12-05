// Adapted from Material Color Utilities (0f07b68), Copyright 2022 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module vui.material3.color;
import vui;
import :hct;
import :spaces;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3::hct {
namespace {
using namespace color_math;

constexpr f64 pi = 3.14159265358979323846_f64;

struct Vec3 {
    f64 a, b, c;
};

auto multiply(Vec3 vector, const f64 matrix[3][3]) -> Vec3 {
    return {
        vector.a * matrix[0][0] + vector.b * matrix[0][1] + vector.c * matrix[0][2],
        vector.a * matrix[1][0] + vector.b * matrix[1][1] + vector.c * matrix[1][2],
        vector.a * matrix[2][0] + vector.b * matrix[2][1] + vector.c * matrix[2][2],
    };
}

constexpr f64 scaled_discount_from_linear[3][3] = {
    {
        0.001200833568784504_f64,
        0.002389694492170889_f64,
        0.0002795742885861124_f64,
    },
    {
        0.0005891086651375999_f64,
        0.0029785502573438758_f64,
        0.0003270666104008398_f64,
    },
    {
        0.00010146692491640572_f64,
        0.0005364214359186694_f64,
        0.0032979401770712076_f64,
    },
};

constexpr f64 linear_from_scaled_discount[3][3] = {
    {
        1373.2198709594231_f64,
        -1100.4251190754821_f64,
        -7.278681089101213_f64,
    },
    {
        -271.815969077903_f64,
        559.6580465940733_f64,
        -32.46047482791194_f64,
    },
    {
        1.9622899599665666_f64,
        -57.173814538844006_f64,
        308.7233197812385_f64,
    },
};

constexpr f64 luminance_coefficients[3] = { 0.2126_f64, 0.7152_f64, 0.0722_f64 };

constexpr f64 critical_planes[255] = {
    0.015176349177441876_f64,
    0.045529047532325624_f64,
    0.07588174588720938_f64,
    0.10623444424209313_f64,
    0.13658714259697685_f64,
    0.16693984095186062_f64,
    0.19729253930674434_f64,
    0.2276452376616281_f64,
    0.2579979360165119_f64,
    0.28835063437139563_f64,
    0.3188300904430532_f64,
    0.350925934958123_f64,
    0.3848314933096426_f64,
    0.42057480301049466_f64,
    0.458183274052838_f64,
    0.4976837250274023_f64,
    0.5391024159806381_f64,
    0.5824650784040898_f64,
    0.6277969426914107_f64,
    0.6751227633498623_f64,
    0.7244668422128921_f64,
    0.775853049866786_f64,
    0.829304845476233_f64,
    0.8848452951698498_f64,
    0.942497089126609_f64,
    1.0022825574869039_f64,
    1.0642236851973577_f64,
    1.1283421258858297_f64,
    1.1946592148522128_f64,
    1.2631959812511864_f64,
    1.3339731595349034_f64,
    1.407011200216447_f64,
    1.4823302800086415_f64,
    1.5599503113873272_f64,
    1.6398909516233677_f64,
    1.7221716113234105_f64,
    1.8068114625156377_f64,
    1.8938294463134073_f64,
    1.9832442801866852_f64,
    2.075074464868551_f64,
    2.1693382909216234_f64,
    2.2660538449872063_f64,
    2.36523901573795_f64,
    2.4669114995532007_f64,
    2.5710888059345764_f64,
    2.6777882626779785_f64,
    2.7870270208169257_f64,
    2.898822059350997_f64,
    3.0131901897720907_f64,
    3.1301480604002863_f64,
    3.2497121605402226_f64,
    3.3718988244681087_f64,
    3.4967242352587946_f64,
    3.624204428461639_f64,
    3.754355295633311_f64,
    3.887192587735158_f64,
    4.022731918402185_f64,
    4.160988767090289_f64,
    4.301978482107941_f64,
    4.445716283538092_f64,
    4.592217266055746_f64,
    4.741496401646282_f64,
    4.893568542229298_f64,
    5.048448422192488_f64,
    5.20615066083972_f64,
    5.3666897647573375_f64,
    5.5300801301023865_f64,
    5.696336044816294_f64,
    5.865471690767354_f64,
    6.037501145825082_f64,
    6.212438385869475_f64,
    6.390297286737924_f64,
    6.571091626112461_f64,
    6.7548350853498045_f64,
    6.941541251256611_f64,
    7.131223617812143_f64,
    7.323895587840543_f64,
    7.5195704746346665_f64,
    7.7182615035334345_f64,
    7.919981813454504_f64,
    8.124744458384042_f64,
    8.332562408825165_f64,
    8.543448553206703_f64,
    8.757415699253682_f64,
    8.974476575321063_f64,
    9.194643831691977_f64,
    9.417930041841839_f64,
    9.644347703669503_f64,
    9.873909240696694_f64,
    10.106627003236781_f64,
    10.342513269534024_f64,
    10.58158024687427_f64,
    10.8238400726681_f64,
    11.069304815507364_f64,
    11.317986476196008_f64,
    11.569896988756009_f64,
    11.825048221409341_f64,
    12.083451977536606_f64,
    12.345119996613247_f64,
    12.610063955123938_f64,
    12.878295467455942_f64,
    13.149826086772048_f64,
    13.42466730586372_f64,
    13.702830557985108_f64,
    13.984327217668513_f64,
    14.269168601521828_f64,
    14.55736596900856_f64,
    14.848930523210871_f64,
    15.143873411576273_f64,
    15.44220572664832_f64,
    15.743938506781891_f64,
    16.04908273684337_f64,
    16.35764934889634_f64,
    16.66964922287304_f64,
    16.985093187232053_f64,
    17.30399201960269_f64,
    17.62635644741625_f64,
    17.95219714852476_f64,
    18.281524751807332_f64,
    18.614349837764564_f64,
    18.95068293910138_f64,
    19.290534541298456_f64,
    19.633915083172692_f64,
    19.98083495742689_f64,
    20.331304511189067_f64,
    20.685334046541502_f64,
    21.042933821039977_f64,
    21.404114048223256_f64,
    21.76888489811322_f64,
    22.137256497705877_f64,
    22.50923893145328_f64,
    22.884842241736916_f64,
    23.264076429332462_f64,
    23.6469514538663_f64,
    24.033477234264016_f64,
    24.42366364919083_f64,
    24.817520537484558_f64,
    25.21505769858089_f64,
    25.61628489293138_f64,
    26.021211842414342_f64,
    26.429848230738664_f64,
    26.842203703840827_f64,
    27.258287870275353_f64,
    27.678110301598522_f64,
    28.10168053274597_f64,
    28.529008062403893_f64,
    28.96010235337422_f64,
    29.39497283293396_f64,
    29.83362889318845_f64,
    30.276079891419332_f64,
    30.722335150426627_f64,
    31.172403958865512_f64,
    31.62629557157785_f64,
    32.08401920991837_f64,
    32.54558406207592_f64,
    33.010999283389665_f64,
    33.4802739966603_f64,
    33.953417292456834_f64,
    34.430438229418264_f64,
    34.911345834551085_f64,
    35.39614910352207_f64,
    35.88485700094671_f64,
    36.37747846067349_f64,
    36.87402238606382_f64,
    37.37449765026789_f64,
    37.87891309649659_f64,
    38.38727753828926_f64,
    38.89959975977785_f64,
    39.41588851594697_f64,
    39.93615253289054_f64,
    40.460400508064545_f64,
    40.98864111053629_f64,
    41.520882981230194_f64,
    42.05713473317016_f64,
    42.597404951718396_f64,
    43.141702194811224_f64,
    43.6900349931913_f64,
    44.24241185063697_f64,
    44.798841244188324_f64,
    45.35933162437017_f64,
    45.92389141541209_f64,
    46.49252901546552_f64,
    47.065252796817916_f64,
    47.64207110610409_f64,
    48.22299226451468_f64,
    48.808024568002054_f64,
    49.3971762874833_f64,
    49.9904556690408_f64,
    50.587870934119984_f64,
    51.189430279724725_f64,
    51.79514187861014_f64,
    52.40501387947288_f64,
    53.0190544071392_f64,
    53.637271562750364_f64,
    54.259673423945976_f64,
    54.88626804504493_f64,
    55.517063457223934_f64,
    56.15206766869424_f64,
    56.79128866487574_f64,
    57.43473440856916_f64,
    58.08241284012621_f64,
    58.734331877617365_f64,
    59.39049941699807_f64,
    60.05092333227251_f64,
    60.715611475655585_f64,
    61.38457167773311_f64,
    62.057811747619894_f64,
    62.7353394731159_f64,
    63.417162620860914_f64,
    64.10328893648692_f64,
    64.79372614476921_f64,
    65.48848194977529_f64,
    66.18756403501224_f64,
    66.89098006357258_f64,
    67.59873767827808_f64,
    68.31084450182222_f64,
    69.02730813691093_f64,
    69.74813616640164_f64,
    70.47333615344107_f64,
    71.20291564160104_f64,
    71.93688215501312_f64,
    72.67524319850172_f64,
    73.41800625771542_f64,
    74.16517879925733_f64,
    74.9167682708136_f64,
    75.67278210128072_f64,
    76.43322770089146_f64,
    77.1981124613393_f64,
    77.96744375590167_f64,
    78.74122893956174_f64,
    79.51947534912904_f64,
    80.30219030335869_f64,
    81.08938110306934_f64,
    81.88105503125999_f64,
    82.67721935322541_f64,
    83.4778813166706_f64,
    84.28304815182372_f64,
    85.09272707154808_f64,
    85.90692527145302_f64,
    86.72564993000343_f64,
    87.54890820862819_f64,
    88.3767072518277_f64,
    89.2090541872801_f64,
    90.04595612594655_f64,
    90.88742016217518_f64,
    91.73345337380438_f64,
    92.58406282226491_f64,
    93.43925555268066_f64,
    94.29903859396902_f64,
    95.16341895893969_f64,
    96.03240364439274_f64,
    96.9059996312159_f64,
    97.78421388448044_f64,
    98.6670533535366_f64,
    99.55452497210776_f64,
};

f64 sanitize_radians(f64 angle) { return (angle + pi * 8_f64) % (pi * 2_f64); }

f64 hue_of(Vec3 linrgb) {
    Vec3 scaledDiscount = multiply(linrgb, scaled_discount_from_linear);
    f64 r_a = chromatic_adaptation(scaledDiscount.a);
    f64 g_a = chromatic_adaptation(scaledDiscount.b);
    f64 b_a = chromatic_adaptation(scaledDiscount.c);
    // redness-greenness
    f64 a = (11.0_f64 * r_a + -12.0_f64 * g_a + b_a) / 11.0_f64;
    // yellowness-blueness
    f64 b = (r_a + g_a - 2.0_f64 * b_a) / 9.0_f64;
    return b.atan2(a);
}

bool are_in_cyclic_order(f64 a, f64 b, f64 c) {
    f64 delta_a_b = sanitize_radians(b - a);
    f64 delta_a_c = sanitize_radians(c - a);
    return delta_a_b < delta_a_c;
}

f64 intercept(f64 source, f64 mid, f64 target) { return (mid - source) / (target - source); }

Vec3 lerp_point(Vec3 source, f64 t, Vec3 target) {
    return Vec3 {
        source.a + (target.a - source.a) * t,
        source.b + (target.b - source.b) * t,
        source.c + (target.c - source.c) * t,
    };
}

f64 get_axis(Vec3 vector, int axis) {
    switch (axis) {
    case 0:
        return vector.a;
    case 1:
        return vector.b;
    case 2:
        return vector.c;
    default:
        return -1.0_f64;
    }
}

Vec3 set_coordinate(Vec3 source, f64 coordinate, Vec3 target, int axis) {
    f64 t = intercept(get_axis(source, axis), coordinate, get_axis(target, axis));
    return lerp_point(source, t, target);
}

bool is_bounded(f64 x) { return 0.0_f64 <= x && x <= 100.0_f64; }

Vec3 nth_vertex(f64 y, int n) {
    f64 k_r = luminance_coefficients[0];
    f64 k_g = luminance_coefficients[1];
    f64 k_b = luminance_coefficients[2];
    f64 coord_a = n % 4 <= 1 ? 0.0_f64 : 100.0_f64;
    f64 coord_b = n % 2 == 0 ? 0.0_f64 : 100.0_f64;
    if (n < 4) {
        f64 g = coord_a;
        f64 b = coord_b;
        f64 r = (y - g * k_g - b * k_b) / k_r;
        if (is_bounded(r)) {
            return Vec3 { r, g, b };
        } else {
            return Vec3 { -1.0_f64, -1.0_f64, -1.0_f64 };
        }
    } else if (n < 8) {
        f64 b = coord_a;
        f64 r = coord_b;
        f64 g = (y - r * k_r - b * k_b) / k_g;
        if (is_bounded(g)) {
            return Vec3 { r, g, b };
        } else {
            return Vec3 { -1.0_f64, -1.0_f64, -1.0_f64 };
        }
    } else {
        f64 r = coord_a;
        f64 g = coord_b;
        f64 b = (y - r * k_r - g * k_g) / k_b;
        if (is_bounded(b)) {
            return Vec3 { r, g, b };
        } else {
            return Vec3 { -1.0_f64, -1.0_f64, -1.0_f64 };
        }
    }
}

void bisect_to_segment(f64 y, f64 target_hue, Vec3 out[2]) {
    Vec3 left = Vec3 { -1.0_f64, -1.0_f64, -1.0_f64 };
    Vec3 right = left;
    f64 left_hue = 0.0_f64;
    f64 right_hue = 0.0_f64;
    bool initialized = false;
    bool uncut = true;
    for (int n = 0; n < 12; n++) {
        Vec3 mid = nth_vertex(y, n);
        if (mid.a < 0_f64) {
            continue;
        }
        f64 mid_hue = hue_of(mid);
        if (!initialized) {
            left = mid;
            right = mid;
            left_hue = mid_hue;
            right_hue = mid_hue;
            initialized = true;
            continue;
        }
        if (uncut || are_in_cyclic_order(left_hue, mid_hue, right_hue)) {
            uncut = false;
            if (are_in_cyclic_order(left_hue, target_hue, mid_hue)) {
                right = mid;
                right_hue = mid_hue;
            } else {
                left = mid;
                left_hue = mid_hue;
            }
        }
    }
    out[0] = left;
    out[1] = right;
}

Vec3 midpoint(Vec3 a, Vec3 b) {
    return Vec3 {
        (a.a + b.a) / 2_f64,
        (a.b + b.b) / 2_f64,
        (a.c + b.c) / 2_f64,
    };
}

auto critical_plane_below(f64 x) -> i32 { return (x - 0.5_f64).floor().as_cast<i32>(); }

auto critical_plane_above(f64 x) -> i32 { return (x - 0.5_f64).ceil().as_cast<i32>(); }

Vec3 bisect_to_limit(f64 y, f64 target_hue) {
    Vec3 segment[2];
    bisect_to_segment(y, target_hue, segment);
    Vec3 left = segment[0];
    f64 left_hue = hue_of(left);
    Vec3 right = segment[1];
    for (int axis = 0; axis < 3; axis++) {
        if (get_axis(left, axis) != get_axis(right, axis)) {
            auto l_plane = -1_i32;
            auto r_plane = 255_i32;
            if (get_axis(left, axis) < get_axis(right, axis)) {
                l_plane = critical_plane_below(srgb_channel(get_axis(left, axis)));
                r_plane = critical_plane_above(srgb_channel(get_axis(right, axis)));
            } else {
                l_plane = critical_plane_above(srgb_channel(get_axis(left, axis)));
                r_plane = critical_plane_below(srgb_channel(get_axis(right, axis)));
            }
            for (int i = 0; i < 8; i++) {
                if ((r_plane - l_plane).abs() <= 1_i32) {
                    break;
                } else {
                    const auto m_plane = ((l_plane + r_plane).into<f64>() / 2_f64).floor().as_cast<i32>();
                    f64 mid_plane_coordinate = critical_planes[m_plane.to_primitive()];
                    Vec3 mid = set_coordinate(left, mid_plane_coordinate, right, axis);
                    f64 mid_hue = hue_of(mid);
                    if (are_in_cyclic_order(left_hue, target_hue, mid_hue)) {
                        right = mid;
                        r_plane = m_plane;
                    } else {
                        left = mid;
                        left_hue = mid_hue;
                        l_plane = m_plane;
                    }
                }
            }
        }
    }
    return midpoint(left, right);
}

Argb find_result_by_j(f64 hue_radians, f64 chroma, f64 y) {
    const auto &viewing = ViewingConditions::standard();
    // Initial estimate of j.
    f64 j = y.sqrt() * 11.0_f64;
    const auto chroma_base = 1.64_f64 - (0.29_f64).powf(viewing.n());
    f64 t_inner_coeff = 1_f64 / chroma_base.powf(0.73_f64);
    f64 e_hue = 0.25_f64 * ((hue_radians + 2.0_f64).cos() + 3.8_f64);
    f64 p1 = e_hue * (50000.0_f64 / 13.0_f64) * viewing.nc() * viewing.ncb();
    const auto h_sin = hue_radians.sin();
    const auto h_cos = hue_radians.cos();
    for (int iteration_round = 0; iteration_round < 5; iteration_round++) {
        // Operations inlined from Cam16 to avoid repeated calculation
        f64 j_normalized = j / 100.0_f64;
        f64 alpha = chroma == 0.0_f64 || j == 0.0_f64 ? 0.0_f64 : chroma / j_normalized.sqrt();
        f64 t = (alpha * t_inner_coeff).powf(1.0_f64 / 0.9_f64);
        if (!t.is_finite()) {
            return 0_u32;
        }
        f64 ac = viewing.aw() * j_normalized.powf(1.0_f64 / viewing.c() / viewing.z());
        f64 p2 = ac / viewing.nbb();
        f64 gamma = 23.0_f64 * (p2 + 0.305_f64) * t / (23.0_f64 * p1 + 11_f64 * t * h_cos + 108.0_f64 * t * h_sin);
        f64 a = gamma * h_cos;
        f64 b = gamma * h_sin;
        f64 r_a = (460.0_f64 * p2 + 451.0_f64 * a + 288.0_f64 * b) / 1403.0_f64;
        f64 g_a = (460.0_f64 * p2 - 891.0_f64 * a - 261.0_f64 * b) / 1403.0_f64;
        f64 b_a = (460.0_f64 * p2 - 220.0_f64 * a - 6300.0_f64 * b) / 1403.0_f64;
        f64 r_c_scaled = inverse_chromatic_adaptation(r_a);
        f64 g_c_scaled = inverse_chromatic_adaptation(g_a);
        f64 b_c_scaled = inverse_chromatic_adaptation(b_a);
        Vec3 scaled = Vec3 { r_c_scaled, g_c_scaled, b_c_scaled };
        Vec3 linrgb = multiply(scaled, linear_from_scaled_discount);
        // Operations inlined from Cam16 to avoid repeated calculation
        if (!(linrgb.a >= 0_f64 && linrgb.b >= 0_f64 && linrgb.c >= 0_f64)) {
            return 0_u32;
        }
        f64 k_r = luminance_coefficients[0];
        f64 k_g = luminance_coefficients[1];
        f64 k_b = luminance_coefficients[2];
        f64 fnj = k_r * linrgb.a + k_g * linrgb.b + k_b * linrgb.c;
        if (!fnj.is_finite() || fnj <= 0_f64) {
            return 0_u32;
        }
        if (iteration_round == 4 || (fnj - y).abs() < 0.002_f64) {
            if (linrgb.a > 100.01_f64 || linrgb.b > 100.01_f64 || linrgb.c > 100.01_f64) {
                return 0_u32;
            }
            return argb_from_linear_rgb(linrgb.a, linrgb.b, linrgb.c);
        }
        // Iterates with Newton method,
        // Using 2 * fn(j) / j as the approximation of fn'(j)
        j = j - (fnj - y) * j / (2_f64 * fnj);
    }
    return 0_u32;
}
} // namespace

auto solve(f64 hue_degrees, f64 chroma, f64 tone) -> Argb {
    if (!chroma.is_finite() || chroma < 0.0001_f64 || !tone.is_finite() || tone < 0.0001_f64 || tone > 99.9999_f64)
        return argb_from_lstar(tone);

    f64 hue_radians = normalized_hue(hue_degrees) / 180_f64 * pi;
    f64 y = y_from_lstar(tone);
    Argb exact_answer = find_result_by_j(hue_radians, chroma, y);
    if (exact_answer != 0_u32) {
        return exact_answer;
    }
    Vec3 linrgb = bisect_to_limit(y, hue_radians);
    return argb_from_linear_rgb(linrgb.a, linrgb.b, linrgb.c);
}
} // namespace vui::material3::hct
