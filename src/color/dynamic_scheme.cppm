module vui.material3.color:dynamic_scheme;
import :palettes;
import :scheme;
import :spaces;
import vui.material3.tokens.roles;

namespace vui::material3 {
struct DynamicSchemeColors {
    Argb roles[unsigned(ColorRole::Count)];
    Argb shadow;
};

auto resolve_dynamic_scheme(const Hct &seed, const SchemePalettes &palettes, SeedColorSchemeOptions options)
    -> DynamicSchemeColors;
} // namespace vui::material3
