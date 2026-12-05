export module vui.material3.color:quantize;

import vui;
import :spaces;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3 {
struct ColorPopulation {
    Argb argb;
    u32 population;
    friend auto operator==(const ColorPopulation &, const ColorPopulation &) -> bool = default;
};

struct SeedScoreOptions {
    u32 desired { 4_u32 };
    Argb fallback { 0xff4285f4_u32 };
    bool filter { true };
};

// Ignores nonopaque pixels. The palette limit is 1 to 256.
auto quantize_colors(slice<Argb> pixels, u32 max_colors = 128_u32) -> Result<Vec<ColorPopulation>, UiError>;
// Returns colors in descending preference, or the fallback for an empty selection.
auto score_colors(slice<ColorPopulation> colors, SeedScoreOptions options = {}) -> Vec<Argb>;
auto seed_color_from_pixels(slice<Argb> pixels, u32 max_colors = 128_u32, SeedScoreOptions options = {})
    -> Result<Argb, UiError>;
} // namespace vui::material3
