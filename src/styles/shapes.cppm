export module vui.material3:styles.shapes;
import vui;

using namespace rstd::prelude;

export namespace vui::material3 {
enum class MaterialShape {
    Circle,
    Square,
    Slanted,
    Arch,
    Fan,
    Arrow,
    SemiCircle,
    Oval,
    Pill,
    Triangle,
    Diamond,
    ClamShell,
    Pentagon,
    Gem,
    Sunny,
    VerySunny,
    Cookie4Sided,
    Cookie6Sided,
    Cookie7Sided,
    Cookie9Sided,
    Cookie12Sided,
    Ghostish,
    Clover4Leaf,
    Clover8Leaf,
    Burst,
    SoftBurst,
    Boom,
    SoftBoom,
    Flower,
    Puffy,
    PuffyDiamond,
    PixelCircle,
    PixelTriangle,
    Bun,
    Heart,
    Count,
};

struct MaterialShapeEntry {
    MaterialShape id;
    ref<str> name;
};

auto material_shapes() -> slice<MaterialShapeEntry>;
auto material_shape(MaterialShape id) -> const RoundedPolygon &;
}
