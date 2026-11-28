// Adapted from Material Color Utilities (0f07b68), Copyright 2022 Google LLC.
// SPDX-License-Identifier: Apache-2.0
module vui.material3.color;
import :hct;

using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3::hct {
namespace {

constexpr double pi = 3.14159265358979323846;

struct Vec3 {
    double a, b, c;
};
struct ViewingConditions {
    double background_y_to_white_point_y, aw, nbb, ncb, c, n_c, fl, z;
    double rgb_d[3];
};
constexpr ViewingConditions viewing_conditions{
    0.184186503, 29.981000900, 1.016919255,
    1.016919255, 0.689999998,  1.0,
    0.388481468, 1.909169555,  {1.021177769, 0.986307740, 0.933960497},
};

auto encode(double component) -> int {
    const auto normalized = component / 100;
    const auto encoded =
        normalized <= .0031308 ? normalized * 12.92 : 1.055 * __builtin_pow(normalized, 1 / 2.4) - .055;
    return min(255, max(0, int(__builtin_round(encoded * 255))));
}

auto linearize(int channel) -> double {
    const auto normalized = channel / 255.;
    return normalized <= .040449936 ? normalized / 12.92 * 100 : __builtin_pow((normalized + .055) / 1.055, 2.4) * 100;
}

auto argb_from_linear(Vec3 rgb) -> Index {
    return 0xff000000u | (Index(encode(rgb.a)) << 16) | (Index(encode(rgb.b)) << 8) | Index(encode(rgb.c));
}

auto y_from_tone(double tone) -> double {
    if (tone <= 8)
        return tone / (24389. / 27) * 100;
    const auto root = (tone + 16) / 116;
    return root * root * root * 100;
}

auto wrap_degrees(double hue) -> double {
    const auto wrapped = __builtin_fmod(hue, 360);
    return wrapped < 0 ? wrapped + 360 : wrapped;
}

auto sign(double value) -> int { return value < 0 ? -1 : value > 0 ? 1 : 0; }

auto multiply(Vec3 vector, const double matrix[3][3]) -> Vec3 {
    return {
        vector.a * matrix[0][0] + vector.b * matrix[0][1] + vector.c * matrix[0][2],
        vector.a * matrix[1][0] + vector.b * matrix[1][1] + vector.c * matrix[1][2],
        vector.a * matrix[2][0] + vector.b * matrix[2][1] + vector.c * matrix[2][2],
    };
}

constexpr double scaled_discount_from_linear[3][3] = {
    {
        0.001200833568784504,
        0.002389694492170889,
        0.0002795742885861124,
    },
    {
        0.0005891086651375999,
        0.0029785502573438758,
        0.0003270666104008398,
    },
    {
        0.00010146692491640572,
        0.0005364214359186694,
        0.0032979401770712076,
    },
};

constexpr double linear_from_scaled_discount[3][3] = {
    {
        1373.2198709594231,
        -1100.4251190754821,
        -7.278681089101213,
    },
    {
        -271.815969077903,
        559.6580465940733,
        -32.46047482791194,
    },
    {
        1.9622899599665666,
        -57.173814538844006,
        308.7233197812385,
    },
};

constexpr double luminance_coefficients[3] = {0.2126, 0.7152, 0.0722};

constexpr double critical_planes[255] = {
    0.015176349177441876, 0.045529047532325624, 0.07588174588720938, 0.10623444424209313, 0.13658714259697685,
    0.16693984095186062,  0.19729253930674434,  0.2276452376616281,  0.2579979360165119,  0.28835063437139563,
    0.3188300904430532,   0.350925934958123,    0.3848314933096426,  0.42057480301049466, 0.458183274052838,
    0.4976837250274023,   0.5391024159806381,   0.5824650784040898,  0.6277969426914107,  0.6751227633498623,
    0.7244668422128921,   0.775853049866786,    0.829304845476233,   0.8848452951698498,  0.942497089126609,
    1.0022825574869039,   1.0642236851973577,   1.1283421258858297,  1.1946592148522128,  1.2631959812511864,
    1.3339731595349034,   1.407011200216447,    1.4823302800086415,  1.5599503113873272,  1.6398909516233677,
    1.7221716113234105,   1.8068114625156377,   1.8938294463134073,  1.9832442801866852,  2.075074464868551,
    2.1693382909216234,   2.2660538449872063,   2.36523901573795,    2.4669114995532007,  2.5710888059345764,
    2.6777882626779785,   2.7870270208169257,   2.898822059350997,   3.0131901897720907,  3.1301480604002863,
    3.2497121605402226,   3.3718988244681087,   3.4967242352587946,  3.624204428461639,   3.754355295633311,
    3.887192587735158,    4.022731918402185,    4.160988767090289,   4.301978482107941,   4.445716283538092,
    4.592217266055746,    4.741496401646282,    4.893568542229298,   5.048448422192488,   5.20615066083972,
    5.3666897647573375,   5.5300801301023865,   5.696336044816294,   5.865471690767354,   6.037501145825082,
    6.212438385869475,    6.390297286737924,    6.571091626112461,   6.7548350853498045,  6.941541251256611,
    7.131223617812143,    7.323895587840543,    7.5195704746346665,  7.7182615035334345,  7.919981813454504,
    8.124744458384042,    8.332562408825165,    8.543448553206703,   8.757415699253682,   8.974476575321063,
    9.194643831691977,    9.417930041841839,    9.644347703669503,   9.873909240696694,   10.106627003236781,
    10.342513269534024,   10.58158024687427,    10.8238400726681,    11.069304815507364,  11.317986476196008,
    11.569896988756009,   11.825048221409341,   12.083451977536606,  12.345119996613247,  12.610063955123938,
    12.878295467455942,   13.149826086772048,   13.42466730586372,   13.702830557985108,  13.984327217668513,
    14.269168601521828,   14.55736596900856,    14.848930523210871,  15.143873411576273,  15.44220572664832,
    15.743938506781891,   16.04908273684337,    16.35764934889634,   16.66964922287304,   16.985093187232053,
    17.30399201960269,    17.62635644741625,    17.95219714852476,   18.281524751807332,  18.614349837764564,
    18.95068293910138,    19.290534541298456,   19.633915083172692,  19.98083495742689,   20.331304511189067,
    20.685334046541502,   21.042933821039977,   21.404114048223256,  21.76888489811322,   22.137256497705877,
    22.50923893145328,    22.884842241736916,   23.264076429332462,  23.6469514538663,    24.033477234264016,
    24.42366364919083,    24.817520537484558,   25.21505769858089,   25.61628489293138,   26.021211842414342,
    26.429848230738664,   26.842203703840827,   27.258287870275353,  27.678110301598522,  28.10168053274597,
    28.529008062403893,   28.96010235337422,    29.39497283293396,   29.83362889318845,   30.276079891419332,
    30.722335150426627,   31.172403958865512,   31.62629557157785,   32.08401920991837,   32.54558406207592,
    33.010999283389665,   33.4802739966603,     33.953417292456834,  34.430438229418264,  34.911345834551085,
    35.39614910352207,    35.88485700094671,    36.37747846067349,   36.87402238606382,   37.37449765026789,
    37.87891309649659,    38.38727753828926,    38.89959975977785,   39.41588851594697,   39.93615253289054,
    40.460400508064545,   40.98864111053629,    41.520882981230194,  42.05713473317016,   42.597404951718396,
    43.141702194811224,   43.6900349931913,     44.24241185063697,   44.798841244188324,  45.35933162437017,
    45.92389141541209,    46.49252901546552,    47.065252796817916,  47.64207110610409,   48.22299226451468,
    48.808024568002054,   49.3971762874833,     49.9904556690408,    50.587870934119984,  51.189430279724725,
    51.79514187861014,    52.40501387947288,    53.0190544071392,    53.637271562750364,  54.259673423945976,
    54.88626804504493,    55.517063457223934,   56.15206766869424,   56.79128866487574,   57.43473440856916,
    58.08241284012621,    58.734331877617365,   59.39049941699807,   60.05092333227251,   60.715611475655585,
    61.38457167773311,    62.057811747619894,   62.7353394731159,    63.417162620860914,  64.10328893648692,
    64.79372614476921,    65.48848194977529,    66.18756403501224,   66.89098006357258,   67.59873767827808,
    68.31084450182222,    69.02730813691093,    69.74813616640164,   70.47333615344107,   71.20291564160104,
    71.93688215501312,    72.67524319850172,    73.41800625771542,   74.16517879925733,   74.9167682708136,
    75.67278210128072,    76.43322770089146,    77.1981124613393,    77.96744375590167,   78.74122893956174,
    79.51947534912904,    80.30219030335869,    81.08938110306934,   81.88105503125999,   82.67721935322541,
    83.4778813166706,     84.28304815182372,    85.09272707154808,   85.90692527145302,   86.72564993000343,
    87.54890820862819,    88.3767072518277,     89.2090541872801,    90.04595612594655,   90.88742016217518,
    91.73345337380438,    92.58406282226491,    93.43925555268066,   94.29903859396902,   95.16341895893969,
    96.03240364439274,    96.9059996312159,     97.78421388448044,   98.6670533535366,    99.55452497210776,
};

double sanitize_radians(double angle) { return __builtin_fmod(angle + pi * 8, pi * 2); }

double true_delinearized(double rgb_component) {
    double normalized = rgb_component / 100.0;
    double delinearized = 0.0;
    if (normalized <= 0.0031308) {
        delinearized = normalized * 12.92;
    } else {
        delinearized = 1.055 * __builtin_pow(normalized, 1.0 / 2.4) - 0.055;
    }
    return delinearized * 255.0;
}

double chromatic_adaptation(double component) {
    double af = __builtin_pow(__builtin_fabs(component), 0.42);
    return sign(component) * 400.0 * af / (af + 27.13);
}

double hue_of(Vec3 linrgb) {
    Vec3 scaledDiscount = multiply(linrgb, scaled_discount_from_linear);
    double r_a = chromatic_adaptation(scaledDiscount.a);
    double g_a = chromatic_adaptation(scaledDiscount.b);
    double b_a = chromatic_adaptation(scaledDiscount.c);
    // redness-greenness
    double a = (11.0 * r_a + -12.0 * g_a + b_a) / 11.0;
    // yellowness-blueness
    double b = (r_a + g_a - 2.0 * b_a) / 9.0;
    return __builtin_atan2(b, a);
}

bool are_in_cyclic_order(double a, double b, double c) {
    double delta_a_b = sanitize_radians(b - a);
    double delta_a_c = sanitize_radians(c - a);
    return delta_a_b < delta_a_c;
}

double intercept(double source, double mid, double target) { return (mid - source) / (target - source); }

Vec3 lerp_point(Vec3 source, double t, Vec3 target) {
    return Vec3{
        source.a + (target.a - source.a) * t,
        source.b + (target.b - source.b) * t,
        source.c + (target.c - source.c) * t,
    };
}

double get_axis(Vec3 vector, int axis) {
    switch (axis) {
    case 0:
        return vector.a;
    case 1:
        return vector.b;
    case 2:
        return vector.c;
    default:
        return -1.0;
    }
}

Vec3 set_coordinate(Vec3 source, double coordinate, Vec3 target, int axis) {
    double t = intercept(get_axis(source, axis), coordinate, get_axis(target, axis));
    return lerp_point(source, t, target);
}

bool is_bounded(double x) { return 0.0 <= x && x <= 100.0; }

Vec3 nth_vertex(double y, int n) {
    double k_r = luminance_coefficients[0];
    double k_g = luminance_coefficients[1];
    double k_b = luminance_coefficients[2];
    double coord_a = n % 4 <= 1 ? 0.0 : 100.0;
    double coord_b = n % 2 == 0 ? 0.0 : 100.0;
    if (n < 4) {
        double g = coord_a;
        double b = coord_b;
        double r = (y - g * k_g - b * k_b) / k_r;
        if (is_bounded(r)) {
            return Vec3{r, g, b};
        } else {
            return Vec3{-1.0, -1.0, -1.0};
        }
    } else if (n < 8) {
        double b = coord_a;
        double r = coord_b;
        double g = (y - r * k_r - b * k_b) / k_g;
        if (is_bounded(g)) {
            return Vec3{r, g, b};
        } else {
            return Vec3{-1.0, -1.0, -1.0};
        }
    } else {
        double r = coord_a;
        double g = coord_b;
        double b = (y - r * k_r - g * k_g) / k_b;
        if (is_bounded(b)) {
            return Vec3{r, g, b};
        } else {
            return Vec3{-1.0, -1.0, -1.0};
        }
    }
}

void bisect_to_segment(double y, double target_hue, Vec3 out[2]) {
    Vec3 left = Vec3{-1.0, -1.0, -1.0};
    Vec3 right = left;
    double left_hue = 0.0;
    double right_hue = 0.0;
    bool initialized = false;
    bool uncut = true;
    for (int n = 0; n < 12; n++) {
        Vec3 mid = nth_vertex(y, n);
        if (mid.a < 0) {
            continue;
        }
        double mid_hue = hue_of(mid);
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
    return Vec3{
        (a.a + b.a) / 2,
        (a.b + b.b) / 2,
        (a.c + b.c) / 2,
    };
}

int critical_plane_below(double x) { return (int)__builtin_floor(x - 0.5); }

int critical_plane_above(double x) { return (int)__builtin_ceil(x - 0.5); }

Vec3 bisect_to_limit(double y, double target_hue) {
    Vec3 segment[2];
    bisect_to_segment(y, target_hue, segment);
    Vec3 left = segment[0];
    double left_hue = hue_of(left);
    Vec3 right = segment[1];
    for (int axis = 0; axis < 3; axis++) {
        if (get_axis(left, axis) != get_axis(right, axis)) {
            int l_plane = -1;
            int r_plane = 255;
            if (get_axis(left, axis) < get_axis(right, axis)) {
                l_plane = critical_plane_below(true_delinearized(get_axis(left, axis)));
                r_plane = critical_plane_above(true_delinearized(get_axis(right, axis)));
            } else {
                l_plane = critical_plane_above(true_delinearized(get_axis(left, axis)));
                r_plane = critical_plane_below(true_delinearized(get_axis(right, axis)));
            }
            for (int i = 0; i < 8; i++) {
                if (__builtin_abs(r_plane - l_plane) <= 1) {
                    break;
                } else {
                    int m_plane = (int)__builtin_floor((l_plane + r_plane) / 2.0);
                    double mid_plane_coordinate = critical_planes[m_plane];
                    Vec3 mid = set_coordinate(left, mid_plane_coordinate, right, axis);
                    double mid_hue = hue_of(mid);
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

double inverse_chromatic_adaptation(double adapted) {
    double adapted_abs = __builtin_fabs(adapted);
    double base = max(0.0, 27.13 * adapted_abs / (400.0 - adapted_abs));
    return sign(adapted) * __builtin_pow(base, 1.0 / 0.42);
}

Index find_result_by_j(double hue_radians, double chroma, double y) {
    // Initial estimate of j.
    double j = __builtin_sqrt(y) * 11.0;
    double t_inner_coeff =
        1 / __builtin_pow(1.64 - __builtin_pow(0.29, viewing_conditions.background_y_to_white_point_y), 0.73);
    double e_hue = 0.25 * (__builtin_cos(hue_radians + 2.0) + 3.8);
    double p1 = e_hue * (50000.0 / 13.0) * viewing_conditions.n_c * viewing_conditions.ncb;
    double h_sin = __builtin_sin(hue_radians);
    double h_cos = __builtin_cos(hue_radians);
    for (int iteration_round = 0; iteration_round < 5; iteration_round++) {
        // Operations inlined from Cam16 to avoid repeated calculation
        double j_normalized = j / 100.0;
        double alpha = chroma == 0.0 || j == 0.0 ? 0.0 : chroma / __builtin_sqrt(j_normalized);
        double t = __builtin_pow(alpha * t_inner_coeff, 1.0 / 0.9);
        double ac =
            viewing_conditions.aw * __builtin_pow(j_normalized, 1.0 / viewing_conditions.c / viewing_conditions.z);
        double p2 = ac / viewing_conditions.nbb;
        double gamma = 23.0 * (p2 + 0.305) * t / (23.0 * p1 + 11 * t * h_cos + 108.0 * t * h_sin);
        double a = gamma * h_cos;
        double b = gamma * h_sin;
        double r_a = (460.0 * p2 + 451.0 * a + 288.0 * b) / 1403.0;
        double g_a = (460.0 * p2 - 891.0 * a - 261.0 * b) / 1403.0;
        double b_a = (460.0 * p2 - 220.0 * a - 6300.0 * b) / 1403.0;
        double r_c_scaled = inverse_chromatic_adaptation(r_a);
        double g_c_scaled = inverse_chromatic_adaptation(g_a);
        double b_c_scaled = inverse_chromatic_adaptation(b_a);
        Vec3 scaled = Vec3{r_c_scaled, g_c_scaled, b_c_scaled};
        Vec3 linrgb = multiply(scaled, linear_from_scaled_discount);
        // Operations inlined from Cam16 to avoid repeated calculation
        if (linrgb.a < 0 || linrgb.b < 0 || linrgb.c < 0) {
            return 0;
        }
        double k_r = luminance_coefficients[0];
        double k_g = luminance_coefficients[1];
        double k_b = luminance_coefficients[2];
        double fnj = k_r * linrgb.a + k_g * linrgb.b + k_b * linrgb.c;
        if (fnj <= 0) {
            return 0;
        }
        if (iteration_round == 4 || __builtin_fabs(fnj - y) < 0.002) {
            if (linrgb.a > 100.01 || linrgb.b > 100.01 || linrgb.c > 100.01) {
                return 0;
            }
            return argb_from_linear(linrgb);
        }
        // Iterates with Newton method,
        // Using 2 * fn(j) / j as the approximation of fn'(j)
        j = j - (fnj - y) * j / (2 * fnj);
    }
    return 0;
}
} // namespace

auto seed_hue(Color seed) -> double {
    const auto red = linearize(encode(seed.r * 100.0));
    const auto green = linearize(encode(seed.g * 100.0));
    const auto blue = linearize(encode(seed.b * 100.0));
    const auto x = 0.41233895 * red + 0.35762064 * green + 0.18051042 * blue;
    const auto y = 0.2126 * red + 0.7152 * green + 0.0722 * blue;
    const auto z = 0.01932141 * red + 0.11916382 * green + 0.95034478 * blue;
    const auto r = chromatic_adaptation(viewing_conditions.fl * viewing_conditions.rgb_d[0] *
                                        (0.401288 * x + 0.650173 * y - 0.051461 * z) / 100);
    const auto g = chromatic_adaptation(viewing_conditions.fl * viewing_conditions.rgb_d[1] *
                                        (-0.250268 * x + 1.204414 * y + 0.045854 * z) / 100);
    const auto b = chromatic_adaptation(viewing_conditions.fl * viewing_conditions.rgb_d[2] *
                                        (-0.002079 * x + 0.048952 * y + 0.953127 * z) / 100);
    return wrap_degrees(__builtin_atan2((r + g - 2 * b) / 9, (11 * r - 12 * g + b) / 11) * 180 / pi);
}

Index solve(double hue_degrees, double chroma, double lstar) {
    if (chroma < 0.0001 || lstar < 0.0001 || lstar > 99.9999) {
        const auto y = y_from_tone(lstar);
        return argb_from_linear({y, y, y});
    }
    hue_degrees = wrap_degrees(hue_degrees);
    double hue_radians = hue_degrees / 180 * pi;
    double y = y_from_tone(lstar);
    Index exact_answer = find_result_by_j(hue_radians, chroma, y);
    if (exact_answer != 0) {
        return exact_answer;
    }
    Vec3 linrgb = bisect_to_limit(y, hue_radians);
    return argb_from_linear(linrgb);
}
} // namespace vui::material3::hct
