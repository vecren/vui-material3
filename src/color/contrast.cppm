export module vui.material3.color:contrast;

import vui;
import :spaces;

using namespace rstd::prelude;

export namespace vui::material3 {
auto contrast_ratio(Argb first, Argb second) -> f64;
auto ratio_of_tones(f64 first, f64 second) -> f64;
auto lighter(f64 tone, f64 ratio) -> rstd::Option<f64>;
auto darker(f64 tone, f64 ratio) -> rstd::Option<f64>;
auto lighter_unsafe(f64 tone, f64 ratio) -> f64;
auto darker_unsafe(f64 tone, f64 ratio) -> f64;
}
