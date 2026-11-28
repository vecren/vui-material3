module vui.material3.color:hct;

import vui;

namespace vui::material3::hct {
auto seed_hue(Color seed) -> double;
auto solve(double hue, double chroma, double tone) -> Index;
}
