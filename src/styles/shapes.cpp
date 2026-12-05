// Shape recipes derived from AndroidX MaterialShapes.kt at e9cefeab692746ffa28c63724c44955d1d28ff6e.
// Copyright The Android Open Source Project
// SPDX-License-Identifier: Apache-2.0

module vui.material3;
import :styles.shapes;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
namespace {
using enum MaterialShape;

constexpr Scalar pi = 3.14159265358979323846;
constexpr Scalar turn = 2 * pi;

struct Vertex {
    Point point;
    CornerRounding rounding {};
};

auto rotation(Scalar angle) -> Transform {
    const auto cosine = f64(angle).cos().to_primitive(), sine = f64(angle).sin().to_primitive();
    return { cosine, sine, -sine, cosine };
}

auto rotate(const RoundedPolygon &polygon, Scalar degrees) -> RoundedPolygon {
    return polygon.transformed(rotation(degrees * pi / 180)).unwrap();
}

auto radial(unsigned count, Scalar even_radius, Scalar odd_radius, CornerRounding rounding = {},
            slice<CornerRounding> roundings = {}) -> RoundedPolygon {
    Vec<Point> points;
    points.reserve(usize(count));
    for (unsigned index = 0; index < count; ++index) {
        const auto radius = index % 2 == 0 ? even_radius : odd_radius;
        const auto angle = turn * index / count;
        points.push({ radius * f64(angle).cos().to_primitive(), radius * f64(angle).sin().to_primitive() });
    }
    return RoundedPolygon::create(points.as_slice(), rounding, roundings, Some(Point {})).unwrap();
}

auto rectangle(Scalar width, Scalar height, CornerRounding rounding = {}, slice<CornerRounding> roundings = {})
    -> RoundedPolygon {
    const auto right = width / 2, bottom = height / 2;
    const Point points[] { { right, bottom }, { -right, bottom }, { -right, -bottom }, { right, -bottom } };
    return RoundedPolygon::create(slice<Point>::from_array(points), rounding, roundings, Some(Point {})).unwrap();
}

auto custom(initializer_list<Vertex> seed, unsigned repeats, bool mirrored = false) -> RoundedPolygon {
    constexpr Point center { .5, .5 };
    const auto sections = mirrored ? 2 * repeats : repeats;
    const auto section_angle = turn / sections;
    const auto seed_size = seed.size();
    const auto count = mirrored ? (2 * seed_size - 1) * repeats : seed_size * repeats;
    const auto *vertices = seed.begin();
    const auto seam_angle =
        f64(vertices[0].point.y - center.y).atan2(f64(vertices[0].point.x - center.x)).to_primitive();
    Vec<Point> points;
    Vec<CornerRounding> roundings;
    points.reserve(usize(count));
    roundings.reserve(usize(count));
    for (unsigned section = 0; section < sections; ++section) {
        const bool flip = mirrored && section % 2 != 0;
        const auto transform =
            rotation(flip ? section_angle * (section + 1) + 2 * seam_angle : section_angle * section);
        // The reflected half traverses the seed backwards and omits the shared first vertex.
        for (usize index {}; index < usize(seed_size - unsigned(flip)); ++index) {
            const auto offset = index.to_primitive();
            const auto &vertex = vertices[flip ? seed_size - offset - 1 : offset];
            const auto x = vertex.point.x - center.x, y = vertex.point.y - center.y;
            const auto point = transform.map({ x, flip ? -y : y });
            points.push({ center.x + point.x, center.y + point.y });
            roundings.push(CornerRounding(vertex.rounding));
        }
    }
    return RoundedPolygon::create(points.as_slice(), {}, roundings.as_slice(), Some(Point(center))).unwrap();
}

auto circle(unsigned count) -> RoundedPolygon {
    const auto vertex_radius = 1 / f64(pi / count).cos().to_primitive();
    return radial(count, vertex_radius, vertex_radius, { 1 });
}

auto slanted() -> RoundedPolygon {
    return custom(
        {
            { { .926, .970 }, { .189, .811 } },
            { { -.021, .967 }, { .187, .057 } },
        },
        2);
}

auto arch() -> RoundedPolygon {
    const CornerRounding rounding[] { { 1 }, { 1 }, { .2 }, { .2 } };
    return rotate(radial(4, 1, 1, {}, slice<CornerRounding>::from_array(rounding)), -135);
}

auto fan() -> RoundedPolygon {
    return custom(
        {
            { { 1.004, 1 }, { .148, .417 } },
            { { 0, 1 }, { .151 } },
            { { 0, -.003 }, { .148 } },
            { { .978, .020 }, { .803 } },
        },
        1);
}

auto arrow() -> RoundedPolygon {
    return custom(
        {
            { { .500, .892 }, { .313 } },
            { { -.216, 1.050 }, { .207 } },
            { { .499, -.160 }, { .215, 1 } },
            { { 1.225, 1.060 }, { .211 } },
        },
        1);
}

auto semi_circle() -> RoundedPolygon {
    const CornerRounding rounding[] { { .2 }, { .2 }, { 1 }, { 1 } };
    return rectangle(1.6, 1, {}, slice<CornerRounding>::from_array(rounding));
}

auto oval() -> RoundedPolygon { return rotate(circle(8).transformed({ 1, 0, 0, .64 }).unwrap(), -45); }

auto pill() -> RoundedPolygon {
    return custom(
        {
            { { .961, .039 }, { .426 } },
            { { 1.001, .428 } },
            { { 1, .609 }, { 1 } },
        },
        2,
        true);
}

auto diamond() -> RoundedPolygon {
    return custom(
        {
            { { .500, 1.096 }, { .151, .524 } },
            { { .040, .500 }, { .159 } },
        },
        2);
}

auto clam_shell() -> RoundedPolygon {
    return custom(
        {
            { { .171, .841 }, { .159 } },
            { { -.020, .500 }, { .140 } },
            { { .170, .159 }, { .159 } },
        },
        2);
}

auto pentagon() -> RoundedPolygon {
    return custom(
        {
            { { .500, -.009 }, { .172 } },
            { { 1.030, .365 }, { .164 } },
            { { .828, .970 }, { .169 } },
        },
        1,
        true);
}

auto gem() -> RoundedPolygon {
    return custom(
        {
            { { .499, 1.023 }, { .241, .778 } },
            { { -.005, .792 }, { .208 } },
            { { .073, .258 }, { .228 } },
            { { .433, 0 }, { .491 } },
        },
        1,
        true);
}

auto very_sunny() -> RoundedPolygon {
    return custom(
        {
            { { .500, 1.080 }, { .085 } },
            { { .358, .843 }, { .085 } },
        },
        8);
}

auto cookie4() -> RoundedPolygon {
    return custom(
        {
            { { 1.237, 1.236 }, { .258 } },
            { { .500, .918 }, { .233 } },
        },
        4);
}

auto cookie6() -> RoundedPolygon {
    return custom(
        {
            { { .723, .884 }, { .394 } },
            { { .500, 1.099 }, { .398 } },
        },
        6);
}

auto ghostish() -> RoundedPolygon {
    return custom(
        {
            { { .500, 0 }, { 1 } },
            { { 1, 0 }, { 1 } },
            { { 1, 1.140 }, { .254, .106 } },
            { { .575, .906 }, { .253 } },
        },
        1,
        true);
}

auto clover4() -> RoundedPolygon {
    return custom(
        {
            { { .500, .074 } },
            { { .725, -.099 }, { .476 } },
        },
        4,
        true);
}

auto clover8() -> RoundedPolygon {
    return custom(
        {
            { { .500, .036 } },
            { { .758, -.101 }, { .209 } },
        },
        8);
}

auto burst() -> RoundedPolygon {
    return custom(
        {
            { { .500, -.006 }, { .006 } },
            { { .592, .158 }, { .006 } },
        },
        12);
}

auto soft_burst() -> RoundedPolygon {
    return custom(
        {
            { { .193, .277 }, { .053 } },
            { { .176, .055 }, { .053 } },
        },
        10);
}

auto boom() -> RoundedPolygon {
    return custom(
        {
            { { .457, .296 }, { .007 } },
            { { .500, -.051 }, { .007 } },
        },
        15);
}

auto soft_boom() -> RoundedPolygon {
    return custom(
        {
            { { .733, .454 } },
            { { .839, .437 }, { .532 } },
            { { .949, .449 }, { .439, 1 } },
            { { .998, .478 }, { .174 } },
        },
        16,
        true);
}

auto flower() -> RoundedPolygon {
    return custom(
        {
            { { .370, .187 } },
            { { .416, .049 }, { .381 } },
            { { .479, .001 }, { .095 } },
        },
        8,
        true);
}

auto puffy() -> RoundedPolygon {
    return custom(
               {
                   { { .500, .053 } },
                   { { .545, -.040 }, { .405 } },
                   { { .670, -.035 }, { .426 } },
                   { { .717, .066 }, { .574 } },
                   { { .722, .128 } },
                   { { .777, .002 }, { .360 } },
                   { { .914, .149 }, { .660 } },
                   { { .926, .289 }, { .660 } },
                   { { .881, .346 } },
                   { { .940, .344 }, { .126 } },
                   { { 1.003, .437 }, { .255 } },
               },
               2,
               true)
        .transformed({ 1, 0, 0, .742 })
        .unwrap();
}

auto puffy_diamond() -> RoundedPolygon {
    return custom(
        {
            { { .870, .130 }, { .146 } },
            { { .818, .357 } },
            { { 1, .332 }, { .853 } },
        },
        4,
        true);
}

auto pixel_circle() -> RoundedPolygon {
    return custom(
        {
            { { .500, 0 } },
            { { .704, 0 } },
            { { .704, .065 } },
            { { .843, .065 } },
            { { .843, .148 } },
            { { .926, .148 } },
            { { .926, .296 } },
            { { 1, .296 } },
        },
        2,
        true);
}

auto pixel_triangle() -> RoundedPolygon {
    return custom(
        {
            { { .110, .500 } },
            { { .113, 0 } },
            { { .287, 0 } },
            { { .287, .087 } },
            { { .421, .087 } },
            { { .421, .170 } },
            { { .560, .170 } },
            { { .560, .265 } },
            { { .674, .265 } },
            { { .675, .344 } },
            { { .789, .344 } },
            { { .789, .439 } },
            { { .888, .439 } },
        },
        1,
        true);
}

auto bun() -> RoundedPolygon {
    return custom(
        {
            { { .796, .500 } },
            { { .853, .518 }, { 1 } },
            { { .992, .631 }, { 1 } },
            { { .968, 1 }, { 1 } },
        },
        2,
        true);
}

auto heart() -> RoundedPolygon {
    return custom(
        {
            { { .500, .268 }, { .016 } },
            { { .792, -.066 }, { .958 } },
            { { 1.064, .276 }, { 1 } },
            { { .501, .946 }, { .129 } },
        },
        1,
        true);
}

template <auto build>
auto preset() -> const RoundedPolygon & {
    static const auto shape = build().normalized().unwrap();
    return shape;
}

constexpr MaterialShapeEntry shapes[] {
    { Circle, "Circle"_str },
    { Square, "Square"_str },
    { Slanted, "Slanted"_str },
    { Arch, "Arch"_str },
    { Fan, "Fan"_str },
    { Arrow, "Arrow"_str },
    { SemiCircle, "Semi circle"_str },
    { Oval, "Oval"_str },
    { Pill, "Pill"_str },
    { Triangle, "Triangle"_str },
    { Diamond, "Diamond"_str },
    { ClamShell, "Clam shell"_str },
    { Pentagon, "Pentagon"_str },
    { Gem, "Gem"_str },
    { Sunny, "Sunny"_str },
    { VerySunny, "Very sunny"_str },
    { Cookie4Sided, "Cookie 4-sided"_str },
    { Cookie6Sided, "Cookie 6-sided"_str },
    { Cookie7Sided, "Cookie 7-sided"_str },
    { Cookie9Sided, "Cookie 9-sided"_str },
    { Cookie12Sided, "Cookie 12-sided"_str },
    { Ghostish, "Ghostish"_str },
    { Clover4Leaf, "Clover 4-leaf"_str },
    { Clover8Leaf, "Clover 8-leaf"_str },
    { Burst, "Burst"_str },
    { SoftBurst, "Soft burst"_str },
    { Boom, "Boom"_str },
    { SoftBoom, "Soft boom"_str },
    { Flower, "Flower"_str },
    { Puffy, "Puffy"_str },
    { PuffyDiamond, "Puffy diamond"_str },
    { PixelCircle, "Pixel circle"_str },
    { PixelTriangle, "Pixel triangle"_str },
    { Bun, "Bun"_str },
    { Heart, "Heart"_str },
};

static_assert([] {
    if (sizeof(shapes) / sizeof(shapes[0]) != unsigned(Count))
        return false;
    for (unsigned index = 0; index < unsigned(Count); ++index)
        if (unsigned(shapes[index].id) != index)
            return false;
    return true;
}());
}

auto material_shapes() -> slice<MaterialShapeEntry> { return slice<MaterialShapeEntry>::from_array(shapes); }

auto material_shape(MaterialShape id) -> const RoundedPolygon & {
    switch (id) {
    case Circle:
        return preset<[] {
            return circle(10);
        }>();
    case Square:
        return preset<[] {
            return rectangle(1, 1, { .3 });
        }>();
    case Slanted:
        return preset<slanted>();
    case Arch:
        return preset<arch>();
    case Fan:
        return preset<fan>();
    case Arrow:
        return preset<arrow>();
    case SemiCircle:
        return preset<semi_circle>();
    case Oval:
        return preset<oval>();
    case Pill:
        return preset<pill>();
    case Triangle:
        return preset<[] {
            return rotate(radial(3, 1, 1, { .2 }), -90);
        }>();
    case Diamond:
        return preset<diamond>();
    case ClamShell:
        return preset<clam_shell>();
    case Pentagon:
        return preset<pentagon>();
    case Gem:
        return preset<gem>();
    case Sunny:
        return preset<[] {
            return radial(16, 1, .8, { .15 });
        }>();
    case VerySunny:
        return preset<very_sunny>();
    case Cookie4Sided:
        return preset<cookie4>();
    case Cookie6Sided:
        return preset<cookie6>();
    case Cookie7Sided:
        return preset<[] {
            return rotate(radial(14, 1, .75, { .5 }), -90);
        }>();
    case Cookie9Sided:
        return preset<[] {
            return rotate(radial(18, 1, .8, { .5 }), -90);
        }>();
    case Cookie12Sided:
        return preset<[] {
            return rotate(radial(24, 1, .8, { .5 }), -90);
        }>();
    case Ghostish:
        return preset<ghostish>();
    case Clover4Leaf:
        return preset<clover4>();
    case Clover8Leaf:
        return preset<clover8>();
    case Burst:
        return preset<burst>();
    case SoftBurst:
        return preset<soft_burst>();
    case Boom:
        return preset<boom>();
    case SoftBoom:
        return preset<soft_boom>();
    case Flower:
        return preset<flower>();
    case Puffy:
        return preset<puffy>();
    case PuffyDiamond:
        return preset<puffy_diamond>();
    case PixelCircle:
        return preset<pixel_circle>();
    case PixelTriangle:
        return preset<pixel_triangle>();
    case Bun:
        return preset<bun>();
    case Heart:
        return preset<heart>();
    case Count:
        break;
    }
    rstd::panic("invalid MaterialShape");
}
}
