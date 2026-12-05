export module vui.material3.color:blend;
import :spaces;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3 {
auto harmonize(Argb design, Argb source) -> Argb;
auto blend_cam16_ucs(Argb from, Argb to, f64 amount) -> Argb;
auto blend_hct_hue(Argb from, Argb to, f64 amount) -> Argb;

auto is_disliked(Hct color) -> bool;
auto fix_disliked(Hct color) -> Hct;
auto raw_temperature(Hct color) -> f64;

class TemperatureCache {
    struct Sample {
        Hct color;
        f64 temperature;
    };
    Vec<Sample> samples_;
    usize coldest_ {}, warmest_ {};

    auto relative(f64 temperature) const -> f64;

  public:
    explicit TemperatureCache(Hct source);

    auto coldest() const -> Hct;
    auto warmest() const -> Hct;
    auto relative_temperature(Hct color) const -> f64;
    auto complement() const -> Hct;
    auto analogous(u32 count = 5_u32, u32 divisions = 12_u32) const -> Vec<Hct>;
};
}
