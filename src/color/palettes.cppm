export module vui.material3.color:palettes;
import :spaces;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3 {
enum class ColorSchemeVariant {
    TonalSpot,
    Neutral,
    Vibrant,
    Expressive,
    Monochrome,
    Rainbow,
    FruitSalad,
    Fidelity,
    Content
};

class TonalPalette {
    f64 hue_, chroma_;
    rstd::Option<Hct> key_;

  public:
    TonalPalette(f64 hue, f64 chroma);
    explicit TonalPalette(Hct color);

    auto hue() const -> f64 { return hue_; }
    auto chroma() const -> f64 { return chroma_; }
    auto tone(f64 tone) const -> Argb;
    auto at(f64 tone) const -> Hct;
    auto key_color() const -> Hct;
};

struct SchemePalettes {
    TonalPalette primary, secondary, tertiary, neutral, neutral_variant;
    TonalPalette error { 25_f64, 84_f64 };
};

auto scheme_palettes(const Hct &seed, ColorSchemeVariant variant) -> SchemePalettes;
}
